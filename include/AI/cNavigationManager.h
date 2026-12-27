// AI::cNavigationManager (Crackdown 2): STAND-IN from RuffKing's cNavigationManager.h: its first member, the three global
// graphs. CD2's 0x82455B90 reads the pedestrian graph from the start of the object at cAiManager's 0x64.
#ifndef AI_CNAVIGATIONMANAGER_H
#define AI_CNAVIGATIONMANAGER_H

namespace AI
{
    class cLogicalGraph;

    // RuffKing's (its values too).
    enum eGlobalGraphType
    {
        eGG_Pedestrian = 0,
        eGG_Road,
        eGG_Flight,
        eGG_Num
    };

    class cNavigationManager
    {
    public:
        cLogicalGraph *RetGlobalLogicalGraph(eGlobalGraphType nType) const { return m_apLogicalGraphs[nType]; }

    private:
        cLogicalGraph *m_apLogicalGraphs[eGG_Num]; // 0x0
    };
}

#endif // AI_CNAVIGATIONMANAGER_H
