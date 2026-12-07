// Fun_Runtime maths helpers: RuffKing's Fundamental/maths.h names and signatures (RuffKing keeps out-of-line copies,
// Clamp<float> at 0x822F45E0). The bodies are ours, from CD2's inlined copies: cTimeOfDay::SetPeriod (0x82774D98)
// tests the maximum first and returns the reference it selects.
#ifndef FUN_RUNTIME_MATHS_H
#define FUN_RUNTIME_MATHS_H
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
}
#endif
