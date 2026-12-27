// Fun_Runtime/cClass.cpp: RuffKing's and Burn's Libraries/Shared/Fundamental/cClass.cpp. Only the constructor that
// cGrappler's registrar needs in its link is written yet.
#include "fun_runtime/inheritance_registrar.h"

namespace Fun_Runtime
{
    // CD2 0x8264AA18.
    cInheritanceRegistrar::cInheritanceRegistrar(cClass &child, cClass &parent)
    {
        child.m_lParents.push_back(&parent);
        parent.m_lChildren.push_back(&child);
        child.RecursivelyAddParent(parent);
    }
}
