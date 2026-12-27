// Fun_Runtime maths helpers: RuffKing's Fundamental/maths.h names and signatures (RuffKing keeps out-of-line copies,
// Clamp<float> at 0x822F45E0). The bodies are ours, from CD2's inlined copies: cTimeOfDay::SetPeriod (0x82774D98)
// tests the maximum first and returns the reference it selects.
#ifndef FUN_RUNTIME_MATHS_H
#define FUN_RUNTIME_MATHS_H

#include <ppcintrinsics.h>

// RuffKing's per-object constants. CD2 keeps a copy of Pi2 right after each object's g_GlobalConstants (cScatter's at
// 0x83207F5C) and loads it instead of folding it, which a product with another constant gives. EPSILON's value is RuffKing's
// (0x82094348, right before Pi). CD2 bases the address of a constant used with it on the other one, as only a named
// constant does (cSucknBlowGun::UpdateTargetEffect, 0x82638A00); a literal 0.0001f is itself the base.
static const float EPSILON = 0.0001f;
static const float Pi = 3.14159265f;
static const float Pi2 = Pi * 2.0f;

namespace Fun_Runtime
{
    template <class T>
    inline const T &Clamp(const T &val, const T &min, const T &max)
    {
        if (val > max)
            return max;
        if (val < min)
            return min;
        return val;
    }

    // RuffKing's Min/Max (out-of-line copies such as Min<unsigned char> 0x82475FA8 and Max<int> 0x822F9310 return
    // InB when InA is the greater, respectively the smaller, else InA). CD2's AI::Squad::RetFreeAISlotCount
    // (0x824DA6A8) expands both.
    template <class T>
    inline T Min(const T InA, const T InB)
    {
        return InA > InB ? InB : InA;
    }

    template <class T>
    inline T Max(const T InA, const T InB)
    {
        return InA < InB ? InB : InA;
    }

    // RuffKing 0x822E8D98 and 0x8230CEE0: the sign of the difference picks the value, without a branch. CD2's
    // cScatterMeshResources::HandleAttributes (0x8224C280) expands fMax.
    inline float fMin(float a, float b)
    {
        return a - b >= 0.0f ? b : a;
    }

    inline float fMax(float a, float b)
    {
        return a - b >= 0.0f ? a : b;
    }

    // Burn's (0x82494820), whose code this body gives instruction for instruction, with the copy of val that only the
    // intrinsic leaves behind. CD2 has that copy too where it expands the function: cNetworkLODSubManager::Update
    // (0x823C2270, twice), cPickup's 0x8270A708 and cPlayer's 0x827229F0.
    inline void fClamp(float &val, const float &min, const float &max)
    {
        val = (float)__fsel(val - min, val, min);
        val = (float)__fsel(val - max, max, val);
    }
}
#endif
