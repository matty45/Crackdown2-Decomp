# Changes made to the Crackdown 2 IDB

IDB: `<CD2 dir>\default_patched_vibe.xex.i64` (title-update build only).

## 2026-10-23: function repair and library naming

**Backup taken first:** `Crackdown 2\backup_2026-10-23_before_auto_naming\` holds the `.i64` plus the unpacked `.id0/.id1/.nam/.til` as they were before any change. The database had been left unpacked when an IDA worker was cut off the day before, so the unpacked files are the newest state. To roll back, close IDA and copy all five files back.

1. **Created 21,761 missing functions.** Functions went from 53,005 to 74,766, using jeff's function starts and sizes (`.pdata`, SEH data and control-flow analysis; see `docs/feasibility.md`, section 3).
   - 135 jeff starts fall inside an existing IDA function and were skipped.
   - 12 could not be created.
   - Both lists are in `data/symbols/review_uncreated_functions_2026-10-23.csv` (147 rows).
2. **Applied 14,732 function names** from unique 1:1 exact matches against RuffKing (markers stripped) and Burn:
   - 12,044 RuffKing full-detail matches (instructions with registers and small offsets, ≥6 instructions);
   - 2,518 RuffKing mnemonic-only matches (≥8 instructions, identical length);
   - 311 from Burn.
   Names are the mangled reference names (IDA demangles them for display). Each named function has a function comment `auto-name 2026-10-23: <source> <match type> match`. Nearly all are library code (XDK, Scaleform, Havok, Wwise, Kynapse, CRT). The full list is `data/symbols/auto_names_2026-10-23.csv`.
3. **Existing names were never overwritten.** 141 functions that already had a user-assigned name kept it. Their reference suggestions are in `data/symbols/review_kept_names_2026-10-23.csv` for manual review. Some are placeholders (e.g. `default_0017` → `??0GWaitCondition@@QAA@XZ`); others are descriptive hand names (e.g. `MoppVM_AabbCast_queryRayOnTree__84opcodes` → `hkMoppAabbCastVirtualMachine::queryRayOnTree`).
4. The database was saved after steps 1–3.

## 2026-11-29: the decompiled code synced in

**Backup taken first:** `Crackdown 2\backup_2026-11-29_before_decomp_apply\default_patched_vibe.xex.i64` (packed, SHA-1
`ff19c44c…`, identical to the database as it was). To roll back, close IDA and copy it back. `revert()` (below) also
undoes the sync address by address.

What the matched code proves went in through `tools/idb_export.py` (repository side) and `tools/ida/apply_decomp.py`
(IDAPython), from the 15,107 matched functions (exact only: none marked work in progress):

| Layer | Result |
|---|---|
| types | 3,730 types from a PDB linked from every `/Z7` object, imported with the PDB plugin's names left out (no name added); a forward declaration for each type our headers only declare |
| layouts | 1,966 class layouts checked against the compiler's records; IDA's import had 37 wrong (it lost a 16-byte alignment: `Equip::cCWFirearm` ended at 0xAA8, not 0xAB0, so `cChainGun::m_fBarrelSpeed` read as `m_unmodelledAB8`). 18 rebuilt as fixed-layout structs, which put the other 19 right; none differs now |
| vtables | 1,704 `<Class>_vtbl` structs from CD2's own tables, slots named after their methods and typed with the slots' prototypes |
| bounds | 663 functions IDA ended early (mostly after `bl atexit`) extended to their matched size |
| names | 15,095 matched functions (12 folded copies go in their owner's comment). 112 had a non-dummy name, replaced and logged; 8,066 per-file copies of one name (header-constant initializers) carry IDA's `_N` suffix. 12,630 addresses their references and data reach (callees, globals, vtables, slot targets); 47 hand or script names there kept |
| protos | 14,212 matched functions and 2,602 referenced ones; the 884 without one are adjustor and vcall thunks. A `float` return is declared `double` (`FLOAT_RETURN_DOUBLE`): Hex-Rays for PowerPC read a float in f1 as half the register (`double v3; return *(&v3 + 1);` in all 88 such functions); as `double` they read `return this->m_fMaxSpeed;` |
| data | 9,869 globals and vtables typed, each with a comment naming the file that defines it |
| frames | 387 stack frame members named after the stack locals (`0x70+var_20(r1)` reads `0x70+it(r1)`), 160 of them typed; the rest keep IDA's type, whose size differs |
| comments | 15,095 function comments, which first held the function's source and were then rewritten with `function_source=False` to hold only its file, line and match; 31,423 source statements placed above their first instruction in the 11,794 functions whose plain code is CD2's (a statement written over several lines in full: `103-104: return …;`) |
| Hex-Rays pass (10,577 functions) | 19,921 source statements as comments on their statements (not the function's own declarator line) (each on the statement making the line's call, else the first in its addresses; an `if`/`for`/`while`/`switch` after its condition, a `do` after its `while (...);`, a `return` on the epilogue's code with its own line; a statement over several lines in full); 1,584 numbers shown as the source writes them (hex, enumerators); 3 goto labels named after the source's; 62 casts the source writes put back on the member or variable they cast (an inline accessor such as `RetChainGunPrototype()` casts `m_pPrototype`; inlined, the cast left no trace), and a variable the source declares from a cast typed and named after the declaration (`cTrafficLight::UpdateRenderMatrix`'s `pPrototype`); 313 stack locals named and typed (76 without a unique frame slot left alone). Every one of these functions prints with no orphan comment |

Hex-Rays still decompiles all 200 functions of a random sample, as before. Names went from 30,712 to 57,723.

Hex-Rays user settings the pass does not set, and why: union member selections (the source rarely names the union
access Hex-Rays sees: Lua's `clvalue()` hides it in a macro, and a matching member name was as likely another
struct's; a first version set 29, all removed), collapsed items (`iflags`, view state only) and user-defined call
types (nothing in the source or CodeView gives them). Optimized code has no CodeView records of the locals it keeps in
registers; only those the source declares from a cast get a name and type (from the declaration).

**hrtng on this machine:** its autorename (`DISABLE_AUTORENAME = NO` in the install's `cfg\hrtng.cfg`) names a
variable after the comment on its assignment, so the pass's source-line comments turned `v3` into `· 33: switch (…)`.
It is off through a user override, `%APPDATA%\Hex-Rays\IDA Pro\cfg\hrtng.cfg` (`DISABLE_AUTORENAME = YES`); the install's
file is unchanged. hrtng warns that some of its other features rely on autorename.

**Worker crash during the first frames run:** a dangling member reference in the script (fixed) crashed the IDA worker
before anything was saved. The worker's unpacked files are in
`Crackdown 2\default_patched_vibe.xex.i64.crash-20261129T200621Z-frames-layer\`; the database was reopened from the
`.i64` saved just before, and the layer run again.

**How it works, and what to know before running it again:**
- It runs in any database of `default_patched.xex`, whatever its name: the export carries the entry point and
  hashes of 257 matched functions' bytes, which the database must match. Rerun after new matches with
  `py -I tools/idb_export.py`, then `apply()` and `hexrays()` in IDA (the script's header has the commands). A second
  run changes nothing; the Hex-Rays pass redoes only the functions whose export changed.
- The netnode `$ cd2 decomp` logs, before the sync's first change at an address, its name, type, end, comments,
  frame members and every Hex-Rays user setting the pass changes (local variables, comments, number formats, labels,
  unions); `revert()` restores them. Tested on three functions (names, types, frame members, all Hex-Rays settings
  back as before), then re-applied to the identical state. The pass replaces only its own settings on a re-run: a
  comment, number format or label someone else set stays.
- The PDB plugin refuses a PDB whose GUID and age differ from the image's CodeView record (`$ PE header`, blob `s`).
  The types layer sets that record aside for the plugin call and puts it back byte for byte.
- The plugin skips a type name the database already has, and the database refers to types by ordinal. A later
  import therefore sets the types an earlier one added aside first and makes their ordinals aliases of the new
  definitions: tested by changing a member, re-importing (3,394 types updated) and seeing the fresh layout.
- IDA's own `_vtbl` structs from the PDB pass a hidden return pointer after `this`; CD2's compiler passes it in r3,
  before `this` (130 matched functions return a class by value, every one so). The sync's structs replace them.

## Type import: not completed
- **Attempt 1:** export RuffKing's local types as C declarations (16.7 MB, 43,061 types) and parse them into a temporary type library. This failed: IDA's printed C++ declarations don't round-trip through its parser (templates and `::` scopes), so only 38 types parsed after 17 minutes. Nothing was copied into CD2.
- **Attempt 2:** export RuffKing's types into a binary type library (`Crackdown 2\ruffking_types.til`) to attach to the CD2 database. It was still running very slowly in the RuffKing IDA worker when the session stopped. If the file appears, attach it in IDA via *View → Type libraries → Load* (it never modifies CD2's own local types).
- Meanwhile, `resym` produces full C++ headers straight from the RuffKing PDB (`docs/feasibility.md`, section 7). That is what the decomp workflow needs anyway.
- CD2's own 93 local types were left untouched (the type count is now 94).
- Attempt 2 was abandoned. The RuffKing worker ignored the close request and had to be force-stopped, so no `.til` was written.

## Reference IDBs (RuffKing, Burn): not modified
These sessions only read from them. Both were left unpacked (`.id0/.id1/.nam/.til` beside the `.i64`) because IDA workers were cut off: an MCP disconnect on 2026-10-22, then the forced stop of the stuck RuffKing worker on 2026-10-23. IDA restores from those files on the next open. Since nothing was changed, deleting them and using the packed `.i64` is equivalent. RuffKing's untouched `.i64` (2026-10-18) is also backed up in `RuffKing internal\backup_2026-10-23_before_worker_kill\`.
