// RuffKing cStateMachine.obj (Libraries/Shared/Fundamental/cStateMachine.cpp).
#include "fun_runtime/cStateMachine.h"
#include "fun_runtime/State.h"

namespace Fun_Runtime
{
    bool cStateMachine::GoTo_State(Fun_Runtime::State *NextState)
    {
        if (NextState == CurrentState)
            return false;
        if (CurrentState)
            CurrentState->EndState(this);
        CurrentState = NextState;
        if (NextState)
            NextState->BeginState(this);
        return true;
    }
}
