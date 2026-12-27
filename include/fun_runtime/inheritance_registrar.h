// Fun_Runtime::cInheritanceRegistrar: a static object that registers one class as another's child. The name is the
// reference cClass.h's. The constructor is an ordinary function of cClass.cpp (CD2 0x8264AA18; RuffKing 0x8273AE78, not
// inline there either), which CD2's link expands in every registrar's initializer but one: cGrappler's (0x82FD36A8), whose
// file is not optimized from its middle on, calls it. So these initializers are exact only under LTCG.
#ifndef FUN_RUNTIME_INHERITANCE_REGISTRAR_H
#define FUN_RUNTIME_INHERITANCE_REGISTRAR_H

#include "fun_runtime/class.h"

namespace Fun_Runtime
{
    class cInheritanceRegistrar
    {
    public:
        cInheritanceRegistrar(cClass &child, cClass &parent);
    };
}

#endif
