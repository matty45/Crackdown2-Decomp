// Kaim::CFindNearestData (Crackdown 2): STAND-IN from RuffKing's kyfindnearestdata.h, for the one function that game code
// calls here; its base (CGraphData) and layout are not modelled.
#ifndef KAIM_CFINDNEARESTDATA_H
#define KAIM_CFINDNEARESTDATA_H

namespace Kaim
{
    class CVector;

    class CFindNearestData
    {
    public:
        // CD2 0x82C49308 (RuffKing 0x82F6F1C8): the number of vertices within maxDistance of pos on every axis, whose
        // indices it leaves in vertices.
        int FindVertices(const CVector &pos, float maxDistance, int *&vertices) const;
    };
}

#endif // KAIM_CFINDNEARESTDATA_H
