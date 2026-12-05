// Fun_Runtime::cRandGen: linear congruential generator, inline in CD2. Names and layout from the RuffKing PDB.
// NOT YET VERIFIED: no function using it is byte-exact yet (VFX::cAmbientVFXSpawner::CalcRand*,
// GameManagement::cGameModeArena::GetRandSpawnPointInList). Both batch-1 agents saw the same shape independently:
// each Rand clears m_nSeed and steps m_nNext; the seeding constructor stores the seed into both words.
// The default constructor zeroes both words (RuffKing's out-of-line body) and is inline here: CD2's initializer for
// characterconsts.h's CHARACTER::gRandGen, in about a thousand objects, constructs with no code (the object is
// initialised statically) and only registers the empty destructor; this inline pair reproduces both functions.
#ifndef FUN_RUNTIME_RANDGEN_H
#define FUN_RUNTIME_RANDGEN_H

#include "fun_runtime/class.h"

namespace Fun_Runtime
{
    class cRandGen
    {
    protected:
        unsigned long m_nNext;
        unsigned int m_nSeed;

    public:
        cRandGen() : m_nNext(0), m_nSeed(0) {}
        cRandGen(unsigned int seed) : m_nNext(seed), m_nSeed(seed) {}
        ~cRandGen() {}
        unsigned int Rand()
        {
            // CD2 stores the stepped word before it clears m_nSeed (0x825371F0: stw m_nNext, then stw 0, m_nSeed).
            m_nNext = m_nNext * 1103515245 + 12345;
            m_nSeed = 0;
            return (m_nNext >> 16) & 0x7FFF;
        }
        unsigned int Rand(unsigned int max) { return Rand() % max; }
        // RuffKing's (out of line there); CD2 expands it, as in cVehicleAttackedRockingBehaviour::Update (0x824CF9C0).
        float FRand(float fInMin, float fInMax) { return (float)Rand() * (fInMax - fInMin) * (1.0f / 32767.0f) + fInMin; }
        // RuffKing's (out of line there, 0x82337FC0): a value in [-1, 1], subtracting g_GlobalConstants.CONST_FLOAT_1.
        // CD2 expands it in about 25 functions of different objects (cVirtualCamera::InitCameraBasis 0x825371F0,
        // cFlocket::Launch), each reading the constant from the copy of the object that kept its body (0x830B1B30).
        float FRandx() { return (float)Rand() * (2.0f / 32767.0f) - g_GlobalConstants.CONST_FLOAT_1; }
    };

    // RuffKing's shared generator; CD2's is at 0x83803398 (the rocking behaviour's interval draw steps it).
    extern cRandGen g_RandGen;
}

#endif // FUN_RUNTIME_RANDGEN_H
