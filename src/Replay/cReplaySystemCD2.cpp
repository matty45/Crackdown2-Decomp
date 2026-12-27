// src/Replay/cReplaySystemCD2.cpp
//
// RuffKing's cReplaySystemCD2.obj (Libraries/Shared/Replay/cReplaySystemCD2.cpp): the packet recorder. Only the
// function that cReplicatedClass::ReplicateWrite needs in its link is here; config/splits.txt has the address range.

#include "Replay/cReplaySystemCD2.h"

bool cReplaySystemCD2::IsRecording()
{
    bool bRecording = false;
    for (int nStream = 0; nStream < 3; ++nStream)
    {
        if (m_Streams[nStream])
            bRecording |= m_Streams[nStream]->IsRecording();
    }
    return bRecording;
}
