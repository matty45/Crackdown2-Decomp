// ExplosionManager::cExplosionManager (Crackdown 2): STAND-IN. Bases cNonGameBase and GDb::cDebugPageHandler, as in
// RuffKing's header; RetClassName (0x8263EB98) is slot 11 of the vtable at 0x8212BAC8, as cNonGameBase's RetClassName,
// and the destructor (0x8263EBF8) restores the debug handler's three-slot table 0x8212BC28 at +0x7C. Fields are
// modelled up to the level-info vector only.
#ifndef EXPLOSIONMANAGER_CEXPLOSIONMANAGER_H
#define EXPLOSIONMANAGER_CEXPLOSIONMANAGER_H

#include "fun_runtime/class.h"
#include "gom/non_game_base.h"
#include "GDb/cDebugPageHandler.h"
#include "fun_runtime/vectorip.h"
#include "fun_runtime/pointer_list.h"
#include "ExplosionManager/cExplosivePool.h"

namespace ExplosionManager
{
    class cExplosive;
    class cExplosionLevelInfo;
    class cExplosionEffect;
    struct tExplosionData;

    class cExplosionManager : public cNonGameBase, public GDb::cDebugPageHandler
    {
    public:
        // CD2's constructor (0x823B8488, in the order-list region) takes only `this`.
        cExplosionManager();
        // RuffKing's (out of line there); CD2 inlines both: cExplosiveGrenade::RetDamageRadius (0x8261DAD0) reads the
        // singleton at 0x83800C30 and the level's entry of the vector whose storage starts at +0xA0.
        static cExplosionManager *RetExplosionManager() { return ms_pSingleton; }
        cExplosionLevelInfo *RetLevelInfo(unsigned int nLevel) { return m_vpExplosion[nLevel]; }
        static Fun_Runtime::cClass &StaticCreateClass();
        static const Fun_Runtime::cClass *ms_pcExplosionManagerClass;
        static RWS::CAttributeHandler *MakeNew(const RWS::CAttributePacket &, bool);
        virtual const char *RetClassName() const;
        // CD2 0x8263EAE0 / 0x8263EAF0: the registered-class pair, at the start of this object's code.
        virtual const Fun_Runtime::cClass &RetClass() const;
        virtual bool IsA(const Fun_Runtime::cClass &) const;
        // Reference signatures; CD2 dispatch is 0x8263F228.
        void InitiateExplosion(tExplosionData &Data);
        // CD2 0x8263F3E0: takes an explosive from the pool into the caller's pointer.
        void GetExplosive(cExplosive **pExplosive);
        // CD2 0x8263F498: returns an explosive to the pool and clears its list entry.
        void ReturnExplosive(cExplosive **pExplosive);

    private:
        static cExplosionManager *ms_pSingleton;
        cExplosionEffect *CreateExplosionInstance(const tExplosionData &Data); // CD2 0x8263ECE8
        void Chain(cExplosionEffect *pExplosion, const tExplosionData &Data); // CD2 0x8263ED50
        cExplosionEffect *Accumulate(tExplosionData &Data); // CD2 0x823A3E50
        // RuffKing's names and order after the bases; the destructor builds the list at +0x80.
        Fun_Runtime::cPointerList<cExplosive *> m_lpExplosive; // 0x80; RuffKing's cList<cExplosive *>
        unsigned char m_unmodelled8C[0x90 - 0x8C];
        Fun_Runtime::cVectorip<cExplosionLevelInfo *, 15> m_vpExplosion;
        // The registrar and StaticCreateClass give the complete size (0x928B0); the fields between the level-info
        // vector and the explosive pool are not modelled yet.
        unsigned char m_unmodelledE0[0x83A30 - 0xE0];
        cExplosivePool m_ExplosivePool; // 0x83A30; RuffKing's cPool<cExplosive,250>
        unsigned char m_unmodelled928A0[0x928B0 - 0x928A0];

        CD2_LAYOUT_CHECKS(cExplosionManager,
            CD2_SIZE(cExplosionManager, 0x928B0)
            CD2_OFFSET(cExplosionManager, m_lpExplosive, 0x80)
            CD2_OFFSET(cExplosionManager, m_vpExplosion, 0x90)
            CD2_OFFSET(cExplosionManager, m_ExplosivePool, 0x83A30))
    };
}

#endif // EXPLOSIONMANAGER_CEXPLOSIONMANAGER_H
