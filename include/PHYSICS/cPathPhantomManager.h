// PHYSICS::cPathPhantomManager (STAND-IN): RuffKing's manager of the phantoms that clear a moving object's path; only
// what CD2's game code reaches is declared. CD2's cVehicle::CreateObjectPathPhantom (0x826D9408) loads the manager
// from 0x83800E14, the global RuffKing's GetPathPhantomManager returns (g_pPathPhantomManager), and calls
// RequestObjectPathPhantom (0x82705E38) with the owner and the vehicle's sound volume in f1 only; RuffKing's also
// passes three ranges and a collision layer. CD2 has no out-of-line copy of GetPathPhantomManager: its callers expand
// it, so it is inline here (RuffKing's asserts on a missing manager, which a release build drops).
#ifndef PHYSICS_CPATHPHANTOMMANAGER_H
#define PHYSICS_CPATHPHANTOMMANAGER_H

namespace PHYSICS
{
    class cDynamicBody;
    class cUsePathPhantom;

    class cPathPhantomManager
    {
    public:
        cUsePathPhantom *RequestObjectPathPhantom(cDynamicBody *pOwner, float fVolume);
    };

    extern cPathPhantomManager *g_pPathPhantomManager;

    inline cPathPhantomManager *GetPathPhantomManager()
    {
        return g_pPathPhantomManager;
    }
}

#endif // PHYSICS_CPATHPHANTOMMANAGER_H
