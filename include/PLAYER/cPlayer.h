// PLAYER::cPlayer (Crackdown 2): STAND-IN, sized to CD2; only what matched code needs, the rest is padding. Evidence:
//   - Size 0x1160: StaticCreateClass 0x8271F198 builds cClass(4, "cPlayer", 0x1160). RuffKing's cPlayer (0x680 bytes)
//     is laid out differently.
//   - Bases: AI::cCharacterEntityIF first, as in RuffKing. The other bases start at 0x540 (the constructor 0x8271F7C8
//     stores vptrs at 0x540, 0x544 and 0x548; RuffKing: GDb::cDebugPageHandler, SaveGame::cLoadSaveObject,
//     cPlayerSystemInterface) and are not modelled: padding.
//   - m_bIsAIActive (0xD90; RuffKing's name) and m_bIsAITargeting (0xD91; the name is ours, after the script method):
//     cPlayer's script methods (registered in 0x8271F230) are "SetAIActive" (0x82724980: stores 0xD90, then re-applies
//     SetAITargeting with 0xD91), "IsAIActive" (0x82724990: returns 0xD90), "SetAITargeting" (0x82724998: stores 0xD91)
//     and "IsAITargeting" (0x82724A28: returns 0xD91). RuffKing has m_bIsAIActive only.
//   - Script methods "Set/IsAutomaticAIBreakout" (0x82724B40/0x82724B50) access 0xD92;
//     "RetAutomaticAIBreakoutFlags" (0x82724B58) reads the word at 0x858. The field names
//     follow the script names; their offsets are confirmed by these CD2 functions.
//   - RetName (0x82724808) is slot 4 of the cScriptHost vtable at +0x1C and returns this+0xDA4. RuffKing's
//     cPlayer::RetName returns m_strName, a 255-byte buffer at 0x41E; the CD2 buffer is at 0xDC0 after the +0x1C
//     subobject adjustment.
//   - Primary vtable 0x8200C0E0 (installed by the constructor): slots 112 and 113 are ShouldTriggerFootStepEvent
//     (0x82725750, true while the character's LOD level is at most 1) and ShouldTriggerBulletSoundEvent (0x82725780,
//     a 1 s interval), the slots cAiPlayer's overrides have; RuffKing's and Burn's cPlayer override both. Slot 94
//     (0x82720FD0) is HasRecentlyHadH2HContact by its code (RuffKing's m_nH2HContactFrame test), slot 92 (0x82720FC0)
//     ForceCharacterH2HContact. Slot 97 (0x8271F160, reads m_byteD99) and slot 130 (0x82720AC0, clears m_fEC4, the 5th
//     virtual cPlayer adds) have no reference counterpart. None of these slots is declared yet, so they are open.
// Known wrong, left for a structural fix: CD2 also registers cPlayer under GDb::cDebugPageHandler (inheritance registrar 0x82FF3C60), one
// of the bases whose vptrs the constructor stores at 0x540-0x548. The padding there stands in for those bases.
#ifndef PLAYER_CPLAYER_H
#define PLAYER_CPLAYER_H

#include "AI/cCharacterEntityIF.h"
#include "CHARACTER/cCwTransCharacterWrapper.h"
#include "fun_runtime/vector.h"
#include "fun_runtime/vec3.h"
#include "fun_runtime/mtx.h"
#include "ORB/cSkillPickupManager.h"
#include "rws/eventid.h"
#include "Input/cGameController.h"
#include "Input/cGameControlManager.h"
#include "Havok/hkQuaternion.h"
#include "cd2/layout.h"

namespace unknown
{
    class cVirtualCamera;
    // CD2 0x8385150C / 0x83851514: the two message objects cScriptManager's constructor (0x82770388) registers as
    // "iMsgScriptManagerBeginPlay" / "iMsgScriptManagerEndPlay". cPlayer's HandleEvents ignores them.
    extern RWS::CEventId iMsgScriptManagerBeginPlay;
    extern RWS::CEventId iMsgScriptManagerEndPlay;
}
// CD2 0x83823800: the message registered as "iMsgVirtualCameraModeChanged" (string 0x820F0C74); cPlayer's
// HandleEvents reacts to it. The declaration scope here is ours.
extern RWS::CEventId iMsgVirtualCameraModeChanged;

// CD2 0x8373BB10: the first of five strength thresholds cleared by CHARACTER::cGenCharProfile's constructor
// (0x82243D88). 0x82723828 compares a character's strength level with this byte. Name ours (no reference name).
extern unsigned char g_nRequiredStrengthToPickUp;

// CD2 0x83097AE6: gating byte in cPlayer::TickUpdate (0x82723E80), read just before the skill-pickup updates.
// Purpose not recovered; the address is the evidence for the declaration.
extern unsigned char g_83097AE6;

namespace PLAYER
{
    class cPlayer : public AI::cCharacterEntityIF
    {
    private:
        unsigned char m_pad540[0x54D - 0x540];
        // CD2 0x8252E910 sets this byte when the local player's camera is not in the debug fly mode. Name ours.
        bool m_bCameraModeDirty; // 0x54D
        unsigned char m_pad54E[0x560 - 0x54E];
        // Fields used by vf128 (0x827209E0), a non-authority early-out state update. CD2 addresses the cached
        // position at 0x580 and its valid flag at 0x560 through one base register, so they form one state record:
        // valid flag at +0, previous height at +0x14, the character script position at +0x20 and a fall threshold at
        // +0x30. Names are ours (no reference counterpart).
        struct cCachedPositionState
        {
            bool valid;                       // +0x00 (0x560)
            unsigned char m_pad[0x14 - 1];
            float height;                     // +0x14 (0x574)
            unsigned char m_pad2[0x20 - 0x18];
            Fun_Runtime::Vec3 position;       // +0x20 (0x580)
            float threshold;                  // +0x30 (0x590)
        };
        cCachedPositionState m_cachedPositionState; // 0x560 (0x40 bytes, 16-byte aligned by its Vec3)
        unsigned char m_pad5A0[0x7E4 - 0x5A0];
        // CD2 ForceCharacterH2HContact/HasRecentlyHadH2HContact (0x82720FC0/0x82720FD0);
        // RuffKing names the saved game-tick count m_nH2HContactFrame.
        unsigned int m_nH2HContactFrame;
        unsigned char m_pad7E8[0x7EC - 0x7E8];
        // CD2 0x827247A8 stores its angle here and the matching world-up rotation at 0x810; 0x827229F0 accumulates the
        // angle. Names are ours (no reference counterpart in RuffKing's differently-laid-out cPlayer).
        float m_fYaw;             // 0x7EC
        unsigned char m_pad7F0[0x810 - 0x7F0];
        hkQuaternion m_qYaw;      // 0x810
        unsigned char m_pad820[0x858 - 0x820];
        int m_nAutomaticAIBreakoutFlags; // 0x858
        int m_nCameraMode; // 0x85C; CD2 0x82723CD0 caches the active virtual camera's mode here; name ours
        unsigned char m_pad860[0xD90 - 0x860];
    protected:
        bool m_bIsAIActive;         // 0xD90
        bool m_bIsAITargeting;      // 0xD91
        bool m_bAutomaticAIBreakout; // 0xD92
    private:
        unsigned char m_padD93[0xD99 - 0xD93];
        bool m_byteD99; // 0xD99: a flag (slot 97 returns it as bool)
        unsigned char m_padD9A[0xDA2 - 0xD9A];
        // CD2 0x82723828 gates its pickup predicate on this byte. Name ours (no reference counterpart).
        bool m_byteDA2; // 0xDA2
        unsigned char m_padDA3[0xDC0 - 0xDA3];
    protected:
        char m_strName[255]; // 0xDC0; RuffKing name and size, CD2 RetName address adjusted from cScriptHost
    private:
        unsigned char m_padEBF[0xEC0 - 0xEBF];
        // CD2 0x82720AD0 compares this timestamp with m_fEC4; both are cleared/renewed by the stun-damage code.
        // Name is ours (no reference field name recovered).
        float m_fEC0; // 0xEC0
        float m_fEC4; // 0xEC4
        unsigned char m_padEC8[0xED3 - 0xEC8];
        // RuffKing names: the camera-cut gate (m_bCanCameraCut at 0x533, m_bForceCameraCut at 0x534 there) and
        // the three Vec3s plus squared radius that follow it. IsAllowedToActivateCameraCut (0x827257B8) reads
        // 0xED3/0xED4 as the gate and 0xEE0/0xF10 as the position and radius, in RuffKing's member order.
        bool m_bCanCameraCut;      // 0xED3
        bool m_bForceCameraCut;    // 0xED4
        unsigned char m_padED5[0xEE0 - 0xED5];
        Fun_Runtime::Vec3 m_vCameraCutPos;  // 0xEE0
        Fun_Runtime::Vec3 m_vCameraPos;     // 0xEF0
        Fun_Runtime::Vec3 m_vTargetPos;     // 0xF00
        float m_fCameraCutRadSq;            // 0xF10
        unsigned char m_padF14[0xF18 - 0xF14];
        unknown::cVirtualCamera *m_pCamera; // 0xF18, returned by the script method RetCameraPtr
        unsigned char m_padF1C[0xF34 - 0xF1C];
        // The script method "GatherNearestObjects" (0x82724B60) fills this vector with characters' entities and other
        // game objects, "RetGatheredNearestObject" (0x82724EA8) indexes it, and that method's invoke (0x82726320)
        // converts the element to its script host at +0x1C: the type is their common base. Name ours.
        Fun_Runtime::cVector<cNonGameBase *> m_vGatheredObjects; // 0xF34
        bool m_bGatheredObjectsValid; // 0xF44; name ours
        unsigned char m_padF45[0xF4C - 0xF45];
        // CD2 0x82723E80 calls the skill-pickup manager's update methods on this subobject; its size (0x9C) ends at
        // 0xFE8, where the class's next state begins.
        ORB::cSkillPickupManager m_SkillPickupManager; // 0xF4C
        unsigned char m_padFE8[0xFF0 - 0xFE8];
        // CD2 0x827238F8 reads three floats here (0xFF0..0xFF8, never 0xFFC) and returns them as a Vec3 through the
        // OldVec3 conversion, which sets w = 1.0. Name ours.
        Fun_Runtime::OldVec3 m_vTargetFocus; // 0xFF0
        unsigned char m_pad1000[0x1160 - 0x1000];

    public:
        // CD2 primary slot 18 overrides the character-interface initializer.
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *);

        // CD2 0x8271F140: cScriptHost slot 1; descriptive method name is ours.
        virtual const Fun_Runtime::cScriptTypeRegistration *RetScriptTypeRegistration() const;
        // The body (0x823B7ED8) lies in the order-list region; its deleting wrapper (0x8271FE70) calls it.
        virtual ~cPlayer();
        // CD2's prototype allocation is 0x70 bytes; its slot 5 (0x82725740) is Init, as in RuffKing. Base as in RuffKing.
        // MakeNew (0x8271F0A8) calls GOM::cObjectPrototype's constructor with the packet and installs the vtables
        // 0x8213D518 (at 0) and 0x821327A4 (at 0x18, shared by every prototype).
        class cPlayerPrototype : public AI::cCharacterEntityIF::cCharacterEntityIFPrototype
        {
        public:
            // __forceinline: CD2 inlines the constructor chain into MakeNew (as cCharacterInterfacePrototype's).
            __forceinline cPlayerPrototype(const RWS::CAttributePacket &packet)
                : AI::cCharacterEntityIF::cCharacterEntityIFPrototype(packet) {}
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);

            CD2_LAYOUT_CHECKS(cPlayerPrototype,
                CD2_SIZE(cPlayerPrototype, 0x70))
        };
        // CD2 0x8252E910 reads the camera through an inline accessor (its null test is signed) and sets the
        // camera-mode dirty flag. Both names are ours.
        void *RetCamera() const { return m_pCamera; }
        // The same with the camera's type; the name is ours.
        unknown::cVirtualCamera *RetVirtualCamera() const { return m_pCamera; }
        // CD2 0x82534550 / 0x82534698 store the activated camera into m_pCamera. Descriptive name ours.
        void SetCamera(unknown::cVirtualCamera *pCamera) { m_pCamera = pCamera; }
        void SetCameraModeDirty() { m_bCameraModeDirty = true; }
        static const Fun_Runtime::cClass *ms_pcPlayerClass;
        // RuffKing's name; CD2 0x83800F88, read by cTacticalObjective::IsLocalPlayerNearby (0x82478A80).
        static cPlayer *g_pLocalPlayer;
        // CD2 0x828889A8 (script method "RetLocalPlayer"); static and inline in Burn's cPlayer too.
        // RetLocalPlayerCharacter: RuffKing's name; inline in CD2 (cBreachHoleMission::IsLocalPlayerNearby 0x82473330
        // expands it). It converts
        // the typed safe pointer directly: one null test before the 0x1C adjustment, where RetCharacter's conditional
        // adds a register copy.
        static cPlayer *RetLocalPlayer() { return g_pLocalPlayer; }
        static CHARACTER::cCharacter *RetLocalPlayerCharacter()
        {
            // The prop carry hook (0x8272AB30) assumes a live local player.
            // The separate namespace accessor below supplies the singleton guard.
            return g_pLocalPlayer->m_pCharacter;
        }
        static Fun_Runtime::cClass &StaticCreateClass();
        // RuffKing's name: scales the analogue stick input through a piecewise-linear curve. CD2 0x8271F720.
        static float FilterInput_Squared(float fInput);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *, void *memory);
        virtual const char *RetName() const;
        virtual const char *RetClassName() const;
        // CD2 0x82721A98: slot 5 of this class's event-handler table (0x8213D4B4).
        virtual void HandleEvents(RWS::CMsg &);
        // CD2 0x8271F038 / 0x8271F048: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        void SetAIActive(bool active);
        bool IsAIActive() const;
        bool IsAITargeting() const;
        // The invoke (0x82726158) reads the flags as a signed number; RuffKing's flags are int too.
        void SetAutomaticAIBreakout(bool enabled, int flags);
        bool IsAutomaticAIBreakout() const;
        int RetAutomaticAIBreakoutFlags() const;
        unknown::cVirtualCamera *RetCameraPtr() const;
        // CD2 0x82724B60: script method "GatherNearestObjects". Collects up to fMaxObjects objects within fRadius into
        // m_vGatheredObjects and returns their number; the invoke (0x82726288) passes and pushes plain floats. The
        // parameter names are ours.
        float GatherNearestObjects(float fRadius, float fMaxObjects);
        // CD2 0x82724928: script method "IsPlayingAMiniGame" (RuffKing's name). True only for the local player and
        // only while the current game-mode session was started as a mini-game. Const (RuffKing's is not): the registrar
        // (0x8271F230) calls the factory it shares with the other flag getters, where a factory used once is expanded.
        bool IsPlayingAMiniGame() const;
        // CD2 0x8232FA18 (RuffKing's name): the player's per-frame update; 0x82723D50 (Slot22) forwards to it.
        void MainUpdate();
        // RuffKing's and Burn's helper used by the camera-cut and input code: the local controller when this object
        // is the network authority, otherwise null.
        Input::cGameController *GetGameController()
        {
            if (!IsAuthority())
                return 0;
            return Input::cGameControlManager::RetInstancePtr()->RetPrimaryController();
        }
        // CD2 0x82723CD0: re-reads the active camera's mode into m_nCameraMode; called by HandleEvents for the
        // virtual-camera-mode-changed message. Descriptive name is ours.
        void UpdateCameraMode();
        // CD2 0x82724EA8: script method "RetGatheredNearestObject" (1-based index).
        cNonGameBase *RetGatheredNearestObject(float fIndex);
        // CD2 0x827238F8: the focus point the targeting interface reports for this player. RuffKing's name.
        Fun_Runtime::Vec3 RetTargetFocusPoint();
        // CD2 0x82723828: the object-interaction pickup gate (grounded, controller near ground, strength level).
        // Descriptive name ours (RuffKing's same test is inlined in its pick-up code).
        bool IsAllowedToPickUpObject();
        void SetAITargeting(bool bAITargeting);
        // CD2 0x82724448: fills the output matrix from the vehicle's transform while the character is in a vehicle,
        // otherwise from the character's transform when it ragdolls (or would like to), else from its head transform.
        // RuffKing's name for the reference's same-purpose accessor.
        void GetBodyMatrix(Fun_Runtime::Mtx *pMatrix);

        // Primary-table overrides (table 0x8200C0E0): slots 92, 94, 112 and 113.
        virtual void ForceCharacterH2HContact();
        virtual bool HasRecentlyHadH2HContact();
        virtual bool ShouldTriggerFootStepEvent();
        virtual bool ShouldTriggerBulletSoundEvent();
        // CD2 0x82720AD0: the AI fire/throw agents call it to skip a player who is stunned or damaged.
        // RuffKing's name.
        bool IsPlayerRecentlyStunnedOrDamagedNotControllable();
        virtual bool vf97();     // slot 97 (0x8271F160): returns m_byteD99; no reference name
        // CD2 0x827257B8: non-virtual; RuffKing's name. Local player, a camera-cut gate and distance to the cut position.
        bool IsAllowedToActivateCameraCut();
        // CD2 0x82725AA8 / 0x82725BE0: RuffKing's names; the active camera's cut state and the cut-action debounce.
        bool IsCameraCutActive();
        // CD2 0x82725B18: RuffKing's name; the default action is due when the cut input fires without a permitted cut,
        // or when the vehicle-entry input fires.
        bool ShouldDoDefaultActionOverCameraCut();
        void DebounceDefaultActionOverCameraCut();
        // CD2 0x82725858: clears the forced-cut flag, debounces the activate-cut action as authority and then
        // re-tries activation. Descriptive names are ours.
        void UpdateCameraCut();
        // CD2 0x827258C8: RuffKing's name; uses IsAllowedToActivateCameraCut and the active camera.
        void TryActivateCameraCut();

        // cPlayer's own primary slots 125..138 (table 0x8200C0E0 has 139 entries; cCharacterEntityIF ends at 124).
        // Unnamed slots keep their index; 125, 127 and 129 are bodies in the order-list region.
        virtual void vf125();
        virtual void vf126();
        virtual void vf127();
        virtual void vf128();
        virtual void vf129();
        virtual void vf130();    // 0x82720AC0: clears m_fEC4
        virtual void vf131();    // 0x82720B88: as authority, debounces GA_CHARACTER_OBJECTDROP
        virtual float vf132();
        virtual void vf133();
        virtual void vf134();    // 0x82720D70: as authority, debounces GA_CHARACTER_OBJECTINTERACT

        // CD2: cPlayer's own virtuals. Each slot below holds, in this class's CD2 vtable (and its derived classes'), an
        // address its base's table does not hold there, so the class overrides it; names and signatures are the bases'.
    public:
        virtual Fun_Runtime::RetVal Term(); // 6: 0x8237D410
        virtual bool EnterPhysicalState(); // 7: 0x821EE6B8
        virtual void PreTickUpdate(float fDeltaTime); // 22: 0x82723D50 forwards to MainUpdate
        virtual void TickUpdate(float fDeltaTime); // 23: 0x82723E80
        virtual void PostTickUpdate(float fDeltaTime); // 24: 0x82723E38
        virtual void GetActivityVolumeAttachMtx(Fun_Runtime::Mtx &mAttach); // 50: 0x82721230
        virtual void vf69(); // 69: 0x827240B8
        virtual void vf73(); // 73: 0x82720DC8
        virtual void vf74(); // 74: 0x823EFCD8
        virtual void vf77(); // 77: 0x8271FEC0
        virtual void vf78(); // 78: 0x82721AD8
        virtual void vf82(); // 82: 0x827205C8
        virtual void vf83(); // 83: 0x82386D18
        virtual void vf85(); // 85: 0x827203F0
        virtual void vf86(); // 86: 0x82720FF0
        virtual void vf93(); // 93: 0x822E6700
        virtual bool IsEnemy(CHARACTER::cCharacterInterface *pCharacterInterface); // 108: 0x8232F958
        virtual bool IsFriend(CHARACTER::cCharacterInterface *pCharacterInterface); // 109: 0x82399A88
        virtual void vf115(); // 115: 0x827219D0
        virtual void vf121(); // 121: 0x8237D1E0
        // CD2 slot 124 override (0x82723C80): copies the script host's position into the caller's vector.
        virtual bool vf124(Fun_Runtime::cScriptHost *pObj, Fun_Runtime::Vec3 *pOut);
        virtual void Notify(AI::cAIEvent *pEvent); // cScriptHost slot 2: 0x82724A30
    public:
        CD2_LAYOUT_CHECKS(cPlayer,
            CD2_SIZE(cPlayer, 0x1160)
            CD2_OFFSET(cPlayer, m_bCameraModeDirty, 0x54D)
            CD2_OFFSET(cPlayer, m_cachedPositionState, 0x560)
            CD2_OFFSET(cPlayer, m_nH2HContactFrame, 0x7E4)
            CD2_OFFSET(cPlayer, m_fYaw, 0x7EC)
            CD2_OFFSET(cPlayer, m_qYaw, 0x810)
            CD2_OFFSET(cPlayer, m_bIsAIActive, 0xD90)
            CD2_OFFSET(cPlayer, m_bIsAITargeting, 0xD91)
            CD2_OFFSET(cPlayer, m_bAutomaticAIBreakout, 0xD92)
            CD2_OFFSET(cPlayer, m_nAutomaticAIBreakoutFlags, 0x858)
            CD2_OFFSET(cPlayer, m_strName, 0xDC0)
            CD2_OFFSET(cPlayer, m_byteD99, 0xD99)
            CD2_OFFSET(cPlayer, m_fEC0, 0xEC0)
            CD2_OFFSET(cPlayer, m_fEC4, 0xEC4)
            CD2_OFFSET(cPlayer, m_bCanCameraCut, 0xED3)
            CD2_OFFSET(cPlayer, m_bForceCameraCut, 0xED4)
            CD2_OFFSET(cPlayer, m_vCameraCutPos, 0xEE0)
            CD2_OFFSET(cPlayer, m_fCameraCutRadSq, 0xF10)
            CD2_OFFSET(cPlayer, m_pCamera, 0xF18)
            CD2_OFFSET(cPlayer, m_vGatheredObjects, 0xF34)
            CD2_OFFSET(cPlayer, m_bGatheredObjectsValid, 0xF44)
            CD2_OFFSET(cPlayer, m_SkillPickupManager, 0xF4C)
            CD2_OFFSET(cPlayer, m_vTargetFocus, 0xFF0))

    public:
        // CD2 table 0x8200C0E0 differs from cCharacterEntityIF at these inherited slots.
        virtual void vf116(); // slot 116: 0x821F5B18
        virtual void vf117(); // slot 117: 0x82724990
    };
    // CD2 0x8271F698, defined in cPlayer.cpp; the name is ours.
    void SampleControlCurve(int nControls);

    // RuffKing declares both this namespace function and the static member.
    // Mission/zone callers test the singleton before converting its safe pointer.
    inline CHARACTER::cCharacter *RetLocalPlayerCharacter()
    {
        if (cPlayer::g_pLocalPlayer)
            return cPlayer::RetLocalPlayerCharacter();
        return 0;
    }
}

#endif // PLAYER_CPLAYER_H
