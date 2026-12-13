# Open functions: what was tried

One entry per open function whose attempt was removed from its source file: what is reproduced, what differs, what was
tried and ruled out. `cd2.py show <address>` prints every entry that names the address, so read it there; nobody needs
to read this file from the top. A function whose source stays in its file is tracked instead as a work-in-progress
entry in `config/matched_functions.json` (`"matching": false` with a `"note"`), which `show` prints too.

Add an entry when you remove an attempt that taught something, under the file that owns the address. Lead with the
function's name and address (`0x82773E90`, or a range `0x82489C08..0x82489C30`), then one short paragraph. Name the
callees and globals that block it by address too, so `show` on them finds the entry. Remove the entry when the function
matches. Reusable mechanisms (a source shape and the code it produces, shown with an A/B test) go in
`docs/matching-notes.md`, not here.

## src/Activity/LongDistanceProps/cLongDistancePropManager.cpp

- cLongDistancePropManager::HandleAttributes (0x823DA998): the command loop, CMD_MAXPROPS field store and vector reserve
  call agree, but rwSwap32 followed by narrowing lets the compiler eliminate CD2's full swap sequence (25/49 words).
  _byteswap_ulong instead folds the payload load into lwbrx (24/49); neither probe was retained.

## src/Activity/SpawnPoint/cSpawnPoint.cpp

- cSpawnPoint constructor (0x823D1F80): Burn's 0x50-byte base layout and CD2's GUID handler at +0x54 establish the
  0x70-byte class. Initializer-list and body initialization, a single captured UID increment and novtable probes did not
  recover CD2's initialization scheduling in either build. Probes removed.

## src/AI/cTRCamLookAtStop.cpp

- cTRCamLookAtStart constructor (0x82487458): recovered tTCamCutParams at +0x90 with a vector, typed cGameBase safe
  pointer and FOV. Default member construction followed by event type 1, vector Zero(), null safe-pointer assignment
  and FOV 60 reproduces the operations, but retains this in r31 across cBasePatrolRouteEvent's call; plain diff has
  68 instructions against CD2's 61, and the local LTCG check reaches 7.4%. CD2 uses the base constructor's returned
  pointer directly (0x824BFA80, unscaffolded). Probe removed; the reference-named typed layout remains. Cause: the
  base constructor's kill set, not its return value (matching notes, "Registers that survive a call"): match 0x824BFA80 as a leaf first.

## src/AI/cBreachHole.cpp

- cBreachHole::ChangeState (0x8246FB40): the natural ExitState(old)/assign/EnterState(new) body is plain EXACT. Local
  LTCG specializes it to 2/27 words and changes the existing StartDeActivateBreachHole from exact to 12/24 words; body
  and claim removed. Do not add fake calls to retain the original ABI.

## src/AI/cAiPlayer.cpp

- cAiPlayerPrototype::HandleAttributes (0x823EB318, 372 bytes): the command loop, both GUID prototype lookups
  (0x823D0010 GetAs_RWSGUID, 0x82656920 FindPrototypeById) and the gang-index/bool stores agree (48.4%). The two
  16-bit attribute reads compile to CD2's six-word `rlwimi`/`extrwi`/`extlwi`/`or` swap only with a source shape not
  found: inlining `GetAs_unsigned_short` as a low- or high-half swap gives three or four words, and narrowing
  `rwSwap32` does too. The shared-header probe was reverted; the command loop needs that accessor's real inline body.

## src/AI/cCharacterEntityIF.cpp

- `cCharacterEntityIF::IsTargetBlocked` (0x823F4FD0, 116 bytes, 6 direct callers; reference build's name): the body is
  `if (!m_bCheckingTargetBlocked) return false; return pWeapon->vf279(RetCharacter(), pTarget, vecPos,
  vecTargetFocusPoint, vecHitPosition, pBlocker, nCollisionFilterIndex);`. A caller (0x8244F3C0) sets r4=character from
  the safe pointer and forwards r5..r10 (pTarget, the two const Vec3 refs, two out refs, the byte) unchanged into slot
  0x45C, so the true slot-279 signature takes `CHARACTER::cCharacter *, cGameBase *, Vec3 const &, Vec3 const &, Vec3 &,
  cGameBase *&, unsigned char &` and returns bool. Blocked: cDynamicBody.h declares `virtual void vf279()`, and
  cCWFirearm.h / cCWHeavyWeapon.h override it as `void vf279()`; correcting the base signature re-spells those overrides
  (and their manifest/alias symbols), so it belongs to the cDynamicBody slot-279 owner. The source was not kept.

- `cCoverAgent::ActivateAgent` (0x823F3B58, 136 bytes) is already declared in include/AI/cCoverAgent.h: it creates the
  cover agent, and for the old `m_pCoverPoint` at +0x64 whose flag byte +0x31 has 0x10 set, stores 6 at +0x30 and clears
  bit 0x10, then repoints +0x64 at the argument and stores 1.0f at agent+0x10 before SetActiveAgent. Blocked: cCoverPoint
  (include/AI/cCoverPoint.h) is a no-layout STAND-IN, so +0x30/+0x31 cannot be named without its base chain (the no-pad
  rule); it waits for cCoverPoint's layout.

- `RetPosFromDirection` (0x823F1060, 192 bytes, VMX) is a static `Vec3`-returning helper (hidden return in r3, object in
  r4, OldVec3 in r6/r7, distance in f1): `Vec3 pos = pObject->RetPosition(); return pos + dir * fDistance;`. Its callers
  are RetPosFromYaw (0x823F0FD8) and RetPosAwayFromObject (0x823F1120), which first build the direction from
  `AngleToVector` (0x82297EE8) or from `pA->RetPosition() - pB->RetPosition()`. Blocked on adding Vec3 `operator+` /
  scalar `operator*` (vector multiply/add) to include/fun_runtime/vec3.h; CD2 emits `vmulfp128` + `vaddfp128` on the
  Vec3 storage.

- Enum registration `RegisterValues` of cMovementTypeScriptRegistration (0x823EECB0), cFaceTargetScriptRegistration
  (0x823EEF80) and cAttackStateScriptRegistration (0x823EF120): keys, values and order are recovered (face target 0, 30,
  90, 181), and direct Lua pushlstring/pushnumber/settable sequences give the right calls (movement type: 58
  instructions against CD2's 60). CD2 anchors its float reads at 0x820F2444 and 0x820F7680, outside the current LTCG
  pool model, with a preserved constant-base register and frame that plain and LTCG builds miss; search did not resolve
  them. Probes removed; investigate the original constant-pool context before retrying.

- "Wander" (0x823F2C38): 112 bytes, 26 of 28 words (95.9%). Its body is
  `pAgent->vf21(m_n4F8, m_n500, false, Fun_Runtime::g_GlobalConstants.CONST_FLOAT_0)` guarded by the bool parameter
  after `SetActiveAgent(CreateAgent<cPedestrianWanderAgent>())`. CD2 materialises an extra `li r8,0` that has no reader
  and is not any argument (its vcall scratch is r7); the signature has exactly three GPR arguments. A-B: a bool
  parameter, an extra `false`, an `int 0` third argument, a local for the flag and the global CONST_INT_0 all fail to
  produce that dead constant; the remaining 27 words match. Probe removed, slot 21 of cPedestrianWanderAgent left
  undeclared.
- "SetCloseAttackStandingAttack1Anim" (0x823F3CB8) and its three siblings (0x823F3D68/0x823F3E18/0x823F3EC8): the four
  0x30-byte animation entries at 0xB4 and the two float arrays at 0x174/0x184 are mapped (CD2's five separate
  read-modify-writes of each entry's flags byte at +0x2C prove the masks 0x80/0x08/0x10/0x02/0x20), but the plain
  compiler merges the five bitfield updates into one and+or and reorders the stores. A-B: five volatile byte RMWs keep
  the stores separate but reload the byte each time (CD2 forwards the previous result and reloads only across the two
  float stores), and direct outer-class access orders the stores better than an inlined setter. 25.6-46.5%. Needs the
  original flag accessor shape; probes and the tentative cCloseAttackAgent layout additions were removed.

- "Chase" no-argument overload (0x823F4560): the body is
  `cChaseAgent *p = m_pCharacterBrain->CreateAgent<cChaseAgent>(); p->SetDefendedPosition(false, 0, Fun_Runtime::ZeroVec,
  1.0f); SetActiveAgent(p);`. CD2 passes 0x8383A850 (Fun_Runtime::ZeroVec) to SetDefendedPosition's `Vec3 const&`
  parameter directly, which only compiles that way when the global is a Vec3; our repo-wide ZeroVec stand-in is an
  OldVec3, so the implicit Vec3 conversion materialises a temporary (27.3%, 8 extra instructions). Changing ZeroVec's
  type would break the exact cPedestrianBase constructor that reads it as OldVec3. Probe removed; the global's type stays
  open (fun_runtime/oldvec3.h).

- cEjectedFromVehicleEvent constructor (0x823EC468, 176 bytes, type 0x2D) and cDiedEvent constructor (0x823EC790,
  160 bytes, type 0x0D): `cAIEvent(type, source)` plus `m_pEjector(ejector)` / `m_pKiller(killer)` and
  `m_eDamageLocationEnum(eDamageLocation)` reproduce CD2's 44/44 and 40/40 words (100% in plain and LTCG). They cannot
  check EXACT while their new vtables are emitted: the checker sees the shared folded data under several names and the
  0x8244D960 copy of RetScriptPosition as a second address. Proposed config/symbol_aliases.txt lines (maintainers):
  `0x820FC01C ??_7cEjectedFromVehicleEvent@AI@@6BcRegisteredClass@Fun_Runtime@@@ ??_7cDiedEvent@AI@@6BcRegisteredClass@Fun_Runtime@@@`,
  `0x82123D0C ??_7cEjectedFromVehicleEvent@AI@@6B@ ??_7cDiedEvent@AI@@6B@`,
  `0x826CC7C0 ??_GcEjectedFromVehicleEvent@AI@@UAAPAXI@Z ??_GcDiedEvent@AI@@UAAPAXI@Z`,
  `0x826DF8B8 ??_EcEjectedFromVehicleEvent@AI@@WBM@AAPAXI@Z ??_EcDiedEvent@AI@@WBM@AAPAXI@Z`, and an alias making
  0x8244D960 `?RetScriptPosition@cAIEvent@AI@@UBA?AVVec3@Fun_Runtime@@XZ` the same symbol as 0x8243E628. Claiming them
  without those lines turns cObjectInstigatorEvent's constructor (0x823EC280) WRONG DATA, so the sources were removed.

- `cCharacterEntityIF::SetScaledMovementSpeed` (0x823F3398, 696 bytes): the registration code at 0x823EDA78 binds the
  name "SetScaledMovementSpeed" to this address (SetMovementType 0x823F3650 and RetMovementType 0x823EC038 follow it),
  which corrects the guess that 0x823F3808 was that method. The body reads six character virtual speeds (cCharacter
  slots 0x588..0x59C through the safe pointer at 0x88), interpolates them against the target distance and finally stores
  a movement type (1..3) at 0x50C before calling the internal helper 0x823F3808 (also SetMovementType's tail call).
  Blocked: the character subobject behind 0x88, the global at 0x83803398 and the controller behind the brain's +0x1C
  are unmodelled; 0x823F3808 writes m_pAIEntity's word at 0x6C (inside cCharacterEntity's unmodelled Kaim::CEntity pad)
  and the controller's floats at +0x14/0x18/0x34.

- `CreateAgent<cFollowAgent>` (0x823F6E48): reaches 100% bytes when cFollowAgent's constructor is `__forceinline` in
  include/AI/cFollowAgent.h, because it then expands the stores at 0xA0..0xB0 after the out-of-line cMoveAgent
  constructor (0x8240E728) exactly as CD2. It still reports WRONG TARGET and, worse, emitting cFollowAgent's table turns
  14 previously EXACT CreateAgent instances (Primary/Secondary/Throw/UpperBody/Store/PickUp/Drop/Crouch/Uncrouch/Face
  plus the module initializers) WRONG DATA/TARGET, so the header change was reverted. Its table and the other open
  agents' tables must be fully modelled before this can be claimed.

- `cNonGameBase` safe-pointer assignments 0x823ECAD8 and 0x823ECBF0 (204 bytes each): each is an agent's inline setter
  that assigns its `Fun_Runtime::cSafeDeletablePointer<cNonGameBase>` member from a `cNonGameBase *` argument (the
  incoming pointer converts as `p ? p + 0x1C : 0`, the cNonGameBase-to-cScriptHost/cSafeDeletable adjustment) through
  a converting temporary, then relinks. `this` is the agent, not the pointer: CD2's list vptr is at +0x5C (payload
  +0x68) in 0x823ECAD8 and at +0x10 (payload +0x1C) in 0x823ECBF0, so the two belong to two different agent classes,
  neither modelled (their creators 0x823F5ED8 allocates 0x1C0 bytes and 0x823F65B8 allocates 0x2C). A stand-in whose
  safe-pointer member was at 0 reproduced 23.5% only, as the +0x5C/+0x10 offsets differ; probe removed. The setters
  wait for those agents' headers.

## src/AI/Behaviour/NPC/Cell/CellMinigun.cpp

- CellMinigun::OnAmbient (0x824C3C58): the body is `if (m_fInActivityTimer > 0.0f) m_fInActivityTimer -=
  RWS::Time::RetDeltaTimeSecs();`, with the field at NPCBehaviour's 0xB0 and the 0.0f float at 0x820F7680. CD2
  keeps `this` in r3 across the call to RetDeltaTimeSecs (0x827671D0, 183 callers, unscaffolded) and stores to
  0xB0(r3); the plain and per-file LTCG builds save it in r31 and restore it (4 extra instructions, 10.5%). This is
  the callee's kill set (matching notes, "Registers that survive a call"): 0x827671D0 must be matched as a leaf
  first. Probe removed.

## src/AI/Mission/AchievementMissions/cPebbleDashMission.cpp

- cCityGliderMission's deleting destructor (0x824898F8), HandleAttributes (0x824899B0) and five thunks
  (0x82489C08..0x82489C30) lie in cPebbleDashMission.cpp's split range but belong to cCityGliderMission's object: split
  fix for the next sync point.

## src/AI/Mission/AU/cBeaconMission.cpp

- tExplosionData constructor (0x82461278, owned by cBeaconMission.cpp): typed matrix/vector defaults and scalar
  assignments give 22/34 words in both builds; scalar initializer lists interleave the matrix stores and give 11/34.
  Explicit vector Set duplicates default stores. Official search found no improvement in 11 compiles; body and claim
  removed. Its typed declaration supports the exact explosion dispatch.
- `cBeaconMission::IsLocalPlayerInContainmentZone` (0x82467648): RuffKing's name and body shape
  (`if (!PLAYER::RetLocalPlayerCharacter()) return false; return IsPosInMissionZone(<position>);`) reproduce the
  triple null guard and the call, 50.8% with a named Vec3 local. CD2 builds the by-value argument as the
  `Vec3(const OldVec3&)` form (three scalar loads, w=1.0) while the declared slot-3 `RetScriptPosition` returns a
  16-byte `Vec3`, whose copy constructor does the whole-vector copy with w=0; the third guard also lowers to `bne`
  where CD2 has `beq`. Body and claim removed; resolving it needs the slot-3 return type settled first.
- `cBeaconMission::SetBeaconZones` (0x82467D80): RuffKing's body iterates `m_vAffectedZones` (the
  `cVector<RWSGUID>` now declared at 0x1B50) and stores `this` at `cCrowdZoneRuntime`+0xC0. With
  `CrowdZoneFindZone(*it)` (CD2 0x825F39F0) and a `SetZoneNextDensity` declaration whose third argument is the zone
  itself, the function is 33/33 instructions but 29/33 words: CD2 copies the zone to r6 *after* the
  `m_nDaysToReset` load (`lwz r5` then `mr r6,r3`), ours schedules the copy first, and CD2 reloads the vector end
  into r5 where ours uses r11. `m_nDaysToReset` (0x1B4C) and the vector are declared and checked; the zone type is
  in RuffKing's Crowd/Crowd/crowdZoneRuntime.h (CD2's +0xC0 field). Body and claim removed; needs a source shape
  that gives CD2's argument scheduling.

## src/AI/Mission/cCellStrongholdMission.cpp

- `cCellStrongholdMission::Update` (0x82475148): RuffKing's body (early return when complete, then a two-case switch)
  gives every instruction, but CD2 keeps m_fResetTimer and m_fCurrResetTime in f9/f10 across the call to
  RWS::Time::RetDeltaTimeSecs (0x827671D0): whole-program LTCG knows the callee leaves them alone; the single-file
  models reload them (30.6% plain and LTCG). Body removed; the declaration stays for TickUpdate. The mechanism is the
  callee's kill set (matching notes, "Registers that survive a call"): match 0x827671D0 out of line first.

## src/AI/Mission/cTacticalObjective.cpp

- cCellStrongholdMission's five thunks (0x82475600..0x82475620) lie in cTacticalObjective.cpp's split range.

## src/Anim/cAnimationProfile.cpp

- `cAnimationProfile::RetSpecificAnimationProfile` mutable overload (0x824E10D0): CD2 expands two profile checks before
  calling the const overload. Direct delegation, explicit const-parent fallback, inline and forceinline forms retain a
  shorter tail-branch sequence. Probe removed; the const recursive overload at 0x824E1090 is exact independently.
- Animation sequence-map construction (0x824E1288, cAnimationProfile.cpp): a natural out-of-line cMap constructor calls
  the SDK tree's _Init instead of expanding its 35 target instructions. Its body/claim were removed; the
  declaration-only wrapper preserves the independently exact specific-profile constructor and factory.

## src/Billboard/BillboardProfile.cpp

- `BillboardProfile` factory/destructor (0x829128E0/0x82912A10): three typed vectors, reserve(9) on the first two and
  XMemSet of the strength-level array give a plain-EXACT factory; LTCG gives 16/52 words. Destructor singleton clearing
  leaves four scheduled stores/moves different (35/39 words); probes removed.

## src/cCwTransCharacter.cpp

- `cCwTransCharacterPrototype::SetAnimationProfile` (0x82539950): reference source
  `RetAnimMgr()->RetrieveAnimProfile(name)` gives 5/19 words under the local LTCG model; CD2 omits the unused manager
  argument. The lookup itself (0x824E5510) is LTCG EXACT with its reference member signature. The caller probe was
  removed; it needs cross-file optimization evidence, not a static replacement signature.

## src/cExplosivesSkillProfile.cpp

- `cExplosivesSkillProfile::MakeNew` (0x827530D0): typed shared base/string/event layout gives 38/48 words with
  forced-inline construction; initializer-list versus body assignment is identical. CD2 stores the primary vptr through
  the base constructor's returned pointer before the secondary tables; the current compiler schedules that store through
  the saved object pointer. Ordinary inline leaves a constructor call. Probe removed. Cause: cNonGameBase's
  constructor 0x82653588 is a leaf that never writes r3 (matching notes, "Registers that survive a call"); it is
  matched since 2026-11-29, but the per-file LTCG model does not link it yet
  (tools/research/compiler_re/README.md, "The per-file model").

## src/cGodRaysControl.cpp

- `cGodRaysAddRaysShader` deleting wrapper (0x82796B18): singleton-clearing inline/forceinline destruction is not
  emitted without its constructor; an out-of-line destructor emits a separate derived cleanup call instead of CD2's
  direct base call (5/26 words). Destructor probe removed.

## src/cGrappler.cpp

- cGrappler.cpp's unoptimized code (StaticCreateClass 0x82631B40, 0x826320A8, the 80-byte initializer 0x82FD3740 and the
  later registrars): StaticCreateClass spills every temporary to the stack and 0x826320A8 stores its arguments to their
  home slots, so this code was not built with the game's `/Ox`. The factory, placement factory, class getter, name
  getter and descriptor-pointer initializer are EXACT with `/Ox /Ob1`. A/B: `/Od /Ob0` reproduces the four later
  inheritance/factory/spawning/atexit registrar sequences but breaks the optimized header initializers and prototype
  Init, so whole-file `/Od` is unsupported and no override was kept. The 80-byte initializer also needs its missing
  class and base declarations.
- `cGrappler::IsA` (0x82631A48): its body is byte-exact (100%, 23/23 in plain), but CD2 reads the shared, folded
  `Fun_Runtime::g_GlobalConstants` copy at 0x830ACBD8, which `config/splits.txt` does not list for src/cGrappler.cpp;
  `check` therefore reports WRONG DATA (and attributes the same problem to the header-constant initializers). Proposed
  maintainer-owned split line: `folded 0x830ACBD8   # IsA reads the shared header constant table`. With that entry the
  claim should be EXACT; the probe was removed so the file's 19 exact functions stay clean.

## src/CHARACTER/cCharacterControllerComplex.cpp

- `cCharacterControllerComplex::ZeroEffectsVelocity` (0x8255E598, slot 48): passes the shared zero object's address
  (0x8383A850) straight to the virtual setter at slot 64, whereas our OldVec3 conversion constructs a temporary.

## src/CHARACTER/cCharacterControllerSimple.cpp

- Simple/complex AddEffectsVelocity (0x825646B0/0x8255E538): vector addition and virtual setter dispatch agree, but CD2
  retains an aggregate-copy stage (two 64-bit loads/stores) after the SIMD temporary store. Direct __vaddfp conversion,
  a natural inline operator+, constructor body versus initializer list and value versus reference vector parameters all
  omit that stage (7/24 words in strict checks, 18 versus 24 instructions). The partial bodies and unused wrapper probes
  were removed. Do not manufacture a self-copy to fill the instruction gap; recover the original wrapper. Replacing the
  scalar-view union with a single __vector4 and using an implicit copy constructor also fails: by-value operator
  arguments introduce aggregate copies before the addition; reference arguments still omit CD2's result-copy stage.
  These storage/copy probes were removed.

## src/CHARACTER/cCharacterGlobalDlcProfile.cpp

- `cCharacterGlobalDlcProfile` factory/deleting wrapper (0x82552490/0x82552590): reference field block matches CD2's
  initialized offsets and size 0xA8. Literal defaults and a reference-named SetDefaults helper leave
  constant-hoisting/store-order differences (best 26/59 LTCG words); inline versus out-of-class forced-inline
  singleton-clearing destruction both give 17/26 words. Probes removed; typed layout retained.

## src/CHARACTER/cGameDamageProfile.cpp

- `cGameDamageProfile::HandleAttributes` (0x825560A0): four float cases and creation-packet test agree, but shared GUID
  registration passes handler/GUID/object instead of CD2's GUID/object-reference insertion at 0x82886380 followed by
  m_GUID assignment (112/130 words). Requested the shared inline operation from its header owner; probe removed.

## src/cHunterGathererGameModePrototype.cpp

- Aggregate getters 0x8287E280..0x8287E2A0 (cHunterGathererGameModePrototype.cpp): unidentified. Burn's
  Fun_Runtime::RGBA produces byte copies rather than CD2's word copy, so that return-type probe was removed.

## src/Damage/cDamageMorphManager.cpp

- cDamageMorphManager::CalcHitMaterial (0x825FC378): 78/80 words, plain and LTCG. RuffKing's loop (CanTakeMorphDamage,
  i.e. the parent's HasNGBFlags(1) on the byte at 0x79, expanded inline; best distance 10000.0f; each section's
  fDist = 100.0f; cMorphSection::IsValidHitLocation 0x825FC970 against the parent's RetTransform, slot 100; the
  closest section's component's collision model's MaterialData at +0xA0 copied out; a fully damaged section,
  m_nDamage >= 255, turns physics material 14 into 28 with audio material 0) reproduces everything but the loop head:
  CD2 loads m_pParent before the fDist store, ours stores first. Reading the parent into a local first, fDist outside
  the loop, a matrix local, nested ifs, other iterator spellings and `cd2.py search` all leave it at 78/80. Needs
  stand-ins for Damage::cComponent (m_pCollision at +4) and PHYSICS::cObjectModel (MaterialData at 0xA0; RuffKing
  Physics/collisiontypes.h). Keep it out of the file until exact: a defined but unmatched CalcHitMaterial stops the
  file from being cVehicle.cpp's LTCG dependency, which cVehicle's destructor (0x826CE0E8) needs.

## src/Equip/Gadget/cPulseRifle.cpp

- `cPulseRiflePrototype` constructor (0x8260FEA8): whole-profile memset followed by typed defaults and one shared
  double-tan result gives 12/63 LTCG words; pool/register scheduling remains different. Probe removed; the CD2-evidenced
  profile layout stays.
- `cPulseRiflePrototype::HandleAttributes` (0x8260FFA8): typed profile, double tan and half-angle conversion give
  321/323 LTCG words. The comparison uses plain switch offsets 0x8C..0xC8 even though the LTCG pool anchor shifts the
  table to 0x90..0xCC; the unchanged comparison API with those actual offsets gives 323/323. Official check remains
  nonexact, so the body and claim were removed pending a maintainer tooling fix.

## src/Equip/Weapon/cHarpoonBolt.cpp

- cHarpoonBolt::CheckForReplicationActivation (0x82628228): ownership flag, authority, processed-fixup flag and
  character/body IDs are recovered. Direct early returns, equivalent nested conditions and a result variable do not
  reproduce CD2's branch layout (22 versus 24 instructions for the direct form); search finds no improvement, so the
  body remains removed.

## src/Equip/Weapon/cWeapon.cpp

- `Equip::cWeapon::ProcessReloading` (0x8221BF38): the typed timer decrement and idle transition have the right
  structure, but CD2 keeps this in r3 across its delta-time call (0x827671D0), where the current plain/LTCG model uses
  r31 and restores r3: the callee's kill set (matching notes, "Registers that survive a call"). The callee is unmatched and therefore correctly remains opaque to LTCG; reconstruct and match it
  before retrying. Probe removed.
- `Equip::cWeapon` constructor (0x82609AA8): typed own fields and the shared Mtx default identity constructor give 20/63
  words in plain and LTCG. CD2 retains a matrix-address calculation, reverses the live zero/one constant registers, and
  schedules its timer literal later. Constructor probe removed; its placement factory and both destructor forms are
  EXACT independently.

## src/GangManager/cAgressiveResponseTurretVehicleSetup.cpp

- `cAgressiveResponseTurretVehicleSetup::HandleAttributes` (0x82672BB0): reference SDK APIs are
  RWSGUIDList::Num/GetGUID; registration inlines AddEntityToMap (0x82886228), calling GUID-map Insert (0x82886380)
  before copying m_GUID. The reference map is
  cHashTable<RWSGUID,void*,10,21000,CRWGUIDHashFunctor,std::equal_to<RWSGUID>>; CD2 global 0x8392FAB0 uses the matching
  pool/list/count/mask offsets 0/0xCD160/0xD2160/0xD2164. Recover the canonical container/member implementation for
  local LTCG argument elision rather than inventing a static adapter. No handler body was added.

## src/GangManager/cFactionConfigData.cpp

- cFactionInfo::IsA (0x82676298, in cFactionConfigData.cpp's range): reads the cFactionInfo descriptor (ID 1038, size
  0x220) that cFactionInfo's constructor 0x826766E0 installs at +0x14, as RetClass 0x82676288 does; it is not
  cFactionConfigData's. The misattributed entry and source were removed.

## src/GangManager/cGangManager.cpp

- `cGangInfo` constructor (0x826779A8): named reference fields and four population-block memsets give 63/65 words in
  plain and LTCG; only the saved-this move shifts one instruction early. Scalar initializer-list/body forms, the
  reference-named ClearPopData helper, data-block alignment and standard search do not change it. Constructor probe
  removed; its descriptor factory and RetClass getter are promoted independently. The deleting wrapper is EXACT with an
  inline empty destructor, but is not emitted without the constructor.

## src/ORB/cSkillPickupProfile.cpp

- `ORB::cSkillPickupProfile` constructor (0x82756D70) and deleting wrapper (0x82756E88): checked full field
  layout/default constants; initializer-list versus body assignments and Vec3::Set leave LTCG pool/register differences.
  Inline singleton-clearing destruction reaches 17/26 words in both modes; forceinline does not change it, while an
  out-of-line body adds an absent call. Probes removed.

## src/PHYSICS/cBody.cpp

- `cBody::GetLocalAABB` (0x82683EE8): direct component construction gives 25/26 instructions with different load/store
  order and folded prototype offsets. A reference-named Vec3TohkVector4 helper using mutable SIMD components emits a
  different sequence. Both probes removed; recover the original reference-taking conversion before retrying.

## src/PHYSICS/cWaterProfile.cpp

- `cWaterProfile` factory and attribute handler (0x82697560/0x82697740): construction sets the shared max height to
  50.0f and the ground level to `CONST_FLOAT_0`. An inline constructor stays out of line; `__forceinline` expands the
  right body but adds five instructions keeping `this` across the external `cNonGameBase` constructor, where CD2 uses
  r3: the leaf 0x82653588's kill set, not a return value (matching notes, "Registers that survive a call"). That
  constructor is matched (2026-11-29); a retry also needs the per-file LTCG model to link cNonGameBase.cpp
  (tools/research/compiler_re/README.md, "The per-file model"). Typed 0x2C
  water settings and case order 0..4,6..8,5,9,10 give 216/219 plain handler words; LTCG hoists its shared float pool
  into an extra saved register, and the expanded cWave::Setup reads another object's g_GlobalConstants. Probes removed;
  the inline empty destructor and design-build override keep the existing IsA's virtual ABI (23/23 words in both modes).

## src/PHYSICS/cWaterZone.cpp

- Water-zone deleting wrapper (0x827082A0): out-of-line destruction adds an absent derived cleanup call; forceinline
  destruction is not emitted without a visible constructor. Probes removed.

## src/PLAYER/cPlayer.cpp

- A helper at 0x8271F698 (tier 2, 136 bytes; the symbol name is ours) steps a float time 0..300 by 5 and calls
  0x82390BF0 with the time normalised by 1/300 and a mode word taken from 0x83800AD0. That pointer is RuffKing's
  `RPG::cRPGGlobals`: the same global's +0x158 float and +0x15C byte pair are read by 0x8223F520, matching RuffKing's
  layout exactly, and the indexed entry at +0xDC is `m_nTargetingPointAtTime[nMode + 2]`. 0x82390BF0 takes the value
  in f1 and the mode in r4 (r3 is unused). A do-while with the literal constants (0, 300, 5 and 0.0033333334f) gives
  32/34 LTCG words (44.1% plain): CD2 emits the 300 and 5 constant loads before the 1/300 load, while our build emits
  the 1/300 load first; that two-word load-order difference was not reproduced by for/while/do-while forms, named
  locals or `1.0f / 300.0f`. Probe and the temporary cRPGGlobals declaration were removed.
- cPlayer::IsPlayingAMiniGame (0x82724928): the local-player test, `RetGameModeManager()->RetCurrentGameModeSession()`
  and the session's start-method test reproduce the 84-byte body except for the last comparison's register: CD2 has
  `li r3,1; cmpwi; beq; li r3,0`, while an `&&` chain puts the result in r11 and adds `li r11,1/0; clrlwi r3,r11,24`
  (85.5%, plain and LTCG). An early-return form, a nested `if` with a final `return false`, a bool local and an inline
  `IsMiniGame()` accessor each gave a different shape (22-72%); `search` found no improvement. Probe removed. The
  session's start method is at +0x254 (RuffKing's `m_eSessionStartMethod`); `RetCurrentGameModeSession` is 0x822CA300
  and the manager pointer 0x83801614.

## src/Prop/Constrained/cSpinningProp.cpp

- `cSpinningProp::Term` (0x8273EE70): inline reconstructed `cStateMachine::GoTo_State(0)` plus `cPivotBasedProp::Term()`
  gives 22/22 words in plain and LTCG, but exposing that helper body changes existing folded `GoToSpinningFreeState` and
  `GoToSpinningClockWiseState` from 17/17 to 2/17 LTCG words; probe removed, helper visibility remains unresolved.
- `cSpinningPropPrototype::HandleAttributes` (0x8273F628): typed attribute loop and runtime `Pi2 =
  g_GlobalConstants.CONST_FLOAT_PI * 2` give 72/72 code words in plain and LTCG, but both builds leave `Pi2` zero while
  CD2 initializes it to 2*pi. Literal 2*pi hoists into f31 and changes the body. Data checks correctly reject the
  runtime-initializer probe; removed, unpromoted.
- Shared prop-state BeginState (0x8273F8D8): SetMotion(eMT_DYNAMIC), followed by a typed owner conversion and
  physical-state flag test, gives all 33 instructions but branches for the second base conversion where CD2 masks it.
  Probe removed. 2026-11-29: the test is RuffKing's cNonGameBase::IsInPhysicalState (bit 0 of +0x79, `NGB_PHYSICAL`),
  then virtual slot 3 (EnterPhysicalState). `static_cast<cSpinningProp *>(pSM)->IsInPhysicalState()` with an inline
  accessor still branches (78.8%): the masked select needs the cast computed inside an inlined body (matching notes,
  "A null-checked cast selected branch-free"). Open first: whose function this is. Nine state tables hold it, one
  installed from the order-list region (0x8220B240), and RuffKing defines cPivotBasedProp::STATE_Base::BeginState
  out of line, so it may be STATE_Base's inherited BeginState rather than eight folded overrides.

## src/Prop/cProp.cpp

- Shared registry lookup (0x82730510): a foreign body, not cProp's. It takes an object id (`cmpwi r3,-1`), reads the
  table pointer at the shared registry global 0x83801580+0x10, calls the hash lookup 0x82821108(table, id) and returns
  its result (or 0). Its five callers are all other classes; it is an out-of-line copy of an inline registry helper that
  the linker placed in cProp.obj because cProp's object first referenced it. Matching it needs the registry type in a
  header (R2 forbids an `extern` global in the .cpp); not attempted.

- "SetVelocity" (0x82730590): this is not a hand-written wrapper but a compiler-generated vcall thunk for
  `&cProp::vf316` (slot 316, RuffKing's ForceSetVelocity): `lwz r12,0(r3); lwz r11,0x4F0(r12); mtctr r11; bctr`,
  byte-identical to the known vcall thunks at 0x8273FA08/0x8273FA40. Its registrar 0x827294A8 stores a member-pointer
  pair (thunk, 0) and the string "SetVelocity". A plain `SetVelocity(OldVec3){ vf316(v); }` compiles the same four
  operations with r11/r10 instead of r12/r11 (95%). Matching it requires implementing the registrar and taking the
  virtual's address, so it is left open.

- `cProp::UnAttachEffects` (0x8272C5A0): scans six typed 0x70-byte effect records at +0xB00. A short-circuit loop emits
  16 instructions against CD2's 22; a stored boolean with a separate find/release phase gives 9.1% plain, 0/22 LTCG
  words. Defining the scan also changes both water callbacks under local LTCG, even with `noinline`. All scan probes and
  that attribute were removed; the typed records remain.
- `tAttachedEffect::Release` (0x8272C5F8): natural StopEmitters/SetAsOrphan/Release, pointer clear, then handle
  OnReleased is 53/53 LTCG words. The body is retained in the source; `check --ltcg` reports EXACT (plain 100% too)
  and `check` reports no relocation problems. It still needs its manifest entry.
- `tAttachedVFXPoint::CalcRandRespawnTime` (0x8272C6E0) and `CalcRandLifetime` (0x8272C818): the reference body mirrors
  `cAmbientVFXSpawner::CalcRandRespawnTime`: a function-local `cRandGen` (guard + atexit reproduced), the prototype's
  `m_AttachedVFXData[m_nIndex]` `m_bRandSpawn` gate, `FRand(min,max)`, then
  `RWS::Time::RetGameTime() - (unsigned int)(f * -1000.0f)`. Both reach 74/77 words under `--ltcg`; the only three
  differing words are the two float loads (`0.000030518509f`, `-1000.0f`). CD2 takes them from the program-wide pool
  at 0x820F8C80+0x84/+0x3D4, while the per-file LTCG model puts them in this object's own .rdata at +0x24/+0x28: the
  same per-file pool limit as `cVirtualCamera`'s direction helper. Source is left in the file because
  `OnReleased` calls `CalcRandRespawnTime`; neither is claimed exact.
- `cProp::vf129` (0x8272C2F8, RuffKing's AllowDeath): `bool` in r3, body tests
  `cPropDamageManager::m_pProp->RetPropPrototype()->m_bCanBreakApart`, then `!m_FragmentManager.m_bHasBrokenApart`
  and `m_FragmentManager.m_nNumComponents != 0`, then `|| m_pExplosive != 0`. The damage-manager owner +0x19C is read
  first (`[this+0xA1C]`), then `this+0x880` is kept in a register for the two fragment-manager bytes (+0x19A/+0x198).
  Best shape so far 77.5% (29 CD2 / 23 ours): the source compiles the third `&&` operand and the combined result with
  extra `li 1/li 0` bool materialisation that our expression folds away, and our fragment accesses stay `0xA18(r3)`.
  Overriding the base slot needs `cGameBase::vf129` (and cPlayer's copy) to return bool; all probes were reverted.
  2026-12-04.
- A predicate at 0x8272BF48 (descriptive name ours): `m_pExplosive && (m_pExplosive->m_bLive &&
  m_pExplosive->m_pAttachObject)` with the reference `cExplosive` fields (+0xE7 live, +0xAC attach payload) reproduces
  every instruction except CD2's final redundant normalisation (`clrlwi r11,r11,24; cmplwi; li 1; bne; li 0`) of the
  inner `&&` result (13/21 words). `a && b && c`, right-nested parentheses and a materialised bool all fold that test
  away; the `cExplosive` fields and probe were removed.
- `GetLocalAABB(Fun_Runtime::tAABB&)`/`GetWorldAABB(Fun_Runtime::tAABB&)` (0x8272CCD8/0x8272D218): the virtual
  forward to hkAabb slot 174/175 plus the six xyz stores is right (15.8%), but CD2 initialises the local hkAabb with
  eight scalar `stfs` of the 0x4F800000 uninitialised word, while the shared hkVector4 default constructor emits
  lvx128/stvx128. Parameter/name changes and probes were reverted.
- `tAttachedVFXPoint::CalcRandRespawnTime` (0x8272C6E0): 91.4% plain (46/77 words) and 74/77 words under `--ltcg`.
  Reproduced: the per-function `static Fun_Runtime::cRandGen rand;` guard (CD2 0x83A36414/0x83A3641C, `atexit`
  0x83041428), `Rand()`'s inline LCG, the `m_pProp->m_pPrototype` load at +0x44 then `tAttachedVFXData[m_nIndex]`
  at +0x2A0+0x60*i (`m_bRandSpawn` +0x57, min/max +0x40/+0x44), the `1/32767` scale, and
  `RWS::Time::RetGameTime() - (unsigned int)(fOffset * -1000.0f)` stored at +0x18. CD2's `lbz g_bUseStoredTime`
  (0x83800FB9) is hoisted to 0x780 during the LCG; ours schedules it near the branch, worth the last three LTCG
  words. One-expression `rand.FRand(...)` loads min/max before the LCG (67.3%); computing the offset into a local
  before `RetGameTime()` moves the `fmuls`/`fctidz` ahead of the call (80.8%). Splitting `(float)rand.Rand()` from
  the range product is the shape that reaches 91.4%. Source and claim removed.
- `tAttachedVFXPoint::CalcRandLifetime` (0x8272C818): the same body and result as CalcRandRespawnTime (91.4% plain,
  74/77 LTCG words), with the second per-function `cRandGen` (CD2 0x83A36408/0x83A36410, `atexit` 0x83041430),
  min/max at +0x48/+0x4C, and the result stored at +0x14. Blocked by the same `g_bUseStoredTime` scheduling.
  Source and claim removed.
- `cProp::vf326` (0x8272B0D0, 90.5% plain): the five-light `SetMode(0)` loop and the two-light group loop both
  reproduce. The group member is `Activity::cGlobalLightPropSpawnPoint *m_pAttachedLightGroup` at +0xAE4, whose
  `m_pGlobalLight[2]` sits at +0x70 (RuffKing/Burn agree; CD2 cSpawnPoint is 0x70). CD2 materialises the group null
  test as a byte (`subic r10,r11,1; subfe r10,r10,r11; clrlwi r9,r10,24`) where ours folds it to `cmplwi r11,0`; a bool
  local, an `unsigned char` local, `!= 0`, and bool/uchar accessors all folded to `cmplwi`. Body, the typed
  field/layout and the include were reverted.
- `cProp::SetMotion` (0x8272AFE0) is plain EXACT (100%) with the CD2 0x83099268 `tPropMotionDesc` table and
  `hkEntity::activate`, but adding it broke the already-matched `Breakoff` under LTCG (29/29 -> 10/29) because the
  single-file model then inlines/specialises it into Breakoff (whose only modelled argument is eMT_DYNAMIC); the
  runtime caller `cExplosiveBarrel::EnterPhysicalState` (0x8272A128) is still open. Source and header additions were
  reverted.
- Identity of the four unnamed `Prop::cProp` bodies (IDA cross-references, 2026-12-07):
  `0x8272AC60` is `cProp::ResetHavokPhysics` (reference virtual, RuffKing `vtable_offset 1144`): it reads
  `Ret_pRB()->m_motion->getType()` and compares `MOTION_KEYFRAMED` (6), copies
  `hkRigidMotion::m_motionState.m_transform` into a local 0x40-byte matrix (its four rows first carry the
  `0x4F800000` pattern), calls `DeleteHavokPhysics` then `CreateHavokPhysics`, then `setMotionType(6, 1, 0)` and
  `setTransform(&local)`; the other arm only calls Delete/Create. Its slot 321 is declared `void vf321()` in the
  shared cProp header, so only the body is missing. `0x8272C490` is `cProp::SpawnH2HVFX` (called from
  `cMissionCriticalProp::TickUpdate` 0x822C336C): exits when `m_H2HVFXHandle.m_pAttachedEffect` is set, validates
  `m_H2HPointFrame` against `cLODClump`'s node array (`g_nGameIndex` 0x83800D28), builds an identity
  `tAttachedEffectParams` (base 0x50: Mtx at +0, frame +0x40, priority +0x48, turn-off +0x4C, attach type 2,
  cullable +0x54) and calls `AttachVFX` (0x822C33E8, order-list copy) with the prototype's effect ID at +0x360.
  `0x8272C058` is `cProp::InitAttachedLights` (cProp slot 14's else arm, 0x8272C268): a five-entry loop over the
  prototype's light-id words (16-bit, compared against 0xFFFF, 12 bytes apart, ending before offset 60) that finds
  `_PROPLIGHT_%d` frames, looks each light up in `VFX::g_GlobalLightPool` and stores it into `m_apAttachedLights`,
  calling `cGlobalLight::SetMode(..., 1)`. `0x82729B58` takes `(object id, unsigned char, unsigned char)` and looks the
  object up in the shared registries (0x83801580+0x10, else 0x83800950+0xF21C when the third argument is set),
  then calls virtual slots 309/305 of the found object; it is a shared helper the linker placed here, not a cProp
  method (its only caller is 0x8281BCE0). None of the four was attempted in this pass.
- `0x8272D2C0` (2 callers: cProp's vf158 and vf340) tests the non-game base word at +0x3C against 0 and 3; in
  that arm it materialises `(*(this+0x79) & 2)`, maps the byte at +0x2F4 (in-water) to a 1/6 index, and calls
  0x8263F918 with `m_pExplosive`, `this`, slots 162/165's results and the caller's argument; the other arm clears
  `m_pExplosive+0xE7`. Plain helper, name still unknown.


## src/RPG/cPvPSkillset.cpp

- cPvPSkillsetProfile::MakeNew (0x82763828): Burn's rank pointer at +0x18 and six skill pointers at +0x1C establish the
  0x34-byte layout. An inline constructor with the singleton assignment and XMemSet has the correct operations but
  differs in base-clear/vtable scheduling (29/37 words in both modes); initializer-list versus body initialization,
  defining the reference-named singleton in this object, and bounded source search did not improve it. The partial
  factory body was removed.

## src/Sim/cTimeOfDay.cpp

- cTODNotification constructor (0x82773E90): typed fields and event ID, the counter incremented separately and
  days-passed assigned in the body give 19/28 words in plain and LTCG; days-passed in the member list gives 17/28, a
  counter postincrement in the initializer 2/28. Early this/vptr scheduling differs; search finds no improvement, and
  removing the registered-class base changes no code. Table slot 2 is script metadata (0x82773B18), not a virtual
  destructor (the header is corrected). Probes removed.

## src/Vehicle/Agency/cAgencyTank.cpp

- `cAgencyTank` constructor (0x826FCD08): cAgencyCar call, vptrs, out-of-line cFixedVehicleTurret constructor and
  `m_bMarkerAdded = false` give every instruction, but CD2 hoists the cPositionalProxy (+0x420) table store to fifth
  place where ours keeps it ninth (54.9%; initializer-list and body forms identical, search finds nothing). Its deleting
  destructor (0x826FCDD8) and IsA thunk (0x82700760) are EXACT once the constructor emits the table; probe removed.

## src/Vehicle/cCar.cpp

- `cCar::LeavePhysicalState` (0x826B7538, slot 27, a tail call to cVehicle's): declared inline in cCar.h; it is only
  emitted where cCar's vtable is, which nothing in cCar.cpp does yet ("missing").

## src/Vehicle/cLandVehicle.cpp

- cLandVehicle's RemoveVehicleLights (0x826C2288) and CanActivateVehicleLights (0x826C2A90) inline functions CD2 also
  keeps out of line (cVehicle::RemoveVehicleLight with the light manager's TermOccludedLight losing its `this`;
  cVehicle::RetDriver 0x823CC0E8): cross-module LTCG inlining the single-file models cannot reproduce.
- `cLandVehicle::RetSteeringMaxAngle` (0x826C4900): the typed steering query and CONST_FLOAT_1 fallback are byte-exact,
  but the function reaches a different g_GlobalConstants copy from RetEngineDamage and IsA in the same source file.
  Probe removed pending recovery of the original constant ownership.

## src/Vehicle/cVehicle.cpp

- Shared carrier-event deleting destructor (0x826CC7C0): an inline empty `cVehiclePickedUpEvent` destructor is not
  emitted; an out-of-line empty destructor gives 5/36 words in both builds. Both probes were removed.
- `cVehicle::HandleTryToCloseAlterantiveDoorPermissionQuery` (0x826DEA30, slot 424): RuffKing's body (RetSwapSeat,
  inline RetVehicleSeat, seat RetStatus == eVSS_Unoccupied, CanSeatDoorBeClosed, IsUpRight) gives every instruction, but
  CD2 keeps the swap seat in r4 across the call to the leaf cVehicleSeat::RetStatus (0x826DFBE8): whole-program LTCG
  knows the callee leaves r4 alone; plain and LTCG models keep it in a saved register (30.6%). Removed. The mechanism is
  the callee's kill set (matching notes, "Registers that survive a call"): RetStatus must be an out-of-line (not class-body) function, matched first.
- `cVehicle::RetSwapSeat` (0x826D6F48): two inlined `RetVehicleSeat` expansions and the seat side at +0x10 (RuffKing's
  `m_nSeatSide`, one word after its offset because CD2 has an extra word before m_pOccupant) reproduce 27/31 words. CD2
  computes `&m_VehicleSeats` (this+0x1180) once and reads `last_` through it, then folds the array's +0x10 into the
  subtraction; the models load `last_` through the 0x1180 displacement first and materialize the address afterwards
  (plain and LTCG, 87.1%). Rewriting the inline with `begin()`/`end()` locals gives 0x1190 and 64.2%, so the header is
  restored. The enum and field remain in cVehicleSeat.h as the layout evidence; claim removed.
- `cVehicle::UpdateVFXDamage` (0x826D16C8, slot 362): the body is byte-exact (health fraction from `RetHealthFraction`,
  then the four `{threshold, effect id}` entries at 0x8377AC80 and SpawnEngineVFX), but the inlined RetHealthFraction
  reads CD2's LTCG constant copy at 0x830B81D8 while the same file's RetTheoreticalMaxMPH and static initializers read
  0x83200B6C; verify_src rejects one g_GlobalConstants name resolving to two addresses (0x830B81D8 is not in
  LTCG_SHARED_COPIES). The probe and the table declaration were removed.

## src/VEHICLE_CONTROL/cHelicopterController.cpp

- Helicopter-controller file deleting wrapper (0x82783448): the former cHelicopterControllerPrototype claim was
  incorrect. Its table is 0x8214C264, while the prototype constructor installs 0x8214C1A8 with deleting wrapper
  0x82684630. The actual destructor 0x82783498 unregisters events and destroys state through +0x37C; ownership remains
  open.

## src/VEHICLE_CONTROL/cSplineController.cpp

- `std::vector<float, cAllocator<float> >::resize` (0x8277F5B8, cSplineController.cpp): one-argument SDK instantiation
  retains a 12-byte forwarder to the two-argument form (152 bytes); CD2 instead has a 160-byte zero-default expansion.
  Public float copy/copy_backward/fill_n helpers match independently; resize probe removed pending the original inlining
  context.

## src/VFX/cDeityRay.cpp

- Shader deleting destructors (representative 0x82791E38): an out-of-line singleton-clearing destructor gives 19.2%; an
  inline destructor is not emitted without a construction/vtable use. Do not add an artificial use to emit it. Shader
  constructors also encode an object-derived integer ID; recovering that interface is separate work under R4. Destructor
  probe reverted; the 38 callback/getter pairs are promoted independently.

## src/VFX/cProjectedDecal.cpp

- cProjectedDecal::HandleEvents (0x827A7458): `if (message.Id == RWS::iMsgRunningPostTick) Update(
  RWS::Time::RetDeltaTimeSecs());` reproduces the compare (via `RWS::iMsgRunningPostTick`, the global at 0x83A05C5C)
  and both calls, and is 79.7% objdiff (CD2's 15 instructions against 18). CD2 keeps `this` (the +0x18 CEventHandler
  subobject) in r3 across the call to RWS::Time::RetDeltaTimeSecs (0x827671D0) and adjusts it with `subi r3,r3,0x18`
  after the call; our build cannot see that callee's body, so it spills `this` to r31 (`std r31/mr r31,r3/ld r31`).
  `--ltcg` still leaves 16.7%. Ruled out: local copies of the pointer and computing the adjustment before the call.
- Decal-index reserve (0x827A9730, descriptive name; no game symbol): the body is `std::vector<unsigned int,
  Fun_Runtime::cAllocator<unsigned int> >::reserve` expanded on the file-static table at 0x838F63F0 (max-size check
  0x3FFFFFFF, allocate 0x828DBFC0, copy loop, XDestroyHeapBlock 0x8264DCF8). Writing
  `void ReserveDecalIndexBuffer(unsigned int n) { s_DecalIndexBuffer.reserve(n); }` compiles to an out-of-line call to
  the reserve instantiation (4 instructions, ~7%); /Ob1 declines to inline the template body here. An explicit
  instantiation or a constructor form does not change that, and an explicit `template ... ::reserve` body would take
  `this` in r3 instead of the static table CD2 uses. Probe removed; the table and its users (0x827A9518/0x827A9620)
  need a source shape that makes the compiler inline reserve.

## src/VFX/cGlobalLightManager.cpp

- cGlobalLightManager::RemoveOccludedLight (0x827FC3B0): the pointer-vector search, inline erase, occlusion-record clear
  and lock/unlock reproduce CD2's instructions (82.6% objdiff, 61 of 61 instructions), but CD2 keeps the constant 0 and
  the true result in two extra saved registers (`li r27,0; mr r3,r27` before the loop, `li r31,1; mr r3,r31` after
  Leave), giving `__savegprlr_26` and a 0x90 frame against our 0x80/`__savegprlr_27`. A result local, `while`/`for`
  shapes and reading the occlusion index before/after the erase were tried; search only traded word matches (34.4%)
  for the wrong load order. Probe removed; AddOccludedLight (0x827FC2F0) is exact with the shared fields.
- cGlobalLight::Init (0x827FC5C0, CD2 returns bool): builds the afterlight through the free InitAfterLight then appends
  the light to `m_vLights`. 59.9% objdiff: identical instructions, but the compiler tests `m_pAfterLightBase` before
  computing the `m_vLightData` index/begin, where CD2 hoists both above the branch. Probes removed.
- cGlobalLight::SetType (0x827FB6B0): 67.2% with the afterlight-pointer local; CD2 schedules the `m_vLightData` base
  and index loads before the second null test, our build keeps them inside the branch. Probes removed.
- cGlobalLightManager::ReturnLight (0x827FC500): source left in the file (WIP): 99.4% (47/47 instructions); only the
  index/pool-base/zero registers differ (CD2 r10/r6/r5, ours r6/r5/r4). A named `pData` local, explicit reloads and
  `search` change nothing; it is a register-allocation tie.
- cGlobalLightManager::RemoveAllLights (0x827FC730): source left in the file (WIP): 98.7% (71/71 instructions). The two
  `clear()` bodies are `erase(begin(), end())` (added as an inline range-erase to `cVectorip<T*,N>`). Only `this` vs
  `&m_vLights` is swapped (CD2 r29/r30, ours r30/r29): naming either a reference or a pointer alias flips `this` to r29
  but then bases `begin()` on the alias (84.5%) instead of r3+0xB0, and `for`/`while`/`do-while` all keep the swap.
- cGlobalLight::SetColour (0x827FB730) is EXACT in the plain build (212 bytes) but not under `--ltcg` (22/53 words).

## src/VFX/cLinkedVFXSpawner.cpp

- cLinkedVFXSpawner::ForceStop (0x827FAC48): typed in-play flag, manager unregister and virtual ReleaseVFX call give
  22/24 words in both modes; the this move and virtual-function load swap order. Bounded search did not improve it; the
  partial body was removed.

## src/VFX/cPlaceableLight.cpp

- cPlaceableLight::MakeNew (0x82801E18): needs the base constructor's returned r3 (as the surface-profile factories);
  probe removed. That is the kill set of its base constructor 0x823D1F80 (matching notes, "Registers that survive a call").

## src/WorldManager/cStaticEnvironment.cpp

- `cStaticEnvironment::SetInstancePriority` (0x828094D8): a direct `old >= new ? old : new` maximum gives 15
  instructions against CD2's 30; CD2 instead subtracts, compares with zero, indexes a boolean-to-float table and uses
  `fsel`. The probe was removed.

## src/ZoneManager/cAmbienceZone.cpp

- `cAmbienceZone::OnPlayerEnter/OnPlayerLeave` (0x8280FB78/0x8280FC20): Burn's `Audio::ScopedProfile` (GameAudioUtil.h,
  counter 0x838015E0) brackets the game object's static PostEnterEvent/PostExitEvent (0x82838718/0x828389E8) after the
  arguments are evaluated. CD2 stores the decremented counter after the following `m_bPreviously*` byte store, which
  only a whole-program view of the never-address-taken counter allows; plain and LTCG models keep the store first (39/41
  words). Probes and headers removed.

## src/ZoneManager/cPlayerTriggerZone.cpp

- `cPlayerTriggerBase` constructor (0x8280DB80): reference box/vector layout and `reserve(1)` reproduce the stores and
  call, but inline box scale-from-ZeroVec plus shared Mtx initialization gives only 7/79 LTCG words (77 versus 79 plain
  instructions); GUID-store scheduling and box/matrix address calculations still differ. Constructor probe removed.

## src/Prop/cVehicleDamageProp.cpp

- `cVehicleDamageProp::Slot14` (0x82732028): the target forwards the member at 0xE40 to `cProp::Slot14`, but the shared
  cProp header declares Slot14 without a parameter; the attempt was removed and the address left open until that base
  slot is modelled.
- `cVehicleDamageProp::Init(GOM::cSpawner const *)` (0x827320B8): it stores through a typed member at
  `GameRenderer::cLODClump` +0x10, which is unmodelled; the attempt was removed and the address left open.

## src/AI/cAiTargetInfo.cpp

- `0x8244D910`, `0x8244D960`, `0x8244D990` (80/48/16 bytes, tier 1): methods of the script enum-registration objects
  installed by the initializers at 0x82F820D8 and 0x82F82120 (enum objects 0x8381B240/0x8381B244, tables
  0x82000B28/0x8210173C). Their vtables 0x82006C58, 0x821016B0 and 0x82101CD8 are shared by many registration objects
  and none of those classes has a modelled base yet, so the mangled names cannot be established. `0x8244D990` is
  `lis r11, lbl_830B6C40@ha; addi r10, r11, lbl_830B6C40@l; lfs f1, 0x10(r10); blr` - it returns the float at +0x10 of
  the object at 0x830B6C40, i.e. CONST_FLOAT_0 of a `tGlobalConstants` copy outside the current constant-pool model
  (see the RegisterValues entry under the AI script registrations). No attempt was written; the addresses stay open
  until the registration classes are modelled.

## src/GameManagement/cTrainingModePrototype.cpp

- `0x828583F0` (8 bytes, tier 1): `stw r4, 0x28(r3); blr` - vtable slot 54 of tables 0x82007DA0/0x8215CE18/0x8215EB18
  stores its argument at 0x28. That word sits inside cGMMResource::m_sResourceName (0x20, a 0x1C-byte
  std::basic_string<wchar_t> with the _Bx union at 0x24): 0x28 is the union buffer, not a plain field. No C++ spelling
  reproduces it with the modeled layout; the real field (or the cString internals) must be recovered first. No attempt
  was written, so nothing to remove.

## Outside the scaffolded files

- Patrol-event factories (`cFreakExplodeEvent`, `cFreakSniperEvent`, `cReaperJumpEvent`, `cReaperPropAttackEvent`):
  corrected shared RWS bases and the 0x90-byte layout; still 5 extra instructions because CD2 uses the return of
  cBasePatrolRouteEvent's constructor directly, while the standard build retains this in r31. The base constructor at
  0x824BFA80 is not in a scaffolded split, so it cannot be promoted as a matched LTCG dependency. The mechanism is that
  constructor's kill set, not its return value (matching notes, "Registers that survive a call").
- `cGameBase::RetClass` (0x824CDC40) and `cScriptHost::RetClass` (0x823E5800): byte-exact probes, but they lie outside
  both the order-list region and their classes' cold ranges; excluded until the source ownership of these surviving
  COMDAT copies is established. Do not disguise cold code as a hot split entry.
- `cLoadStream::Read` (0x82767390): the typed reader with separate chunk/buffer checks gives 39/39 words in plain and
  LTCG, but adding it as a matched dependency changes `cVOAZone::Load` from 32/32 to 2/32 LTCG words; `noinline` on Read
  does not restore the caller. Probe and reader claim removed; the whole-program caller context remains unresolved.

## src/Cam/Camera_Manager/cCameraManager.cpp

- cCameraManager::ActivateLocalPlayerCamera (0x8252C6D0, descriptive name ours): both list walks, the per-camera
  state clear with SetDebugVolume(false), the local-player match on 0x350/0x370 and the final state 3, SetDebugVolume(true)
  and store to the manager's +0x90 all reproduce (46.9%). Diff is block placement only: CD2 puts the found-camera
  assignment (`mr r31,r10`) after the tail `b __restgprlr_29` and branches back to the common 0x8252C76C code; ours keeps
  it inline before the not-found `mr r31,r29`. for/while/continue and early-guard forms all give the same layout. Probe
  removed; the +0x90 current-camera field remains declared with its CD2_OFFSET.
- cCameraManager script method "IsInGodMode" (0x8252C048): it is registered on cCharacterInterface, reads the safe
  pointer at +0x88 and, when null, loads `MEMORY[0x2815]` (the cCharacter flags byte) with r0 as base and no relocation.
  The byte cannot be written as a named global without inventing an address, so the function was left open.

## src/ExplosionManager/cExplosionManager.cpp

- cExplosionManager::GetExplosive (0x8263F3E0): the pool's capacity/used/get-index/available fields (+4/+8/+0xC/+0x14),
  the slot clear, index advance/wrap and count are reproduced by an inline `GetOne`, and the make-new call at 0x823B86E0
  plus cPointerList::push_back at 0x827FAF00 agree (97.1% objdiff). One instruction remains: CD2 copies the constructor's
  r3 result to r11 (`mr r11,r3`) before the count update, because its outer result variable is r11, while ours coalesces
  it with the constructor result in r3. `if/else`, ternary, `p ? new(p) : 0`, explicit zero initialisation and three
  outer store/condition forms all keep the same one-instruction difference. Probe and cExplosivePool field model removed;
  the pool stays an opaque stand-in.

## src/cVirtualCamera.cpp

- `CalcCameraPoint` (0x8252CDE0): `out = Pos + Right * m_f874 + Up * m_f878` reproduces the vector
  multiply-adds, but CD2 also copies the two matrix rows into one reused stack slot with `ld`/`std` pairs
  before `lvx` (16 of 37 instructions). Typed `OldVec3` locals or by-value parameters copy as four
  `lwz`/`stw`, and loading the rows directly with `__lvx` omits the copies; no source shape reproduced the
  8-byte-wide row copies, so the probe was removed. The fields it reads at 0x874/0x878 stay declared.
- `cVirtualCamera` fly-camera toggle `ToggleFlyCameraMode` (0x82534458): the list walk over
  `manager->RetCameras()`, the 0x370 target test through `RetTargetPlayer()` (CD2's `cmpwi`), `m_byte124 = 0`,
  the 0x82388AC0 / 0x8252C6D0 reset calls, `SetCameraFromMatrix(fly, &active->m_Transform, false)`,
  `ApplyCameraMode`, and both 0x83800A7E stores now reproduce 89.3% (only registers and the return-constant
  placement differ). The first difference is unreachable in a plain compile: CD2 keeps the manager in r7 across
  `Ret1stPlayerCamera` because its whole-program LTCG knows that callee never writes r7, while a per-file build
  must use a nonvolatile register (r31). CD2 also materializes `li r3,1`/`li r3,0` once and reuses it for the
  flag store, where this compiler stores through r10 and rematerializes the return constant in the epilogue
  (`return true/false`, an `enabled` local, and `return g_bFlyCameraActive` all give the same rematerialization).
  Probe removed; the declaration stays for 0x82534400, which calls it.
- `ProjectPoint` (0x82537360, descriptive name): the matrix transform (rows at 0x280) matches with
  `__vmaddfp`/`__vspltw` on a `Mtx` at 0x280 and the 1280.0/720.0 screen projection matches, but the point
  copy does not: CD2 copies 16 bytes to the stack, then reloads x/y/z from that copy and re-stores them while
  setting w = 1.0 (8 instructions), where our `Vec3` copy constructor reads x/y/z from the source argument.
  `Vec3 p(point); p.w = 1.0f` reached only 22.4%; `p = point` was worse, and no copy shape reproduced the
  reload. The probe and the 0x280 `Mtx` declaration were removed.
- `cVirtualCamera` script-type method registration `RegisterMethods` (0x8252CF20, the
  `cScriptTypeRegistrar<cVirtualCamera>` specialization): inlining `CreateScriptMethod` reproduces 94.1% (35/35
  instructions). The only difference is stack layout: the 8-byte member-function-pointer temporary is placed at
  0x58 (frame 0x80) where CD2 reuses 0x50 (frame 0x70); the resulting object-pointer store is then scheduled after
  the constructor stores instead of before. The zero-argument placeholder cannot reproduce the table datum either:
  the registered method is `WarpToLookAt` (0x82533738), which takes two by-value vectors, and the descriptor's
  invoke slot 0x82537A68 is its matching Lua wrapper, neither of which is written yet. Source probe removed.
- Matrix direction helper (0x8252E160, descriptive name): yaw/pitch of `(0,0,1)` transformed by a `Mtx`, with
  `fmod` by 180, reproduces 95.5% plain (55/55 instructions); the only remaining words are the two constants.
  CD2 loads both `57.29578f` (`lfs pool+0x2E4`) and `180.0` (`lfd pool+0x650`) from one program-wide pool
  anchor, while the per-file LTCG model places the double separately and emits a second `lis`, so it never
  reaches EXACT (76.4% under `--ltcg`, same as `CalcDirectionAngles`). Probe removed.
