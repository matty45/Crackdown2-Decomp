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
- **Whole-program follow-up (2026-12-08).** The same phantoms in the whole-program model, with body-level reference
  counts, keep every matched function exact at an effective threshold of 120..124 and make RemoveTimeOfDayEvent
  exact; lower thresholds fix more WIPs but flip others. The harness is in `opt_ref/`; the reverse engineering of
  c2's inline decision that followed is the next section.

## The LTCG inline decision, read in c2.dll (2026-12-08)
All addresses are RVAs (image base 0x10B00000). This is the whole decision, as the task brief asked for it. The test is
`sub_10B58209` (0x58209), called once per candidate from `sub_10B58E09` (0x58E09). It is used only when
`dword_10C262D8` is nonzero, the callee has an inline record (`node+0x80`), node `+0x4C` bit 2 is set (or
`dword_10C26A60`, the inliner mode flag, is nonzero), and node `+0x4C` bit 0x10 is clear; otherwise the older
`sub_10B55C50` (0x55C50) path decides. `dword_10C262D8` and `dword_10C26A60` are global mode flags;
`sub_10B79415` (0x79415) sets the former from the current function's flag word at `+0x1C` bit 0x200000 and copies that
word to inline record `+0x72`. Tags: **[C]** read in the code (and where noted matched by a lab/measured run), **[I]**
inferred.

### Inputs of the test
- **Callee cost.** `sub_10B53F05` (0x53F05) returns one of two fields: `[[inline record+4]+0x60]` when
  `dword_10C26A60 == 0 && n2_8 == 0`, else inline record `+0x76`. **The link-time decision takes the first**: a
  traced link (below) shows `dword_10C26A60 = 0` and `n2_8 = 0` at every call, and the returned value equals
  `[record+4]+0x60`. That field is the callee's **compiled code size in bytes, after its own inlining** (not an IL
  size): in the probe the callee `Caller` has `+0x60 = 0xF0 = 240`, and its map extent is exactly 0x000..0x0F0 = 240
  bytes; `Straight` is 16 and `Loopy` 108. The `450` rejection in Branch A is therefore 450 **bytes**. (The other
  field, inline record `+0x76`, is the IL statement count `sub_10B58C03`'s `sub_10B57920` walk produces -- 6, 39 and
  92 for the same three functions -- and is used only in the other mode. The earlier belief that the 450 cap matched
  `sub_10B57920`'s `>= 0x1C2` clamp was a coincidence.) [C code; **C** by trace: see "Trace confirmation"]
- **Call-site statistics.** `sub_10B56471` (0x56471), called with the caller's record, returns v12[0..7]: [0] the
  accumulated call-site benefit capped at the cost, [1] the number of fold/compare sites, [2] the sum of per-site
  benefits (`dword_10C37458/5C` plus a share of the callee's `+0xA8`), [3..6] argument-kind counts (code-address,
  data-address, constant, ...), [7] a loop/special count. Its record is sized from the passed record's `+0xA6` (u16).
  [C code; the names of [3..6]
  are c2scope's `-inl*asw` names, I]
- **Call weight.** The call record's `+0x10`/`+0x14` 64-bit count, the IL block's static weight (1e8 straight line,
  x5 per loop, half after a null check), scaled in `sub_10B59BDA` (0x59BDA) by the enclosing inline's count ratio.
  Branch A rejects a zero weight. [C code; C semantics from c2scope 14.00]
- **Reference count.** Callee node `+0x88`, see below.
- **Profile.** `dst_` at 0x10C37408, a 0xB4-byte copy (0x536EE) of the `-inl*` parameter block built by 0x53710 /
  0x53ADA. Fields used by the test: `+0` inlS, `+4` inlT, `+8` inlfcsw, `+0x0C` inlflcsw, `+0x10` inlld, `+0x14`
  inld, `+0x18` inlniln, `+0x1C` inlnild, `+0x20` inlnoln, `+0x24` inlnold, `+0x28` inlnlw, `+0x2C` inlocsa1,
  `+0x30` inlocsa2, `+0x34` inlocsa3, `+0x38` inlocsa4, `+0x3C` inlcrmax, `+0x40` inlfcsa, `+0x48` inluserinl,
  `+0x4C` inlnobr, `+0x58`=1, `+0x78`=32, `+0x7C`=16.
- **Flags.** Callee node `+0x20`: bit 0x20 set and bit 0x2000 clear are required for the once-referenced bonus
  (0x820 in the probe). Inline record `+0xAA` (byte) is the count the code forces to 1 when zero (0 in the probe),
  `+0xAB` a 0..255 share used in the speed bonus, `+0xAC` bit 7 "no branch" (0x87 for the branchless probe callee,
  0x47 for the two with branches). The call record's `+0x1C` flags: bit 1 selects Branch B/deselects Branch A, bit 2
  picks up the `-4` (profile `+0x44`) adjustment.
- **Guards.** Before the cost test: an inline-depth guard (`dword_10C37404`, difference > 16) and a per-call budget
  (`n255_1 > n255`), and a force-inline accept for node `+0x4C` bit 0x2000. The fallback path (`v20 == 0`) also
  rejects when `n35000 > 35000`, the per-function budget `sub_10B5A332` initialises and `sub_10B5A107` accumulates.

### The two branches (this is why one `-inlT` cannot fit CD2)
The test has **two thresholds and two formulas**, chosen per call site by `dword_10C262EC` (set by `sub_10B79415`
from the current function's flag word bit 0x800000, and temporarily overwritten by `sub_10B5A107` with the callee's
inline record `+0x72` & 0x800000) and the call flag bit 1. In the traced probe `dword_10C262EC = 1` for every call,
so Branch A was taken throughout:

- **Branch A, count-weighted speed test (inlT)**, when `dword_10C262EC != 0` and call flag bit 1 clear:
  1. `d = cost - v12[2] - v12[0]` (the bloat term tests inline record `+0x76`, the IL statement count, plus
     `dword_10C374BC`, which `sub_10B5A332` sets to -1, so it is <= 9000 and never fires); reject `d > 450` (bytes).
  2. subtract `inlfcsw*v12[1] + inlflcsw*v12[3] + inlcasw*v12[4] + inldasw*v12[5] + inlcsw*v12[6]` (only inlfcsw=32
     is nonzero by default), then `32 * loopbyte * v12[7]`, then inlnobr (48) if the callee has no branch.
  3. once-referenced early accept: refs==1 -> `d/3`; refs>1 -> `d - d/(2*refs)`; accept if the reduced d <
     **inlS+5** (65), after the `sub_10B56419` veto.
  4. otherwise compute the speed value from the **unreduced** d and the call weight w:
     `(1e8*d/w + 6d)/7` for w <= 1e8, `(1e8*d/w + 2d)/3` for w > 1e8 (inld=7 / inlld=3; inlnlw gates
     inlniln/inlnild vs inlnoln/inlnold for 500M/705M weights). At the straight-line weight w = 1e8 this is exactly
     d, so inlT is a *byte-size* limit for straight-line calls; add `cost * sharebyte/254 / profile[+0x58]` when the
     byte at +0xAB is nonzero. Accept iff the value is `< **inlT**`.
- **Branch B, size test (inlS)**, otherwise: subtract `16 * loopbyte * v12[7]`, inluserinl (8) if node `+0x4C` bit
  0x80, profile `+0x44` (-4) if call flag bit 1; then the once-referenced bonus:
  - refs==1: `- inlocsa1` (96), and as the call weight passes 25M/50M/100M also `- inlocsa2` (0),
    `- inlocsa3` (0), `- inlocsa4` (96);
  - 1 < refs < inlcrmax (10): `cost -= (cost + inlfcsa (20)) / refs`;
  accept iff cost `< **inlS**` (60).

Both bonus blocks also require `(!LTCG || dword_10C3DE74)` (the `-optref` flag) and the callee's `+0x20` bits. In
Branch A the bonus only affects the early-accept step; the final speed test uses the unreduced d. [C]

### The reference count (node +0x88)
Computed once, before any inlining, by `sub_10B22030` (0x22030, the call-graph/reference pass):
- It walks every call-graph node's reference list. For each entry whose resolved symbol is class 4 (function,
  `sym+0x30 == 4`) and has `sym+0x37 & 0x100000` (has an IL body), it calls `sub_10B21CB3` (0x21CB3) once per
  reference, using the reference entry's own count (`u16 at entry+8`).
- `sub_10B21CB3` -> `sub_10B21843` (0x21843) adds that count to callee `+0x88` (unless the field is -1).

So `+0x88` is the number of **IL references to the function symbol**, summed over every function present before
inlining: direct calls (including calls c2 later inlines, and tail `b`s), self-recursive calls, and `&F` taken in
/GL code. Consequences:
- It is **not** the number of `b`/`bl` instructions in CD2's output: an inlined site leaves no instruction, so the
  machine count is a lower bound. This is the input the phantom experiments approximated with `b`+`bl`.
- It is computed **before** `/OPT:REF` removes functions and **before** inlining, so references from functions later
  discarded, and from sites later inlined, still count. Nothing decrements it during inlining (the other counter,
  `sub_10B98A05`, only runs in the non-LTCG/PGO paths).
- Data/vtable references are not in a function's IL reference list and do not count. An `/INCLUDE` or native
  reference is external: it does not add to `+0x88`, but it marks the function "referenced from outside" (node
  `+0x20` bit 0x2000), which **disables the bonus**. [C counting path, order and class/flag test; I what
  `+0x37 & 0x100000` is called]
Under `/OPT:REF`, after counting, `sub_10B21E77` (0x21E77) keeps only functions reachable from externally-referenced
roots (`sub_10B21B77`, 0x21B77) and clears node `+0x4C` bit 0x20 on the rest.

### Profile defaults (`sub_10B53ADA`, n60 profile)
inlS **60**, inlT **104**, inlfcsw **32**, inlflcsw 0, inlld 3, inld 7, inlniln 1, inlnild 2, inlnoln 2, inlnold 3,
inlnlw 0, inlocsa1 **96**, inlocsa2 **0**, inlocsa3 **0**, inlocsa4 **96**, inlcrmax **10**, inlfcsa **20**,
inluserinl **8**, inlnobr **48**, inlmlsa 32, inlcsw/inldasw/inlcasw 0, profile[0x44] -4, [0x50]/[0x54] 4, [0x58] 1,
[0x6C..0x7C] 2/3/3/32/16. The option variables are in BSS (0x10C3DC64..): unset reads 0 and 0x53ADA applies these
defaults. Registration: `sub_10C208AA` (0xC208AA). The n2 profile (`sub_10B538EA`) is a different (non-/O2) set and
is used only when `n2_7 != 0`. [C]
Under LTCG `sub_10B56281` (0x56281) adds the program-size bracket to inlT (and inlfcsw): size <= 50k +32/+24,
<=100k +24/+16, <=500k +16, <=1.5M -8, <=2.5M -16, else -24. With no `-inlT` the effective speed limit is
104 + bracket (136 at the <=50k bracket); inlS is always 60. [C]

### Order
`sub_10B7624D` (0x7624D) is the LTCG driver: call graph + reference counts (`sub_10B22030`), then program size and
threshold (`sub_10B6A525` -> `sub_10B56281`), then a per-function loop in bottom-up order: `sub_10B75FA5` (0x75FA5)
inlines into the function, `dop2_Driver` code-generates it (which sets node `+0x60`, the byte size its callers read;
`sub_10B58C03` separately records the IL statement count at inline record `+0x76` for the other mode). So a caller's
decisions see every callee's post-inlining byte cost and the pre-inlining whole-program counts. The
list order is callee-first (c2scope's LTCG result for 13.10); a cycle is broken at a back edge as in one TU (not
re-verified on 15.00). [C code; I cycle]

### Program size (`sub_10B6A525`, 0x6A525)
It sums node `+0x50` (the 16-bit IL size) of every function with node `+0x4C` bit 0x20 set. Under `/OPT:REF` that is
only the set `sub_10B21E77` kept, i.e. functions reachable from an external root (its propagation, `sub_10B21B77`,
walks the IL call graph); dead functions do not count. So it is the **/OPT:REF-retained reachable set**, not the
whole program. [C; the probe below confirms the size and the bracket]
The traced probe link passes size 0x8D = 141 to `sub_10B53857`, which adds +32 to inlT (104 -> **136**). So CD2's
effective 136 is exactly the +32 bracket: the size c2 saw in CD2's own link was <= 50,000. **That is now certain; the
*why* is still open.** Our whole-program model measures 556,430 (bracket -8 -> 96) in one c2 invocation, so the
remaining candidates are [I]: (a) the game's link invoked c2 once per /GL module, so each invocation's reachable size
was small; (b) CD2's retained/rooted set was much smaller than the model's; or (c) the build passed an explicit
`-inlT`. The probe confirms the rule and the bracket, not which of these held. Pin 136 in the model: it is the
code-faithful value for a <=50k reachable size; 120..136 are all zero-flip, 136 is the one that loses RemoveTimeOfDayEvent.
**Mechanism search (2026-12-08).** link.exe's strings mention `/LTCG`, `ltcgasmlist`, `IL Library`, `BuildLibrary.Emit*`, `Pass 1/2`, `OptRef`, and it loads `c2.dll` dynamically (c2 exports `_InvokeCompilerPass@12`/`W@16`); there is **no** partition/chunk/thread/parallel string. The model's link through the same link.exe put the whole program in one c2 invocation (the 556,430 size is summed over `i_0`), so this link call does not itself split. A per-object/per-IL-library split (the intervals above) would have to come from link.exe passing each IL module separately, which the strings do not show; the earlier 'libraries do not split the size' result stands for the tested packing. The per-file thresholds therefore explain the intervals but the mechanism is unproven [I]; the next test is a deliberately per-object link (one /GL object per c2 call) and reading the `_InvokeCompilerPass` callback list. [C code; **C** probe;
I which candidate]

### Trace confirmation (2026-12-08)
A traced `/LTCG /OPT:REF` link of a 4-function probe (c2 15.00.8153, `c2trace.dll`, hooks on 0x58209/0x53F05/0x53857)
logged, for the call of `Straight`:
`ecx = inline record`; `[ecx+0x76] = 6` (IL statements); `[ecx+4]+0x60 = 0x10` (16 = cost); `[ecx+4]+0x88 = 3`
(refs, exactly the 3 IL calls); `[call+0x10..0x14] = 1e8` (weight); call flag `+0x1C = 0`; `inlS = 60`, `inlT = 136`;
`dword_10C26A60 = 0`, `n2_8 = 0`, `dword_10C3E19C = 1`, `dword_10C3DE74 = 1`, `dword_10C262EC = 1`. `sub_10B53F05`
returned 0x10 both times, i.e. it read `[record+4]+0x60`, not +0x76. `Loopy` (cost 108, refs 2, +0x76 39) and
`Caller` (cost 240 = its 0x000..0x0F0 map extent, refs 1, +0x76 92) repeat it. All three calls had weight 1e8 and
call flag 0, so Branch A's speed value equals the cost: `Straight` (16) and `Loopy` (108) are `< inlT 136` and were
inlined (return 1); `Caller` (240) is not; its one-reference reduced value 240/3 = 80 is also not `< inlS+5 = 65`
(and its node `+0x20 = 0x820` passes the bonus gate). The accept veto (`sub_10B56419`) returned 0 in every case.
That is the whole model running, end to end, on a real link. [C] The driver is under `build/` (ignored); c2scope was imported only and left unmodified.

### Per-site trace of the model's own /OPT:REF link (2026-12-08)
Method: the `opt_ref` harness's own objects (`build/cd2/vk`) were relinked with the traced c2 at `/d2:-inlT128` (120)
and `/d2:-inlT144` (136), with hooks that log the compiling function, the callee name (`call+4` -> `+0x28` -> `+0x18`
-> `+4$`), node `+0x60`/`+0x88`/`+0x20`/`+0x7C`, the call weight, flags, `v12[0..7]`, and the three compares
(0x5839B early, 0x584AD speed, 0x585AC size). Verdicts are identical at 120 and 136 except where noted; the values
below are effective 136.

| caller | callee | cost | refs | weight | v12 | branch | value | model | CD2 |
|---|---|---|---|---|---|---|---|---|---|
| `??1Pedestrian` (reached from `??_GPedestrian`) | `??1cPedestrianBase` 0x824A8EB8 | 116 | 6 | 1e8 | [2]=5 | A | 111 | inline | out |
| `??_GcObjectInstigatorEvent` | `??1cObjectInstigatorEvent` | 116 | 7 | 1e8 | [2]=5 | A | 111 | inline | expand |
| `??_GcFinalMissionBarrier` | `??1cFinalMissionBarrier` | 104 | 1 | 1e8 | [2]=5 | A | 99 | inline | expand |
| `?CreateDynamicObstacle@cVehicle` | `??0cStringc@Fun_Runtime` | 104 | 5 | 1e8 | [2]=9,[5]=2 | A | 95 | inline | out |
| `?OnExitAttackState@cSucknBlowGun` | `?SetAsOrphan@cParticleEffectInstance` | 72 | 54 | 6.25e6 | [2]=5 | A | 210 | reject | out |
| `?OnExitAttackState@cSucknBlowGun` | `?Release@cParticleEffectInstance` | 24 | 40 | 6.25e6 | [2]=5 | A | (early 19) | inline | out |
| `?RemoveTimeOfDayEvent@cTimeOfDay` | `?begin@Tree` | 16 | 6 | 1e8 | [2]=9,[5]=2 | A | (early -41) | inline | (n/a) |
| `??Econst_iterator` (loop increment) | `?_Inc@const_iterator` | 140 | 7 | 2.5e8 | [2]=5 | A | **133** | inline at >=134, out <=133 | out |
| `??Econst_iterator` (other site) | `?_Inc@const_iterator` | 140 | 7 | 1e8 | [2]=5 | A | 167 | reject | out |

What differs, site by site:
- **`~cPedestrianBase` is the decisive case, and its Caller is `~Pedestrian`, not `??_GPedestrian`.** The WIP `??_GPedestrian` (0x824A8E68) calls `~cPedestrianBase` (0x824A8EB8) with `bl` at +0x1c, straight-line before the delete-flag test, so CD2's weight there is 1e8. CD2's out-of-line copy is 116 bytes, equal to the model's cost. `~cObjectInstigatorEvent` has **no out-of-line copy**: `??_GcObjectInstigatorEvent` (0x823EC3A0, 196 bytes) contains the whole destructor body (its 0x54/0x44 vtable/list-unlink sequence) and calls no destructor. So cost (116 both) and weight (1e8 both) are **ruled out**. The model's tests are `??1Pedestrian@AI@@ -> ??1cPedestrianBase` (cost 116, refs 6, w 1e8, v 111, Branch A), and `~Pedestrian` is not emitted in either build. What CD2's bytes add: `~cPedestrianBase` ends in a **tail branch** (`b 0x826536C8`), while the inlined `~cObjectInstigatorEvent` body ends with `bl 0x823E5890` and a return. The remaining candidate is the IL call form/context (a tail-context call, or the own-destructor special case), which the cost test's logged inputs do not show; cost, weight, refs and branch are not it. The two `??1Pedestrian -> ??1cPedestrianBase` sites are the two call statements in the implicit `~Pedestrian` IL (same cost/refs/weight, both value 111 and inlined). A probe of `p->~B()` tail vs followed by work did not reproduce a tail/non-tail pair: both explicit destructor calls compiled to the `??_GB` deleting destructor (cflags 0, weight 1e8), so the tail form is still [I], not proven. [C: CD2 bytes, sizes; I call form]
- **EH is ruled out.** The reference builds' game objects (`Pedestrian.cpp`, `cTimeOfDay.cpp` in RuffKing and Burn) carry **no `-EH` flag**; only some XDK library objects use `-EHs -EHc`, and the game C++ objects do not. Recompiling the whole REF model with `/EHs /EHc` flipped **769 matched functions**, so the project's no-/EH flags are right and EH is neither CD2's difference nor a model change. The `0x100` bit c2scope calls "has EH" is therefore the destructor/cleanup property the compiler sets without /EHsc, not proof of C++ EH. [C]
- **`Release`, `clear`, the `cStringc` ctor and `assign` are cost differences, with CD2's sizes read from the image.** CD2's out-of-line copies (`.pdata` extents): `basic_string(const char*)` 0x82456188 = **216**, `basic_string::assign` 0x82438A70 = **248**, `cVectorip::clear` 0x82416BD0 = **104**, set `erase` 0x82776460 = **240**; the model's costs are 104, 12 (that test is the nested `char_traits::assign`, not the 248-byte `basic_string::assign`), 68 and 1216. So the model's ctor is 112 bytes short of CD2's, `clear` 36 short, and its `erase` over-inlines (1216 vs CD2's 240, i.e. our source inlines `_Erase`/`clear` into `erase` where CD2 stops). The ctor/`clear` shortfalls are the missing inlined member setup/destructor loops in our reconstructed bodies; lowering T hides them at the cost of the matched sites. [C: CD2 sizes; I which statements are missing]
- **RemoveTimeOfDayEvent's crossing is `_Inc`; the weight is the same, the 3-point gap is in v16.** CD2's out-of-line `_Inc` copy (0x827763D0) is 140 bytes = the model's cost. CD2's call is `bl 0x827763D0` at 0x827755BC, in the **loop body's else arm** (`if (r11 == r28) goto found; else _Inc`), so CD2's block weight is 1e8 x5 (loop) x0.5 (if arm) = **2.5e8**, the same as the model's. The model's value is 133 (`v16` 167 at w 2.5e8); CD2's reject at 136 needs `v16 >= 170`, i.e. **3 more in v16** (the `_Inc` loop-share byte or the call-site benefit), not a different weight. The weight hypothesis above was wrong; the source shape (loop + else arm) already matches. [C: CD2 disassembly, size, measured v16]
- **The "want more" sites already pass.** `~cObjectInstigatorEvent` (111) and `~cFinalMissionBarrier` (99) are
  inlined at 120..136; `~cTimeOfDay`'s `erase` (from `?RetEventID`: cost 1216, refs 3, weight 2.5e8) rejects. The
  MakeNew difference is the 3-element array-constructor loop unroll, not the operator-new test (that test is a
  nested call, cost 4); it only matters below 136, which is off the table.

### Pedestrian body diff and the tail probe (2026-12-08)
The model image (`build/cd2/vk/t.pe`, extracted from the linked XEX with `x360img.xex_pe`) settles the body question:
the model's `~cPedestrianBase` (0x82083C00) is **29 instructions, instruction-for-instruction identical to CD2's**
(0x824A8EB8, also 29 and 116 bytes), including the final `b` tail branch. CD2's `??_GPedestrian` (0x824A8E68) is 20
instructions and calls that body (`bl 0x824A8EB8`); the model's `??_GPedestrian` (0x82083B38) is 49 instructions and
contains the same 29-instruction body inlined, then the same delete logic. So cost, body and the tail branch are
identical; the difference is purely the decision/context, not the callee. [C]
A probe aimed at the tail form (emitted `~D` with a non-trivial member dtor, `delete` through `??_GD`) logged the base
destructor call from the tail position with `cflags = 0`, weight 1e8, Branch A, verdict inline, exactly like the
non-tail destructor calls; the loop call in the same dtor logged weight 5e8 and `cflags = 4` (bit 2). So **the tail
form does not set the call tuple's branch bit**, and the tail-call hypothesis is refuted. [C]
A cycle probe (A::f -> B::g -> A::f) was meant to show what `+0x60` holds when the caller is compiled first, but c2
inlined the whole cycle into the entry function and only one test (`Start -> A::f`, cost 44) was logged; the
compile-order question is therefore still open [I]. The two `??1Pedestrian -> ??1cPedestrianBase` sites are the two
call statements in the implicit dtor's IL (n255 ordinal 1 and 2, both cflags 0, same cost/refs/weight); neither is an
EH cleanup copy (the game has no /EH). [C/I]

### `_Inc` terms (item 2)
At the advancing `_Inc` site the logged terms are: cost 140, `v12 = [0,0,5,0,0,0,0,0]`, `inlfcsw*v12[1] = 0`, the
loop term `32*loopbyte*v12[7] = 0`, `inlnobr = 0`. So `d = 140 - 5 = 135`, and the logged `v16 = 167` is `135 + 32`
from the `+0xAB` loop-share term (`cost * share/254` with share ~58). CD2's reject at 136 needs `v16 >= 170`, i.e. 3
more from either `v12[2]` (5 -> 2; the call-site benefit) or the `+0xAB` share (58 -> 61; the callee's own loop
estimate). Both are IL values: `v12[2]` is fed by the call's argument kinds (the `_Inc` argument is the iterator's
address, an address of a local) and scaled by the callee's `+0xA8`; `+0xAB` comes from `sub_10B55A1A`'s loop nesting
of `_Inc`. The source lever is therefore the argument expression at the call (address-of-local vs value) or the
callee's loop shape, not the block weight. [C terms; I which of the two]

### Which inputs are local, and what reachability counts (2026-12-08)
**The `+0xAB` share is local, not a program aggregate.** `sub_10B55A1A` walks `*(this+3)`, the function's own
outgoing-call list (the same field `sub_10B21B77`/`sub_10B219C6` recurse through), and counts marked items per call;
it is a property of the callee's own IL. For identical bodies (the `~cPedestrianBase` and `_Inc` cases) the model's
share equals CD2's, so the "share near 55 / 100" needed to raise those sites is not available. [C]
**The other inputs move the value the wrong way or are local.** refs (`+0x88`) are a program-wide sum but only feed
the early accept (`d - d/(2*refs) < 65`); the final speed value uses the unreduced `d`, so more or fewer references
cannot cause these rejects. `v12[0]` is a per-call-site benefit sum; the model has 0, and a larger CD2 value would
**lower** `d` (more inlining). `v12[2]` is `1 + 4*(argument count)` plus the caller's `+0xA8` share; the model has 5
(one argument). A zero-argument call gives 1, which for `_Inc` alone reaches `v16=171`, `v=136` and rejects (`_Inc`
is the one site an argument-count difference could explain), but for `~cPedestrianBase`/`cStringc` even 0 arguments
leaves `d=115/103 < 136`, so they cannot reject on the local inputs at T=136. [C values; I argument count]
**Reachability follows IL direct calls only.** `sub_10B21B77` and `sub_10B219C6` propagate the keep/inline bit through
`this+3`, the callee list; data/vtable/script-method/factory references are not followed. `sub_10B6A525` sums only the
kept functions, so CD2's size is the IL-**call-reachable** set from the external roots, while the model's phantoms
make every kept function call-reachable (556,430). That can put CD2's (per-partition) size under 50k and give T=136
globally without a separate size mechanism, and combined with per-object c2 invocations it also explains the per-file
brackets; the per-object link test (one /GL object per c2 call, logging `sub_10B6A525`/`sub_10B53857`) is the
confirmation still to run. [C code; I combined hypothesis]

### Pass/keep lab and the call-graph limit (2026-12-08)
**The call-graph classification is not answerable from the binary's facts.** `target_facts.json` has 15,877 modelled
functions with `call` (11,017) and `branch` (3,104) edges, but the entry 0x823BF8C8 and the CRT/XDK callers are not in
it, so the graph is disconnected; seeding a BFS with "no incoming direct edge" marks 14,463 roots and reaches all
15,877, and every disputed caller comes out reachable. The real roots (the linker's external-reference list) are not
in the game image, so transitive call reachability cannot be reconstructed from the facts alone. [C limitation]
**The +0x3B (node+59) external flag is copied from the /GL object, not set by a local `or 8`.** The `+0x3B` writes in
c2.dll are `or 0x10/0x40/0x80`/mov on other structures; no resolver sets bit 8 there. The likely source is the IL
reader's function header (the linker-supplied "referenced from outside" flag), so whether an internal vtable/data
reference sets it depends on the linker's /GL metadata, which the image does not carry. [C code; I source]
**The lab link refutes the second-pass idea for an exported-vtable virtual.** A probe with a call-reachable `Use/g`
and a vtable-only `V::f` (both calling a >100-byte `g`), linked `/LTCG /OPT:REF` with the traced c2, shows **one**
`sub_10B7624D` entry, **one** size (`sub_10B6A525` = 143) and one threshold pass (143 -> 136), and the per-function
driver compiles `GetV`, `GetV`, `??0V`, `g`, `Use` and, **last, the vtable-only `V::f`** in the same run. There is no
second c2 invocation and no separate small-program size. So in this construction data/vtable references root the
virtual into pass 1 and it is counted in the same size; the "pass 2 = data-only functions, size 136" hypothesis is
not supported. (Caveat: the probe's vtable object is exported; an internal-only vtable was not tested.) [C]

### What the keep bit controls (2026-12-08)
`node +0x4C` bit 0x20 gates **code generation**, not just the size sum. `sub_10B75FA5` (which runs the per-function
inline passes and `dop2_Driver`) has exactly one caller, the bottom-up loop in `sub_10B7624D`, and that loop only
enters a function with `(+0x4C & 0x20) != 0 && (flags & 2) == 0`. A function without 0x20 is **not compiled** in that
invocation. What happens to it is in `sub_10B21E77`: the second loop calls `sub_10B55C50(node, 0)` (the older
pre-cost-model candidate check), clears 0x20, and prints `"not allowed to be inlined (globally unreferenced)"`; the
0x2000 root flag is set from `node+59` bit 8 (externally referenced) and propagated through the IL **call** lists
(`sub_10B21B77`). So a non-kept function is neither compiled nor an inlining candidate; there is no in-driver alternate
codegen path. [C]
Consequently a function present in CD2 must have had 0x20, i.e. it was reachable from an external root. A virtual
reached only through a vtable is such a root only if the data reference sets `node+59` bit 8; if it does, the function
is kept, compiled by the same loop and **counted in the size** exactly like a call-reachable one, so the reachability
split does not by itself change its inlining. If internal data references do **not** set the external flag, such a
function would be non-kept and not compiled, so it could only appear through a second c2 invocation (the partition
lead). [C code; I which]
The direct `b`/`bl` counts from the harness cache (`opt_ref_cd2_refs.json`) do not split the disputed sites either:
callers `??_GPedestrian` 3, `??_GcObjectInstigatorEvent` 1, `??_GcFinalMissionBarrier` 0, `RemoveTimeOfDayEvent` 1,
`~cTimeOfDay` 1, `CreateDynamicObstacle` 0, `OnExitAttackState` 2; callees `~cPedestrianBase` 1, `_Inc` 7, set
`erase` 1, `_Erase` 2. The rejecting and the expanding sets both contain 0-call (data-only) and multi-call functions,
so there is no per-function data-only vs call-reachable rule visible here. [C counts]

### Per-file optimisation flags test (2026-12-08)
**The branch selector is /Ot vs /Os.** A probe compiled with the project flags (/Ox) logs the callee flag word
`inline record +0x72 = 0xA00105` (bit 0x800000 set), `dword_10C262EC = 1`, and the **speed** compare fires (Branch A).
With `/Ox /Os`, and with `/Ox` replaced by `/O1`, the same callee logs `0x200105` (bit 0x800000 clear),
`dword_10C262EC = 0`, and the **size** compare fires (Branch B). So 0x800000 is the `/Ot` selector as suspected. [C]
**But CD2's files were not /Os or /O1.** Plain-compiling the disputed files with the project flags + `/Os` (and with
/O1 replacing /Ox) and comparing each matched function (`verify_src.plain_command` + `coff.compare` via
`cd2.compare_file`) loses most exactness: baseline vs /Os (and /O1) is Pedestrian.cpp 34/41 -> 18/41 (18/41),
cTimeOfDay.cpp 52/60 -> 25/60 (25/60), cVehicle.cpp 111/119 -> 43/119 (43/119), cSucknBlowGun.cpp 41/49 -> 17/49
(17/49), cCharacterEntityIF.cpp 208/216 -> 120/216, cFinalMissionBarrier.cpp 20/27 -> 9/27. The disputed callees are
100% plain-exact at baseline and much worse under /Os: `~cPedestrianBase` 58.6%, `_Inc` 17.1%, `~cTimeOfDay` 21.5%.
Since CD2's copies of those bodies are byte-identical to the **/Ox** builds, CD2 did not compile these files with
/Os or /O1; the per-file flag hypothesis is **refuted**. [C]
Note the caller/callee share one file for both pairs (`??1Pedestrian`/`~cPedestrianBase` in Pedestrian.cpp,
`RemoveTimeOfDayEvent`/`_Inc` in cTimeOfDay.cpp), so a per-file flag cannot give a /Os caller a /Ot callee; only a
per-function pragma could, and that would be speculative. The branch is confirmed; the opposite decisions are not
from per-file flags. The per-file threshold (partition) hypothesis was the remaining compiler-side candidate at that stage; the one-run
pass/keep lab and the 136 result later superseded it (see Final model). [I]

### Per-file threshold intervals and compile order (2026-12-08)
Each disputed site gives a bound for the effective inlT its **own file** must have had in CD2 (inline iff value < T):
Pedestrian.cpp `~cPedestrianBase` value 111 rejected -> T <= 111; cCharacterEntityIF.cpp `~cObjectInstigatorEvent` 111
expanded -> T >= 112; cTimeOfDay.cpp `_Inc` 133 rejected -> T <= 133, and `~cTimeOfDay`'s erase is expanded (value < T);
cVehicle.cpp `cStringc` 95 rejected -> T <= 95; cFinalMissionBarrier.cpp value 99 expanded -> T >= 100. Against the
bracket values 104 + {+32,+24,+16,-8,-16,-24} = 136/128/120/96/88/80 the intervals land on bracket values (Pedestrian
96/88/80, cCharacterEntityIF 136/128/120, cTimeOfDay 128/120/96/88/80, cVehicle 88/80, cFinalMissionBarrier
136/128/120), so a **different threshold per file/partition** fits the data; no site needs a non-bracket T. [C values;
I partition]
**Compile order is ruled out for the Pedestrian reject.** The inline record (`node+0x80`) is created by the IL
reader/merge, before codegen; node `+0x60` is written at codegen. The candidate gate in `sub_10B58E09` tests only
node `+0x80 != 0`, node `+0x4C` bits 2/0x10 and `dword_10C262D8`/`dword_10C26A60`, **not** `+0x60`. So a not-yet-
compiled callee is a candidate with cost 0 and would be **accepted** (0 < T), never rejected; compile order can only
cause more inlining. Also `??1Pedestrian` and `~cPedestrianBase` are both in `src/AI/Behaviour/NPC/Civilian/Pedestrian.cpp`
(same object/partition) and the model's test saw cost 116, so the callee was first. The Pedestrian reject cannot be
compile order. [C code and file ownership]
**`_Inc`'s v12[2] is the per-argument benefit.** In `sub_10B56471`, `v7[2]` starts at 1 and adds the profile constant
(4, `dword_10C37458`/`0x5C`) for each call argument, plus the callee's `+0xA8` share when flagged. The `_Inc` site has
one argument (the iterator address), so `v12[2] = 1 + 4 = 5`. CD2's reject needs `v16 >= 170`, i.e. `v12[2] <= 2`: a
call with **no counted argument** (value 1) would give `v16=171`, `v=136` and reject. Since our plain build of
RemoveTimeOfDayEvent is byte-exact, the source arguments match CD2's; that makes the `_Inc` site support the lower
per-file threshold rather than a source difference. The same arithmetic (`1 + 4n + share`) is the lever if a source
shape is tried. [C code; I which]

### Cost cascade, first level (item 1)
The model's nested decisions were read from the same trace; the CD2 copy's own `bl`/`b` targets were disassembled.
- `??0cStringc@Fun_Runtime` (model 104, CD2 216): the model inlines the `basic_string<char>` ctor (cost 104, refs 17)
  at six sites. One level down, that `basic_string` ctor (model 104, CD2 216) inlines `cAllocator<char>` (cost 4,
  refs 2) at every site; CD2's out-of-line basic_string ctor (0x82456188) calls `0x82456070` once. So the gap is
  inside the model's basic_string ctor (104 vs 216), not the allocator; the next descent is that ctor's decisions.
- `cVectorip::clear` (model 68, CD2 104): the model inlines `end()` (cost 8) twice; CD2's copy calls `0x82F17B20`
  once. That is not `__savegprlr`: it is a 4-argument function with a 0x60 frame, saves r31, and calls
  `0x82F1EB18` (it throws on a length/range error), so the 36-byte gap is an error-checking helper call + frame,
  not more saved registers. [C: disassembly]
- set `erase` (model 1216, CD2 240): CD2's copy calls `_Erase` (0x82776898) and `_Inc` out of line; the model's
  `_Erase` tests (under `?_Parent`) are **rejected** (cost 92, refs 3, weight 1e8, value >=136), so the model's 1216
  is not `_Erase` inlining and is likely a different erase overload (the caller name is truncated in the log). The
  first differing erase decision is therefore not identified yet; it needs the overload-specific caller name.
The model's `cStringc`, `clear` and `erase` have **no map entry** (fully inlined at /OPT:REF), so a word-level body
diff needs a forced-out-of-line link (a phantom kept with `inline_depth(0)`/result used, or a per-file link);
that is the next step for these three. [C first-level; I bodies]

### Branch and bit 0x100 (item 2)
Every disputed call had `dword_10C262EC = 1` and call flag bit 1 clear, so **all of them take Branch A** in the
model's link. The callee flag word (`inline record +0x72`) is 0xA00105 for `~cPedestrianBase`, `~cObjectInstigatorEvent`,
`~cFinalMissionBarrier` and the `cStringc` ctor, and 0xA00005 for `_Inc`, `begin`, `SetAsOrphan`/`Release`,
`_Erase`/`size` and operator new. The only differing bit is **0x100**, the bit c2scope's pipeline labels `has EH` (`il_pipeline.md`);
`sub_10B79415` copies the word and sets `dword_10C262F0 = flags & 0x100`, read only by `sub_10BCF4C0`, the
reader's exception-region parser. It is **not C++ /EHsc**: the game objects (`Pedestrian.cpp`, `cTimeOfDay.cpp`)
were compiled with no `-EH` flag (see the EH bullet above), and the model sets the bit without /EH too, so it is
a destructor/cleanup property. It is also not a branch selector; the branch comes from 0x800000 (set in both
0xA00105 and 0xA00005). [C]

### Guards for the two sites (item 4)
`guards_trace.py` logs the depth, `n255`, `n35000`, the `sub_10B56419` veto and the candidate gate. Both sites:
depth 0 (the depth guard `dword_10C37404` is 0, so skipped), `n255_1` 1 or 2 with `n255` 254 (the `n255_1 > n255`
test passes; `n255 != 255`), `n35000` 30-70 (far below 35000), veto return 0, node `+0x4C` 0x1CEA/0x1CEE (bits
0x10 and 0x2000 clear), inline record `+0x80` non-null. So **none of the guards explains the opposite decisions**;
the difference is an input outside this set. [C]

### Reference counts measured in the same trace (item 4)
The IL counts (`node+0x88`) are: `_Inc` **7** (CD2's stated 7), `?size` 2,
`~cPedestrianBase` **6**, `~cObjectInstigatorEvent` 7, set `erase` **3**, `Release` 40, `SetAsOrphan` 54, operator new
669. The 3 `erase` references are the bodies `?RetEventID@cTODNotification`, `?_Right@?$_Tree...` and
`??0const_iterator@?$_Tree...` (one reference each); CD2's `b`/`bl` count of 1 is only the surviving out-of-line
calls, a lower bound, so 3 is not necessarily an over-count. So the body-count (`VL_IL_COUNTS=1`) run is the
estimate run: it keeps all 14,873 matched exact at 120..136. For the disputed callees the count is **not** the missing input: the template
callees already equal CD2's stated count for `_Inc`, and `erase` is over- rather than under-counted. The estimate run is exactly the proposal: `here` is the /Ob0 IL count, and a phantom is added only where refs - here > 0; the counts above show that for these callees it adds none (or too many, for `erase`). The WIPs are cost/weight.

### Smaller answers
- **The vanished phantom getters were dead-call elimination, not inlining.** `phantom.py` already returns a single
  call's result for exactly this reason: "c2 deletes a call whose result nothing uses when the callee has no side
  effects, and merges identical calls". With `#pragma inline_depth(0)` the call is not inlined, but if the result is
  discarded c2 removes the call; the getter then has no live reference and /OPT:REF drops it from the image. That is
  why returning the result kept them. So a phantom reference counts only if the call survives: **the result must be
  used**. The pragma is honoured (the call stays out of line); it is not what kept the function. [C: `phantom.py`
  comment and the observed getter behaviour]
- **Unused side-effect-free calls**: the reference count at `+0x88` is taken before this removal, but the removed
  call no longer keeps the callee in the image; the count and the image disagree. [C order]
- **One `/d2` per link**: the table registers each `-inl*` separately and the linker forwards one `/d2` string per
  option; only one is accepted per link (observed). [I]
- **Taking an address**: in /GL code it is an IL reference, so it raises `+0x88` (and address-taken functions are
  also flagged); in a native object it is external, roots the function and sets `+0x20` bit 0x2000, disabling the
  bonus, but does not raise `+0x88`. [C for the gate, I for the address-taken flag detail]

### Model proposal and the measured runs (2026-12-08)
The important consequence for `verify_ltcg.py`: a single forced `-inlT` cannot reproduce CD2, because the size branch
(inlS=60) and the speed branch (inlT=104+bracket) are decided by the callee's flags, and the bonus's two formulas need
the **IL** reference count. Proposal for the models' inputs:
1. **Link `/OPT:REF`** (not NOREF): only then does c2 apply the once-referenced bonus, as CD2 did.
2. **Reference counts = IL references**, not machine calls: use the /Ob0 body counts (`VL_IL_COUNTS=1`), and phantom
   calls only for the references from unmodelled functions. For a callee whose callers are all modelled c2's own count
   is already correct, so no phantom should be added; `b`+`bl` from CD2 undercounts every site CD2 inlined.
   `sub_10B22030` proves the count is the symbol-reference count (before inlining).
3. **Threshold: use a fixed effective 136 in the model; do not recompute the bracket from the model's size.** The
   code's rule is inlT = 104 + the bracket of *that link's* /OPT:REF-reachable size (inlS always 60); the trace confirms
   it (size 141 -> +32 -> 136) and that CD2's effective 136 is that +32 bracket (size <= 50k). The model's own link
   reports 556,430 because its root set is not CD2's (a different retained set or an explicit -inlT; the pass/keep
   lab shows a single c2 run, so per-module invocation is ruled out); following the rule on the model's own size gives 96 and flips four matched functions. So the model
   uses 136 as a parameter, and the 556k size is a known artifact to be fixed only if the roots are ever made CD2's.
   This is the one place the model deliberately hard-codes the bracket instead of deriving it.
4. The residual per-site mismatches are then cost differences (our IL's inner inlining, which follows the reference
   counts) rather than a new threshold.

Gate-safe check of this proposal (all 14,873 matched functions exact): `/OPT:REF`, body counts, effective 136 keeps
all matched; so do 120, 124, 128 and 132. The difference is the WIPs: 120/124/128/132 make
`RemoveTimeOfDayEvent` exact, 136 does not (the `_Inc` value 133 crossing described above).
Measured with the `opt_ref/` harness (`vl_ref_whole2.py`, body counts `VL_IL_COUNTS=1`, phantoms to CD2's `b`/`bl`,
`/OPT:REF`; the 556,430-IL link's bracket is -8, so effective T means the link got `/d2:-inlT<T+8>`):
- effective 120, 124, 128, 132: **0 flips**, `RemoveTimeOfDayEvent` exact. All four re-measured 2026-12-08
  (`/d2:-inlT128`, `132`, `136`, `140` for 120/124/128/132; each kept all 14,873 matched, 1 NEW).
- effective 136 (`/d2:-inlT144`): **0 flips, 0 NEW** (all 14,873 matched exact; RemoveTimeOfDayEvent no longer
  exact because its `_Inc` call is inlined at 133 < 136).
- effective 96 (`/d2:-inlT104`): **4 flips, 3 NEW** -- flips `MakeNew`, `??_GcObjectInstigatorEvent`,
  `??_GcFinalMissionBarrier`, `~cTimeOfDay`; fixes `??_GPedestrian`, `RemoveTimeOfDayEvent`, `OnExitAttackState`.
- effective 80 (`/d2:-inlT88`): **3 flips, 4 NEW** -- the same flips minus MakeNew, plus `CreateDynamicObstacle`.

So 136 is **not** the only zero-flip value (120..136 all are); it is the one that loses `RemoveTimeOfDayEvent`. The
per-site trace above explains the WIP values; after the per-file-flag refutation and the one-run pass/keep lab, the
conclusion is that the remaining sites are WIP-source differences, not a different threshold (see Final model). [C/I]

### Final model and conclusion (2026-12-08)
**The model.** c2 makes **one run per link** (`sub_10B7624D`): one `sub_10B6A525` program size, one bracket and therefore
one threshold for the whole link (the pass/keep lab shows one driver entry, one size 143 -> 136). The test is
`sub_10B58209`: cost is the callee's **compiled byte size** at node `+0x60`, after the callee's own inlining; the IL
reference count (`node+0x88`) is counted by `sub_10B22030` over the symbol-reference lists before inlining; Branch A
(the callee has the `/Ot` flag 0x800000) uses the count-weighted speed formula against **inlT**; Branch B uses the
size formula against **inlS = 60** plus the once-referenced bonus. With `/OPT:REF`, the bonus is applied as read
(`inlocsa1..4`, `inlfcrmax`, `inlfcsa`). **CD2's effective threshold is 136**, the +32 bracket for a <=50k
/OPT:REF-reachable size, and the `/OPT:REF` bonus is in force. [C]
**The measured result.** The whole-program `/OPT:REF` model (`vl_ref_whole2.py`, `VL_IL_COUNTS=1`, phantoms to CD2's
`b`/`bl`, effective 136) **keeps all 14,873 matched functions exact (0 flips, 0 NEW)**. Effective 120/124/128/132 are
also zero-flip but lose only `RemoveTimeOfDayEvent`; 136 is the value that reproduces the matching set. [C]
**The remaining disputed sites are WIP-source questions, not a compiler mechanism.** Their model values are below 136
with inputs local to our source (Pedestrian `~cPedestrianBase` 111, `RemoveTimeOfDayEvent`'s `_Inc` 133, `cStringc`
95), and the compiler-side candidates were tested and ruled out: per-file `/Os`/`/O1` (the disputed bodies are
byte-exact only under `/Ox`), compile order (a not-yet-compiled callee has cost 0 and would be *accepted*, and both
Pedestrian functions share one file), the call form/tail idea, the guards (all logged and passing), a second c2 pass
(the lab has one run), and the call-site aggregates (`+0xAB` is local, refs only feed the early accept, the `v12`
terms move the wrong way). The next step is therefore source-side: callee inline eligibility (Pedestrian's base
destructor user-declared and defined out of line, avoiding the vptr restores an explicit body adds), container/iterator
types (`RemoveTimeOfDayEvent`'s step as a non-inline wrapper such as a Fun_Runtime set rather than the inline STL
`_Tree::_Inc`), and callee identity (`CreateDynamicObstacle`'s 0x82456188 is probably `cStringc`'s own constructor with
more expanded into it, not our 104-byte `basic_string(const char*)`). [C/I]
**Open, untested:** an internal-only (non-exported) vtable in the pass/keep lab, and the per-object link (one `/GL`
object per c2 call, logging `sub_10B6A525`/`sub_10B53857`). No gate/source/config changes; experiments stay under
`build/`. [I]

**Integrated into `tools/verify_ltcg.py` (2026-12-08).** Both models now link `/OPT:REF` at effective 128 (the
bracket value inside 120..133, the range all matched functions and the plain-exact `RemoveTimeOfDayEvent` allow),
with the `opt_ref/` harness's inputs: /Ob0 body counts, phantom callers to CD2's `b`/`bl` counts (cap 16), pairing by
relocation and by position in the NOREF whole-program image, CD2-evidence function escapes, kept virtuals rooted, and
a second link that gives a phantom to a kept function the first discarded. The reference plan is computed from the
game by `facts record` and stored in `config/target_facts.json` (`reference_plan`, with each file's
`function_escapes`); the whole-program gate recomputes it and fails when the recorded one is stale. A/B against the
NOREF tool over all 14,873 matched functions: per-file 0 lost, whole-program 0 flips, `RemoveTimeOfDayEvent` exact in
both, all self-tests pass (the per-file harness `opt_ref/vl_ref_pf.py` had measured the same). The `opt_ref/` scripts
patch the pre-integration tool (commit f9af553) by source replacement and do not apply to the current one. [C]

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










