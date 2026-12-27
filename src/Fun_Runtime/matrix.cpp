// Fun_Runtime/matrix.cpp: RuffKing's Libraries/Shared/Fundamental/matrix.cpp. Only the function cLoadBay::Update needs in
// its link is written yet.
#include "fun_runtime/mtx.h"

namespace Fun_Runtime
{
    // CD2 0x822FA8B8. It reads the rows in this order: the y line starts from the up row, the other two from the right row.
    Mtx &Mtx::TranslatePre(const Vec3 &translation)
    {
        m_Pos.x += GetRight().x * translation.x + GetUp().x * translation.y + GetAt().x * translation.z;
        m_Pos.y += GetUp().y * translation.y + GetAt().y * translation.z + GetRight().y * translation.x;
        m_Pos.z += GetRight().z * translation.x + GetUp().z * translation.y + GetAt().z * translation.z;
        return *this;
    }
}
