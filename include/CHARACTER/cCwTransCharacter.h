// CHARACTER::cCwTransCharacter (Crackdown 2 only; Burn calls it cPlayerCharacter): STAND-IN, sized to CD2. Evidence:
// its StaticCreateClass builds cClass(0x6A1, "cCwTransCharacter", 0x2E00); its constructor 0x82231358 (its
// SpawnFromPrototype tail-calls it) calls cCharacter's constructor 0x82543408. CD2's cFrontEndAgent also derives from
// it.
// Burn's cPlayerCharacter gives the skill-set, invulnerability, death-limbo, friendly-kill and last-vehicle member
// names. CD2 has m_SkillSet at +0x2CC4 (its transform flag at +0x2D20), a 16-bit power-up mask at +0x2D64,
// death-limbo/friendly-kill flags at +0x2DA4/+0x2DA5 and last vehicle ID at +0x2DD0. Byte +0x2DA6 remains unnamed.
// cCharacter's recovered primary slots give the prefix for these overrides; each slot is checked against CD2.
#ifndef CHARACTER_CCWTRANSCHARACTER_H
#define CHARACTER_CCWTRANSCHARACTER_H

#include "CHARACTER/cCharacter.h"
#include "gom/object_prototype.h"
#include "RPG/cSkillSet.h"

namespace CHARACTER
{
    // The name is ours: CD2 0x8373BB20, which cCwTransCharacter::RetHardLockTargetDelay (0x8253BC08) returns.
    extern float g_fTransCharacterHardLockTargetDelay;

    class cCwTransCharacter : public cCharacter
    {
    private:
        unsigned int m_nInvulnerableEnd;
        RPG::cSkillSet m_SkillSet;
        // Burn's cPlayerCharacter m_pSkinGlowVFX. CD2 ReleaseAttachedVFX (0x82538548) and
        // TerminateAttachedVFX (0x82538590) pass this member to cCharacter::RemoveEffect.
        VFX::cParticleEffectInstance *m_pSkinGlowVFX; // 0x2D28
        // Burn's cPlayerCharacter m_vGroundPos; CD2 0x8253BC18 reads x/y/z here.
        Fun_Runtime::Vec3 m_vGroundPos;
        // Burn's cPlayerCharacter flag; CD2 0x8253A418 guards the proxy-equipment query with it.
        bool m_bReplicatedPrimaryWeaponVisible;
        // Burn's cPlayerCharacter flag; CD2 0x8253A430 reads it at 0x2D41.
        bool m_bReplicatedSecondaryWeaponVisible;
        // Burn's cPlayerCharacter replicated members; CD2 ResetReplicatedVariables (0x82539DF8) resets them.
        bool m_bReplicatedLedgeSticky;                 // 0x2D42
        unsigned char m_pad2D43[0x2D44 - 0x2D43];
        float m_fReplicatedWingBankAng;                // 0x2D44
        float m_fReplicatedWingStrafeAng;              // 0x2D48
        float m_fReplicatedWingFBAng;                  // 0x2D4C
        bool m_bReplicatedWingPullup;                  // 0x2D50
        unsigned char m_nReplicatedHand2HandVariation; // 0x2D51
        bool m_bReplicatedInDeathLimbo;                // 0x2D52
        bool m_bReplicatedKilledByFriendly;            // 0x2D53
        unsigned char m_nReplicatedTargetID;           // 0x2D54
        unsigned char m_aReplicatedSkills[6];          // 0x2D55
        bool m_bReplicatedLightAttachmentActive;       // 0x2D5B
        unsigned char m_nReplicatedTeleportState;      // 0x2D5C
        unsigned char m_pad2D5D[0x2D60 - 0x2D5D];
        unsigned int m_nReplicatedRankLevel;           // 0x2D60
        unsigned short m_nPowerUpStatus;               // 0x2D64
        unsigned char m_pad2D66[0x2DA4 - 0x2D66];
        bool m_bInDeathLimbo;
        bool m_bKilledByFriendly;
        unsigned char m_byte2DA6;
        unsigned char m_pad2DA7[0x2DA8 - 0x2DA7];
        // Burn's cPlayerCharacter members: CD2 InitVariables (0x825383D8) clears the wing fields and stamps.
        unsigned int m_Colour;              // 0x2DA8
        char m_HeadModel;                   // 0x2DAC
        char m_ShaderVariation;             // 0x2DAD
        unsigned char m_pad2DAE[0x2DB0 - 0x2DAE];
        float m_fWingBankAng;               // 0x2DB0
        float m_fWingStrafeAng;             // 0x2DB4
        float m_fWingFBAng;                 // 0x2DB8
        bool m_bWingPullup;                 // 0x2DBC
        unsigned char m_pad2DBD[0x2DC0 - 0x2DBD];
        float m_fWingSuitUpdraft;           // 0x2DC0
        unsigned int m_nSkillGlowTimestamp; // 0x2DC4
        float m_fTeleportTimer;             // 0x2DC8
        bool m_bForceTeleportReplication;   // 0x2DCC
        unsigned char m_pad2DCD[0x2DD0 - 0x2DCD];
        unsigned int m_nLastVehicleHitID;   // 0x2DD0
        // Burn's member follows the ID; CD2 SetLastVehicleHitID writes 0.4f here.
        float m_fLastVehicleHitTimer;       // 0x2DD4
        unsigned char m_nDropSpamCounter;   // 0x2DD8
        unsigned char m_pad2DD9[0x2E00 - 0x2DD9];

    public:
        static const Fun_Runtime::cClass *ms_pcCwTransCharacterClass;
        static Fun_Runtime::cClass &StaticCreateClass();
        // STAND-IN, name follows this class's prototype factory. CD2 0x825380E8 allocates 0x460 bytes;
        // constructor 0x82312E00 calls cCharacterPrototype's constructor (0x8254D4C8) first.
        class cCwTransCharacterPrototype : public cCharacter::cCharacterPrototype
        {
        private:
            // Burn's player prototype names/order. CD2 constructor 0x82312E00
            // fills five four-resource body/head rows at +0x330/+0x380 and clears
            // the five profile/skeleton arrays. Getters 0x825399A0..0x82539A30
            // establish each remaining array's offset and element type.
            RWS::CResource *m_apTransBodyLODs[5][4];
            RWS::CResource *m_apTransHeadLODs[5][4];
            Anim::cAnimationProfile *m_pAnimationProfileArray[5];
            cCharacterProfile *m_pProfileArray[5];
            RPG::cExplosivesSkillProfile *m_pExplosivesArray[5];
            cStrengthSkillProfile *m_pStrengthArray[5];
            unsigned int m_eSkeletonTypeIndex[5];
            float m_fInitMinScales[5];
            float m_fInitMaxScales[5];
        public:
            cCwTransCharacterPrototype(const RWS::CAttributePacket &);
            // CD2 table 0x82005568 slot 5 returns the file's Ret_OK object.
            virtual Fun_Runtime::RetVal Init(const RWS::CAttributePacket &);
            // CD2 table 0x82005568 slot 1 (0x82539220); the derived prototypes' tables (0x82162A20, cFrontEndAgent's)
            // keep it.
            virtual void HandleAttributes(const RWS::CAttributePacket &);
            virtual void SetCharacterProfile(unsigned char nLevel, const char *szProfileName);
            virtual void SetExplosivesProfile(unsigned char nLevel, const char *szProfileName);
            virtual void SetStrengthProfile(unsigned char nLevel, const char *szProfileName);
            virtual void SetAnimationProfile(unsigned char nLevel, const char *szProfileName);
            virtual const Anim::cAnimationProfile *RetAnimationProfile(unsigned char nLevel) const;
            virtual const cCharacterProfile *RetPtrProfile(unsigned char nLevel) const;
            virtual const RPG::cExplosivesSkillProfile *RetPtrExplosives(unsigned char nLevel) const;
            virtual const cStrengthSkillProfile *RetPtrStrength(unsigned char nLevel) const;
            virtual unsigned int RetSkeletonID(unsigned char nLevel) const;
            virtual float RetInitMinScale(unsigned char nLevel) const;
            virtual float RetInitMaxScale(unsigned char nLevel) const;

            CD2_LAYOUT_CHECKS(cCwTransCharacterPrototype,
                CD2_SIZE(cCwTransCharacterPrototype, 0x460)
                CD2_OFFSET(cCwTransCharacterPrototype, m_apTransBodyLODs, 0x330)
                CD2_OFFSET(cCwTransCharacterPrototype, m_apTransHeadLODs, 0x380)
                CD2_OFFSET(cCwTransCharacterPrototype, m_pAnimationProfileArray, 0x3D0)
                CD2_OFFSET(cCwTransCharacterPrototype, m_pProfileArray, 0x3E4)
                CD2_OFFSET(cCwTransCharacterPrototype, m_pExplosivesArray, 0x3F8)
                CD2_OFFSET(cCwTransCharacterPrototype, m_pStrengthArray, 0x40C)
                CD2_OFFSET(cCwTransCharacterPrototype, m_eSkeletonTypeIndex, 0x420)
                CD2_OFFSET(cCwTransCharacterPrototype, m_fInitMinScales, 0x434)
                CD2_OFFSET(cCwTransCharacterPrototype, m_fInitMaxScales, 0x448))
        };

        // CD2 0x82538150 forwards the prototype to constructor 0x82231358.
        cCwTransCharacter(GOM::cObjectPrototype *prototype);
        static RWS::CAttributeHandler *SpawnFromPrototype(GOM::cObjectPrototype *prototype, void *memory);
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        // CD2 0x82538078 / 0x82538088: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // CD2 0x82538890; RuffKing's CanUpdate, guarded by the simulated-proxy role and teleport timer.
        virtual bool CanUpdate();
        // CD2 0x825383D8 resets the player's replicated fields, then calls the character base.
        virtual void InitVariables();
        // CD2 primary slot 391; the embedded skill set owns the transformation flag.
        virtual bool IsTransformationRequired() const;
        // CD2 0x82538A60; RuffKing/Burn name the slot.
        virtual unsigned char RetTransformLevel() const;
        virtual unsigned char RetAthleticLevel() const;
        virtual unsigned char RetExplosivesLevel() const;
        virtual unsigned char RetStrengthLevel() const;
        virtual unsigned char RetFirearmsLevel() const;
        virtual char RetActualSkill(unsigned int skill) const;
        // CD2 0x82539088 clamps the post-transform skill to 1..5.
        virtual char RetSkill(unsigned int skill) const;
        virtual bool IsSkillAndBonusMaxed(unsigned int skill) const;
        virtual bool IsSkillMaxed(unsigned int skill) const;
        virtual bool vf384(unsigned int skill) const; // 0x825381E8; semantic virtual name remains unrecovered.
        virtual bool IsPowerUpActive(ePowerUp powerUp);
        virtual unsigned int GetMaxReplicatedFields() const;
        virtual bool IsInDeathLimbo() const;
        virtual unsigned char vf406() const; // 0x82538220: reads m_byte2DA6.
        virtual void vf407(unsigned char value); // 0x82538228: stores m_byte2DA6.
        virtual void SetKilledByFriendly(bool friendly);
        virtual unsigned int RetLastVehicleHitID() const;
        virtual void SetLastVehicleHitID(unsigned int nVehicleID);
        virtual void TermClump(); // 0x82538EE8: qualified character-base forwarding.
        // CD2 0x8253A418; RuffKing/Burn name the slot.
        virtual bool IsProxyPrimaryEquipVisible();
        // CD2 0x8253BC18; RuffKing/Burn name the slot.
        virtual Fun_Runtime::Vec3 RetGroundPositionForMoveTo() const;
        virtual void TriggerEnterWater(float fWaterLevel); // 0x82538880
        virtual void TriggerExitWater(float fWaterLevel); // 0x82538888
        virtual float RetHardLockTargetDelay() const; // CD2 0x8253BC08; inherited slot's purpose remains unrecovered.
        // The other primary slots where CD2's table (0x82018BE8, 453 slots) holds an address cCharacter's (0x821130C8)
        // does not; names and signatures are the bases'.
        virtual bool EnterPhysicalState();                      // 7: 0x8253BA58
        // CD2 0x8253B9D8: non-virtual (three direct callers, no table slot); the other two state overrides call it.
        bool CanEnterPhysicalAndRenderableState();
        virtual bool HandleRenderableResources(GOM::cObjectPrototype *pPrototype); // 15: 0x823710A0
        virtual Fun_Runtime::RetVal Init(GOM::cObjectPrototype *);// 18: 0x825383A0
        virtual void PreTickUpdate(float fDeltaTime);                                  // 22: 0x8230E470
        virtual void TickUpdate(float fDeltaTime);              // 23: 0x825388C8
        virtual void PostTickUpdate(float fDeltaTime);                                  // 24: 0x823981A0
        virtual void LeavePhysicalState();                      // 27: 0x8253B8F0
        virtual bool EnterRenderableState(eResourcesType);      // 31: 0x8253BAB0
        virtual void LeaveRenderableState();                    // 32: 0x82380970
        virtual Fun_Runtime::RetVal Slot37();                   // 37: 0x82539B40
        virtual Fun_Runtime::RetVal Reinitialise(const Fun_Runtime::Mtx &); // 38: 0x82539A48
        virtual Fun_Runtime::RetVal TermForReuse();             // 39: 0x82538428
        virtual bool IsManagedByActivityManager();              // 62: 0x82548AB8
        virtual void Slot64();                                  // 63: 0x82580578
        virtual void vf68();                                    // 68: 0x82538E88
        virtual float TakeDamage(Damage::cDamage &Damage);      // 76: 0x8229FCB8
        virtual void SpawnAttachedVFX();                        // 295: 0x82538480
        virtual void ReleaseAttachedVFX(bool bReleaseNonCullable); // 296: 0x82538548
        virtual void TerminateAttachedVFX(bool bTermNonCullable); // 297: 0x82538590
        virtual void vf331();                                   // 331: 0x8253BBA8
        virtual void vf332();                                   // 332: 0x8253BB08
        virtual void vf351();                                   // 351: 0x82538A28
        virtual void vf366();                                   // 366: 0x823AC598
        virtual void vf367();                                   // 367: 0x8220E678
        virtual void vf368();                                   // 368: 0x8234A3F8
        virtual void vf376();                                   // 376: 0x8253A680
        virtual void vf377();                                   // 377: 0x82538AC0
        virtual RPG::cSkillSet *RetSkillSet();                  // 379: 0x822EDE50
        virtual void vf396();                                   // 396: 0x8230E290
        virtual bool vf398();                                   // 398: 0x825390D8
        virtual void vf400();                                   // 400: 0x827E56A8
        virtual void vf405();                                   // 405: 0x8253A4C8
        virtual void vf408();                                   // 408: 0x8231D730
        virtual void vf410();                                   // 410: 0x82538660
        virtual void vf411();                                   // 411: 0x825387F0
        virtual void vf412();                                   // 412: 0x825385D8
        virtual void ActivatePowerUp(ePowerUp nPowerUp, unsigned int nTime_ms, bool);                                   // 415: 0x8253B080
        virtual void vf416();                                   // 416: 0x8253B298
        virtual void vf417();                                   // 417: 0x8253B3F8
        virtual void vf418();                                   // 418: 0x8253B500
        virtual void vf419();                                   // 419: 0x8239A1C8
        virtual void vf421();                                   // 421: 0x82539C38
        virtual void vf422();                                   // 422: 0x82539CF0
        virtual void vf423();                                   // 423: 0x82539D40
        virtual void vf426();                                   // 426: 0x82329C90
        virtual void vf427();                                   // 427: 0x822E9CC0
        virtual void vf428();                                   // 428: 0x823381E0
        virtual void vf429();                                   // 429: 0x827E56A8
        virtual void vf430();                                   // 430: 0x8253BC40
        virtual void vf431();                                   // 431: 0x8253C188
        virtual void vf432();                                   // 432: 0x8253CA28
        virtual void vf433();                                   // 433: 0x8253CEB0
        virtual void vf434();                                   // 434: 0x8253CF68
        virtual void vf435();                                   // 435: 0x8253CFF0
        virtual void vf436();                                   // 436: 0x8253D080
        virtual void vf438();                                   // 438: 0x8253D128
        virtual void vf440();                                   // 440: 0x82539E90
        virtual void vf446();                                   // 446: 0x8253A2A0
        virtual void vf449();                                   // 449: 0x8253A430
        virtual void ResetReplicatedVariables();                // 450: 0x82539DF8
        virtual void vf451();                                   // 451: 0x8253B570
        // Replication-table slots where this class's table (0x82004EF0) differs from cCharacter's (0x82113810).
        virtual void ReplicateInitialFields();                  // cReplicatedClass 8: 0x8239A2F8
        virtual void ReplicateFields();                         // cReplicatedClass 9: 0x8253A6B0
        virtual void SkipDefaultReplicatedFields();             // cReplicatedClass 11: 0x8253F698
        // CD2's cCwTransCharacter table holds the shared zero-return body (0x827E56A8) in slot 16; the base's copy
        // (0x825ECFA8) returns 15.
        virtual unsigned int GetNumObjectIDBits() const { return 0; } // cReplicatedClass 16: 0x827E56A8
        virtual SNetworkHeader::etNetworkDataType GetReplicatedObjectType() const; // cReplicatedClass 22: 0x827E56A8
        // CD2 0x82538350 calls the out-of-line destructor 0x822C0488 (defined with cSkillSet).
        virtual ~cCwTransCharacter();
        // Slot 452, this class's one new virtual (CD2 0x827E56A8 returns 0; the table ends in a zero word after it).
        virtual void vf452();

        CD2_LAYOUT_CHECKS(cCwTransCharacter,
            CD2_SIZE(cCwTransCharacter, 0x2E00)
            CD2_OFFSET(cCwTransCharacter, m_nInvulnerableEnd, 0x2CC0)
            CD2_OFFSET(cCwTransCharacter, m_SkillSet, 0x2CC4)
            CD2_OFFSET(cCwTransCharacter, m_pSkinGlowVFX, 0x2D28)
            CD2_OFFSET(cCwTransCharacter, m_bReplicatedPrimaryWeaponVisible, 0x2D40)
            CD2_OFFSET(cCwTransCharacter, m_bReplicatedLedgeSticky, 0x2D42)
            CD2_OFFSET(cCwTransCharacter, m_fReplicatedWingBankAng, 0x2D44)
            CD2_OFFSET(cCwTransCharacter, m_nReplicatedTargetID, 0x2D54)
            CD2_OFFSET(cCwTransCharacter, m_aReplicatedSkills, 0x2D55)
            CD2_OFFSET(cCwTransCharacter, m_nReplicatedTeleportState, 0x2D5C)
            CD2_OFFSET(cCwTransCharacter, m_nReplicatedRankLevel, 0x2D60)
            CD2_OFFSET(cCwTransCharacter, m_nPowerUpStatus, 0x2D64)
            CD2_OFFSET(cCwTransCharacter, m_bInDeathLimbo, 0x2DA4)
            CD2_OFFSET(cCwTransCharacter, m_bKilledByFriendly, 0x2DA5)
            CD2_OFFSET(cCwTransCharacter, m_byte2DA6, 0x2DA6)
            CD2_OFFSET(cCwTransCharacter, m_nLastVehicleHitID, 0x2DD0)
            CD2_OFFSET(cCwTransCharacter, m_fLastVehicleHitTimer, 0x2DD4))
    };
}

#endif // CHARACTER_CCWTRANSCHARACTER_H
