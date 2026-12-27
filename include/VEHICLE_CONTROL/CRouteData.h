// VEHICLE_CONTROL::CRouteData: STAND-IN for the waypoints a vehicle controller follows. Its code is in
// cHelicopterController.cpp's range (0x82782AE8..0x82782DE8). RuffKing's cRouteData.h names the class, the members and the
// functions: the same 96 waypoints with the number of used slots at 0x600, the same order and bodies (GetWaypoint, then
// GetForwardHeading and GetForwardSlope, which call it, then these two). Its members after 0x602 and its size are not
// checked against CD2.
#ifndef VEHICLE_CONTROL_CROUTEDATA_H
#define VEHICLE_CONTROL_CROUTEDATA_H

#include "cd2/layout.h"
#include "fun_runtime/vec3.h"

namespace Fun_Runtime { class Vec2; }

namespace VEHICLE_CONTROL
{
    class CRouteData
    {
    public:
        // CD2 0x82782AE8: the waypoint at an index that wraps around the used slots, with w = 1.
        Fun_Runtime::Vec3 GetWaypoint(int iWaypoint) const;
        // CD2 0x82782D10 and 0x82782D70: free of the class, as RuffKing's static functions are.
        static float SinEnclosedAngle(const Fun_Runtime::Vec2 &v1, const Fun_Runtime::Vec2 &v2);
        static void Vec3ToVec2(const Fun_Runtime::Vec3 *v3, Fun_Runtime::Vec2 *v2, bool normalize);

        Fun_Runtime::Vec3 m_aWaypoints[96]; // 0x0
        unsigned short m_nSlotsUsed;        // 0x600

        CD2_LAYOUT_CHECKS(CRouteData,
            CD2_OFFSET(CRouteData, m_aWaypoints, 0x0)
            CD2_OFFSET(CRouteData, m_nSlotsUsed, 0x600))
    };
}

#endif // VEHICLE_CONTROL_CROUTEDATA_H
