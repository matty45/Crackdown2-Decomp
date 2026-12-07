# Compiler reverse engineering (started 2026-10-23)

Target: the Xbox 360 back end `c2.dll` 15.00.8153 (XDK 9328, `bin\win32`), image base `10B00000`, timestamp `48F0660D`.
Its PDB (`c2.pdb`, GUID+age `909FC027C8904EE3B271151E21A36FBF13`) is **not** on the Microsoft symbol server, so the work is
symbol-less. Nothing from the binary is stored here except option and source-file names.

## Findings so far
- **Game code is LTCG** (`/GL` + `/LTCG`). See docs/feasibility.md section 4. `ltcg_map.py` classifies every CD2 function by how it loads float constants. `ltcg_check.py` builds each repo source both plainly and with LTCG and compares the results with CD2.
- **Listings work.** Add `/FAcs /Fa<file>.cod` to the normal flags (see `cc.ps1`). The listing interleaves source lines, names each compiler temporary with its stack slot and size (`tv143 = 80 ; size = 8`), shows relocations by symbol, and prints the per-function compile flags (`/Ogtu`).
- **Option table** (`c2_options.txt`, UTF-16 strings in the DLL). Notable entries:
  - inliner thresholds `-inlS#`, `-inlT#`, `-inld#` and about 25 more `-inl*`;
  - Xbox code-generation switches `-QXnobdnz`, `-QXnoloopreduction`, `-QXnonov08`, `-QXnopreinc`, `-QXSTALLS`, `-QVMX128`, `-QVMXReserve`, `-QGPRReserve`;
  - `-nodatasort`, `-schdat#`, `-stkfill#`, `-db#`;
  - PGO switches `-Pogo*`, `-pgo#`, `-pgu#`.

  `cl` forwards back-end options as `/d2<option>`. Their effects are not yet reverse-engineered.
- **Back-end source files** (`c2_source_files.txt`, from assertion paths) map the phases:

  | File | Phase |
  |---|---|
  | `p2\color.c`, `p2\regasg.c` | register allocation |
  | `p2\stack.c` | frame and stack-slot packing |
  | `p2\ppc\lower.c`, `p2\ppc\code.c` | instruction selection |
  | `p2\globopt.c`, `p2\dag.c`, `p2\lur.c` | optimizer, DAG, loop unrolling |
  | `p2\inline.c`, `p2\pogoinline.c` | inlining, PGO inlining |
  | `p2\list.c` | listings |
  | `p2\ltcg.c` | LTCG |
- The inliner prints diagnostics such as "won't be inlined (too big)" and "InlBadCandidate said not to inline %s into %s". The option that enables them is not yet found.

## No PGO (`pgo_scan.py`)
Profile-guided optimization splits cold code out of functions, which leaves cross-function jumps and branch-only fragments. CD2 has none:
- All 22,898 branches into the middle of another function go to one 21-instruction helper at `0x82F1E420`, the register-restore helper `__restgprlr_N`.
- 1 of 42,610 `.pdata` functions is entered only by branches.

The hot region at the start of `.text` therefore comes from a link order file. CD2 is **LTCG without PGO**.

## How LTCG output depends on the rest of the program
LTCG code depends on whole-program facts, so a per-file LTCG test must model them. Two mechanisms are found and reproduced so far. Each one turned a plain-exact function that differed under our LTCG build into an exact LTCG match.

1. **Address-escape analysis of globals.**
   - **Rule:** a global whose address no `/GL` code takes is treated as unaliased. Stores through pointers can then be reordered around its loads, and dead stores before them are deleted.
   - **What doesn't count:** unresolved globals, and globals defined in a plain (non-`/GL`) object, both count as unaliased.
   - **Example:** the `cNPCTintProfile` constructor matches CD2 under LTCG only when `Editor::g_GUIDNull` is non-`const` (CD2 keeps it in writable `.data`) **and** some `/GL` code takes its address (`escape_example.cpp`). With `const`, unresolved, or defined without an escape, LTCG deletes the base-class vptr store and hoists the GUID loads, which costs three extra non-volatile registers.
2. **The constant pool and `const`-global registration** (`c2.dll` `sub_10B7C9E7` in `p2\misc.c`, list at `0x10C26CB4`).
   - **Materializing a float/double constant:**
     - If a symbol with that value is already registered, it is loaded directly from that symbol.
     - Otherwise, in LTCG mode (flag `10C3E19C`, set from the `-ltcg` flag `10C3DE78`) and without **`-QXnonov08`** (flag `10C26CA8`), it is appended to the current `__pool@_N` (0x8000 bytes each) and loaded as base register + displacement.
     - Otherwise it becomes a `__real@xxxxxxxx` COMDAT, loaded directly.
   - **Registration:** `sub_10B46026` registers a value when codegen reads the initializer of a `const` global, so later literals with that value load from the global.
   - **In CD2:** 1.0f (`0x8208E84C`) and 0.0f (`0x820F7680`) are such globals. They are loaded directly about 2,400 and 2,900 times across LTCG game code, while rarer constants (1/32767, -1000, -0.03, 255) are pooled. The pool still holds early copies of 0.0f and 1.0f, created before the globals were seen. `constform.py` lists the form per function.
   - **Example:** `cAmbientVFXPrototype::MakeNew` matches CD2 under LTCG (66/66 words) once a `/GL` object defining and reading `const float` globals 1.0f and 0.0f is linked first (`constregs_example.cpp`).
3. **Pool layout** (found after the first two). With the const registrations added, `CalcRandInitSpawnTime` loses some scheduling around global addresses (53/54 down to 34/54), so the link's composition still matters.

   **Resolved:** this was the pool layout. With 0.0f/1.0f registered, 1/32767 became the pool's first entry, and a constant at pool offset 0 is addressed as the pool symbol itself (`lis` + `lfs pool@l`) instead of through a base register. Seeding the pool with a dummy constant restores CD2's form.

   **2026-12-04:** the seed only takes offset 0 when env.obj is linked *after* the sources. c2 generates the objects' code last first: with env.obj first on the link line its functions were compiled last, so the pool started with the source's own constants (cTimeOfDay's 1440.0f landed at offset 0 and SetPeriod, 0x82774D98, lost its base register). Both models now link env.obj after the sources and dependencies (`LINK_ORDER`); the pool starts with VerifyLtcgConstRegs' folded double and the seed, every matched function stays exact in both models, and SetPeriod becomes exact.

## The LTCG verifier (`tools/verify_ltcg.py`)
For each manifest source it models the rest of the program automatically:
- **escapes:** a copy of the source with an array taking the address of every data symbol in the plain object. It is compiled with `/Dprivate=public /Dprotected=public` to reach non-public static members. Taking the address of a declared-but-undefined global is enough. `/alternatename` references and `/EXPORT` do not count as escapes.
- **constant registrations:** `const` globals for every float/double constant that CD2 loads directly in the file's functions.
- **a pool seed.**

All 63 tracked functions are exact under it, including the three `CalcRand*` that only match under LTCG (`"ltcg": true` in the manifest).

## The whole-program model and the inlining threshold (2026-11-23)
`tools/verify_ltcg.py --whole` links every `/GL` game source into one LTCG image (491 files: compile cached, link
about 22 s). With c2's own settings 13,603 of 13,613 per-file-exact functions stayed exact. Each of the 10 others was
an inline decision:
- **Order does not matter.** Reversing the objects on the link line gives the same 10.
- **Inliner parameters** (IDA on c2.dll, no PDB):
  - The `-inlT#` option is stored at `0x10C3DCEC` and copied into the normal parameter profile (`n60`: inlS 60, then
    inlT 104, inlfcsw 32) by `sub_10B53710` and `sub_10B53ADA`.
  - Under LTCG only (`dword_10C3E19C`), `sub_10B56281` passes the program size to `sub_10B53857`, which adjusts
    inlT: ≤50,000 +32 (inlfcsw +24), ≤100,000 +24 (+16), ≤500,000 +16, ≤1,500,000 −8, ≤2,500,000 −16, else −24.
  - The size (`sub_10B6A525`) is the sum of the 16-bit IL size (+80) of every function flagged reachable (0x20 at
    +76). `sub_10B219C6` spreads that flag from the roots through the call graph. Functions reached only through data
    count too.
  - The only reader of inlT is the count-weighted branch of the inline test `sub_10B58209`, called from
    `sub_10B58E09`.
- **Call-site counts** (call record +16, from the block at +200) are local static estimates: a function's entry
  1e8, half after a null check, ten times in a loop. They do not depend on the call graph.
- **Measured** with a small WOW64 debugger that broke in c2.dll during a link (session-only, not kept). The
  whole-program model's size is 556,430 (threshold 96). A file's own model is usually ≤50,000 (136). 0.238 IL per
  byte of plain object code.
- **CD2's decisions fit thresholds 136..147 only.** Sweeping `/d2:-inlT<n>` on the whole-program link:
  - below 136, cRopes' vector `_Insert` and `cCWWeapon::RetReloadDuration` differ;
  - from 148 on, `cPlayer::SpawnFromPrototype` differs;
  - an effective 80 (the bracket CD2's size should give) loses 74 more.

  136 is the smallest bracket's value. Why CD2's link sat in that bracket is open: packing the objects into
  libraries does not split the size.
- **Both models now pass the threshold that gives 136** (`inline_option`): link option `/d2:-inlT<136 − the bracket's
  adjustment>`, a model parameter only. Only one `/d2` is accepted per link. `inlfcsw` had no effect.
- **The tenth was a header, not the model.** `cTruck::RemoveWedge` called `hkReferencedObject`'s inline
  `removeReference() const`, which the whole program then inlined. CD2 calls `hkWorldObject::removeReference()`
  (Havok's library copy, 0x82BD2300). Even placed first, or taken from a library, a native COMDAT stub loses to the IL
  COMDAT of the same name.

Result: 13,613 of 13,613 in both models, and `verify` gates both.

## CD2 was linked with /OPT:REF: the once-referenced inline bonus (2026-12-06)
Why 136 fits is now known, and it is a stand-in. Read in IDA on c2.dll and confirmed by lab links:
- **The bonus.** The tail of the inline test `sub_10B58209` lowers a callee's cost by its reference count (callee
  +136): with one reference by `-inlocsa1` and, as the call site's count passes 25M/50M/100M, also `-inlocsa2..4`
  (all four at a function's entry, 1e8); with 1 < refs < a limit by `(cost + k) / refs`. It applies only when
  `!LTCG || dword_10C3DE74`. That flag is c2's `-optref`, which the linker passes under `/OPT:REF`. Both models link
  `/OPT:NOREF`, so they never apply it.
- **CD2 applied it.** All 31 RegisterMethods in CD2 expand an inline script-method factory (`new cXScriptMethod<C, R>`)
  wherever that instance has one use in the function (155 sites), and call the out-of-line copy wherever it has two or
  more (74 sites, none with one use). A lab link with `/OPT:REF` and the repository's factory reproduces exactly that
  split at an effective threshold of 80..86: a 3-use and a 2-use registrar call the factory, a 1-use one expands it.
  From 88 the 2-use one expands too. With `/OPT:NOREF` no threshold splits them. RegisterMethods must call the factory
  directly (`m_lMethods.push_back(CreateScriptMethod(name, &C::M))`): through the `RegisterMethod` member template
  every factory instance has one caller and always gets the bonus.
- **The threshold.** With `/OPT:REF` the per-file model needs at least 82 (CreateAgent<T> expands
  `StaticAgentClassID()` at both of its sites) and the factory split needs at most 86. 81..87 is the natural
  bracket range for CD2's size (104 − 24 = 80, or − 16 = 88), not 136.
- **What fits better.** A per-file model with `/OPT:REF` at 82 (scratch experiment, not in the tools) makes
  `??_GPedestrian`, `cTimeOfDay::RemoveTimeOfDayEvent`, `cGlobalLight::FadeIn` and `cVehicle::CreateDynamicObstacle`
  LTCG exact. All four are open functions that NOREF/136 cannot match. It needed: roots for the functions a model would
  otherwise drop (c2's `-optref` itself discards unreferenced functions; `/INCLUDE` names must use the
  `/Dprivate=public` mangling), env.cpp's two functions rooted, and `??1` left out of `virtual_functions()` (vtables
  hold `??_G`, and a stub reference to `??1` cancels the bonus that expands it into `??_G`).
- **Why it is not in the tools.** The bonus depends on CD2's reference counts, which a model sees only in part. Any
  `/INCLUDE` root, native data reference or address taken in `/GL` code cancels the bonus outright (lab), so no escape
  can stand for "two more callers in other objects". 7..10 matched functions stay different in the per-file model:
  base destructors and constructors that CD2 references from several objects but still expands
  (cCrowdZoneDataHolder::MakeNew), `RetrieveAnimProfile`, `LockLOD`, `~cPlayerTriggerBase`, a few `??_G`. Modelling
  that needs phantom IL callers (generated `/GL` calls with CD2's counts), and the whole-program model has the same gap
  for every unmodelled file.
- **Phantom callers tried (2026-12-07, scratch harness, tools untouched).** Per-file model with `/OPT:REF`, every
  manifest function kept by a generated `/GL` caller under `#pragma inline_depth(0)`; A/B against all 14,873
  LTCG-matched functions. What it took to get close:
  - A phantom must *forward its own parameters* (it is an `/INCLUDE` root nothing calls). Passing `*(T *)0` lets c2
    propagate a null argument into the kept function (Reaper's TryJumpSlash read `0x1681(r0)`).
  - CD2's reference counts must count tail branches (`b`) as well as `bl`: cDynamicBody's constructor has one `bl` and
    SpawnFromPrototype's own `b`.
  - Callees CD2 keeps out of line get phantom calls up to CD2's count; an `/INCLUDE` root instead also stops LTCG
    dropping the callee's unused parameters, which CD2 did (`_Destroy_range` 0x82828FE0 takes 2 arguments in CD2).
    Template instances can be called from their undecorated names with explicit template arguments.
  - Callee symbols pair with CD2 addresses through plain-exact callers' relocations; pairing calls in order in other
    functions needs a guard (reject a pair whose CD2 address is a manifest function of another name: MakeNew calls
    the base constructor where CD2 expanded the derived one).
  - The escape array's "address of every static/free function" cancels the bonus outright (`Audio::SetVoiceVolume`
    in ApplyVoiceVolume): under `/OPT:REF` only functions whose CD2 address is taken may escape.
  - Keep-alive phantoms inflate counts; a second link that adds one only for kept functions the first discarded
    fits better.
- **Result: no threshold loses nothing.** Best configuration gains ??_GPedestrian, RemoveTimeOfDayEvent and
  cSucknBlowGun::OnExitAttackState, but ??_GPedestrian needs an effective threshold <= 104 while ~cTimeOfDay (CD2 calls
  its set's `erase(first, last)`, 0x82776460, one call site, out of line) and ??_GcObjectInstigatorEvent need >= 120,
  and RetBoxSpinAnimation (CD2's map `find` 0x827FFB40 has `_Lbound` expanded inside, so it is too big to expand
  into callers; the model's `find` still calls `_Lbound`) and ~cPlayerTriggerBase fail at every threshold. c2 decides
  bottom-up: what it expanded inside a callee changes that callee's cost, and a per-file model cannot see the other
  objects' references that drove those inner decisions. Not applied.

## Registered constants are internal const globals laid out by c2 (2026-12-06)
Lab links (`/GL` objects, env-style object linked last so that it is compiled first), then CD2's code:
- **The pool.** c2 appends literals to `__pool@_0` until it holds 0x8000 bytes, then starts `__pool@_1`, ...; the
  chunks are laid out at descending addresses (CD2's `__pool@_0` is the highest, 0x820F8C80). A function's base is its
  chunk's pool symbol, and a constant at offset 0 is loaded through the high half. One pool serves every object: c2
  does not start one per object.
- **Registered globals.** `extern const float` globals that c2 registered (their initializers read first) each get
  their own `lis`. Internal ones (`static const float`, or a namespace-scope `const float`) are addressed from one
  another: one base, built from the last one referenced, reaches the others within 32K at positive or negative
  displacements, and a neighbour beyond 32K gets its own `lis`. Struct members are registered too, but the base is
  then always the struct, and a member beyond 32K is reached with `lis`/`ori`/`lfsx`, a form CD2 never shows. c2 keeps
  scalar consts in definition order (int pads reproduce distances exactly) and places arrays after them.
- **CD2.** Its anchors are exactly such internal consts: below the pool, common values (0.5f at 0x820EAA48, -1.0f at
  0x820E3404, 2.0f at 0x820E1A28, 0.0f at 0x820F7680, ...), each the base of tens to hundreds of functions all over
  the program, with neighbours at both signs. Whether a function bases two nearby ones is its own decision (the same
  pair is based in some functions and loaded separately, around calls, in others; no compile-order cut-off), so the
  model lays out only the constants CD2 reaches through a base in the modelled functions, at CD2's distances (gaps of
  32K or more capped just above), and keeps the rest `extern` (`verify_ltcg.direct_constants`, `env_source`). A/B over
  all 14835 functions in both models: six functions became exact (CellTurret's EnterSubStateInvestigating,
  cGasCanister::MakeNew, cHunterGathererGameModePrototype's constructor, ApplyGamma, cUIControl's constructor,
  cChaseBehaviour::EnterDriveFleeing), none changed otherwise. Laying out every registered constant instead regressed
  script-registration functions whose loads CD2 keeps separate around calls; grouping without distances regressed nine.

## Kill sets: which registers survive a call (2026-11-29)
Read in IDA on c2.dll (names now in the XDK's `c2.dll.i64`) and confirmed by lab links:
- **Recording.** `dop2_EncodeAndRelated` (0x10B751EC) calls `MscRecordInterProcRegInfo` (0x10B792A0) when
  `0x10C262E4` is set (x86's `_BottomOpt`).
  - `MscCollectUsedRegs` (0x10B79228) walks the final instruction list and adds every destination register (operand
    kind 1) and the kill operand of every call (kind 11), skipping a self-call. The set is therefore transitive.
  - The set is stored at call-graph node +0x60 when the node is the function's own (node +4).
  - The gate (0x10B791EA) refuses a function whose COMDAT selection byte is 2 (pick-any): inline functions,
    class-body members and template instances never record a set.
- **Use.** Call lowering (0x10C0610E) starts from the default volatile set. For a direct call to a symbol with flag
  0x100000 at +0x37 whose node holds a set, it removes each register the set lacks. Eligible are r3..r10 and the
  FPR/VMX ranges; r0, r11 and r12 always die.
- **Lab A/B.**
  - Within one plain compile, and across files under `/LTCG`, a caller keeps values in r3 or f12 across a leaf that
    does not write them.
  - The callee may come before or after the caller in the file: callees are compiled first.
  - A directly called virtual counts.
  - An inline or template callee, or an indirect call, keeps the values in r31/f31.
  - cSurfaceProfile::MakeNew became instruction-for-instruction CD2's when linked against a leaf cNonGameBase
    constructor that leaves r3 alone (matching-notes, "Registers that survive a call").
- **The per-file model.** Once the real constructor matched, the model still stubbed cNonGameBase.cpp. The
  factory files also take the XDK's std exception deleting destructors from it, which every object can emit and
  which the files reach only through vtables. `verify_ltcg.dependencies` linked a file only if every symbol taken
  from it was a matched function.
  - Trial (2026-11-29, reverted): apply that test only to the symbols the file's code relocates against. Five
    factories and cGenVehicleProfile's constructor became LTCG exact, but PedestrianGuard::vf98 differed (4/14).
  - Cause (2026-12-02): not the float pool. The new dependency cCharacterEntityIF.cpp brought FaceAndPrimaryFire's
    body, and LTCG folded vf98's constant arguments into it, its one modelled caller. CD2 registers it as a script
    method, so its address escapes. `build_ltcg` now escapes the dependencies' virtual functions and script methods
    as it does the file's own, and the rule change is in: 0 flips, the factories exact.

## Which globals escape (2026-12-02)
LTCG treats a global whose address no /GL code takes as unaliased. The models used to take the address of every
global a file refers to, which blocked every function where CD2 relies on that: a destructor that loads a singleton
before its vptr stores (cSkillProfile) or clears one between them (cBloom, cRenderToTextureManager), a constructor
that reads a counter once (cRenegadeOrbSpawnPoint). Escaping no data global at all made 6 such WIPs exact and flipped
19 matched functions (attribute constructors copying a 16-byte GUID global that CD2 passes by address 80 times).
- `verify_ltcg.taken_addresses` reads which addresses CD2 takes: code that builds an address (lis + addi/ori) and then
  uses the register otherwise than as the base of a load or store (passed to a callee that reads that argument
  register, stored, compared, returned), followed through copies and offsets within the function (.pdata bounds),
  and any data word holding it. A base register LTCG builds for neighbouring globals takes nothing: 0x83800FF0
  (g_pSaveGameManager) is built 7 times, only ever as such a base.
- `model_escapes` keeps a global in the escape array when an exact function of the file pairs it with a taken
  address: by relocation for a plain-exact function, by position in the LTCG image for one exact only there (an
  address that could be two stubbed globals escapes both; a loop's `base - 4` is named by its base,
  `reference_origins`). `build_model` rebuilds until the set stops growing; the whole-program model escapes the
  union of the files' sets; `facts record` stores each file's set for the no-game check.
- Result: 0 flips in either model; 14 WIPs exact with the dependency change above.
- The relocation check had the same blind spot: `addi r11, r11, -4` before a `stwu` loop was named by whatever our
  image places before the array (cGenVehicleProfile's statics "at several addresses"). `check_references` now names
  such derived addresses by the address they derive from.

## Compare signedness of bytes (2026-11-29)
`cmplwi` on a zero-extended byte appears only when the widening is in the compare's own expression. An inline
getter's result, a local, or a switch over a contiguous case range keeps `cmpwi` (matching-notes, "A zero-extended
byte compared with `cmpwi`"). The internals were not read.

## c2scope (D:\Documents\Repos\c2scope)
A tracer for c2.dll that patches a private copy and hooks c2's own functions: IL at any pass, register allocation,
the scheduler, symbol keys. Its `docs/c2/port-x360.md` maps this exact c2.dll (sha256 `54c9b25b…`): Color, Globregs,
Schedule, the driver passes, the symbol table. Its x86 docs (`ltcg.md`, `callee.md`, `ipa.md`) describe the kill-set
and memory-summary machinery. Set up on Windows (2026-11-29):
- `work/xdk/stage`: a copy of the XDK's `bin/win32` without IDA's files, with junctions for `include/xbox` and
  `lib/xbox`.
- `uv run tools/c2build.py setup --c2 xbox360`. Its tracer DLL is built with VS2008 SP1, which this machine lacks, so
  `c2trace.dll` was built from `c2trace.DLL_SRC` with VS 18's `vcvars32` (`cl /O2 /MT /LD`) into the trace
  toolchain's `VC/Bin`.
- Then, for example: `uv run tools/c2trace.py --c2 xbox360 il t.cpp --func F -- /Ox /Ob1 /Gy /GF /GR- /GS-
  /fp:fast /D_XBOX /DNDEBUG`.

## Source-shape sweeps (`tools/sweep.py`)
Compiles named variants (text replacements in the source and headers) and reports each target function's match. Specs live in `sweeps/`. Results so far:
- **`CalcRand*`:** `fmuls` operand order follows definition order (a local for the random value).
- **`IsVFXFinished`:** `extrwi` needs the bit in a `bool` local.
- **`GetRandSpawnPointInList`:** an unsigned pointer-difference `size()` called twice gives 87%; register numbering is open.
- **The arena's `HandleAttributes` slot sharing:** none of 6 variants helped (`sweeps/arena_handleattributes.py`).

## Open
- What enables the inliner and other dumps (the `-db#` / `-schdat#` semantics).
- Operand order of commutative float ops (`CalcRand*`: CD2 `fmuls f7,f8,f11`, ours `f7,f11,f8`; source operand order
  does not change it). The mechanism is known from c2scope (`docs/c2/symkeys.md`, ported to this c2.dll):
  `OptLeftWeightTree` sorts commutative operands by a weight whose low bits hash each operand's symbol key, and keys
  are allocated in first-reference IL order (parameters first). That is why defining the value in its own statement
  moves it. `uv run tools/symkeys.py --c2 xbox360 sites ...` lists a function's sorts.
- The counted `stdu` zero loop (cAgencyBuggy's prototype): c2 emits it for a value-initialised aggregate temporary
  and for explicit 64-bit zero loops, never for `memset`/`XMemSet` or member value-initialisation (lab 2026-11-29).
  The in-place form CD2 has is not reproduced.

## Scripts
| Script | Purpose |
|---|---|
| `peinfo.py <dll> <ascii.txt> <utf16.txt>` | PE header, PDB record, string dump |
| `anchor_scan.py <default.exe>` | float loads by constant page: direct `lis`+`lfs` versus base+displacement |
| `ltcg_map.py <default.exe> <out.csv>` | per-function LTCG classification using `.pdata` |
| `ltcg_check.py <default.exe> <workdir> [filter]` | plain versus LTCG versus CD2 for every manifest function |
| `cmpsym.py <t.pe> <t.map> <default.exe> <symbol> <addr> <size>` | one function from an LTCG test image against CD2 |
| `cc.ps1 -Src -Out -Extra` | compile with the game flags plus extra options (e.g. `/FAcs`) |
| `pgo_scan.py <default.exe>` | PGO test: cross-function branches and branch-only fragments |
| `constform.py <default.exe> <lo> <hi>` | per function in a range: float constants loaded directly versus from the pool |
| `constref.py <default.exe>` | direct-load counts of the 0.0f/1.0f globals, and their pool copies |
| `ltcg_check.py ... --inc DIR --escape FILE` | the LTCG check with an extra include directory and an escape file |
| `escape_example.cpp`, `constregs_example.cpp` | the environment files used in the experiments above |
