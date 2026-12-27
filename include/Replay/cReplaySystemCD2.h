// STAND-IN: RuffKing's cReplaySystemCD2 (Replay/cReplaySystemCD2.h), the packet recorder: only the state the replication
// code reads. CD2 keeps its streams at +0x4 and the oldest stream's index at +0x10 of the object at 0x83A05414.
#ifndef CD2_REPLAY_CREPLAYSYSTEMCD2_H
#define CD2_REPLAY_CREPLAYSYSTEMCD2_H

#include "cd2/layout.h"

// RuffKing's names and offsets; the members between the file and m_bRecording are not modelled.
class cReplaySystemCD2Stream
{
public:
    bool IsRecording() { return m_bRecording; }
    bool IsPlaying() { return m_bPlaying; }

protected:
    unsigned char m_unknown0[0x38];
    bool m_bRecording;                                  // 0x38
    bool m_bPlaying;                                    // 0x39

    CD2_LAYOUT_CHECKS(cReplaySystemCD2Stream, CD2_OFFSET(cReplaySystemCD2Stream, m_bRecording, 0x38)
        CD2_OFFSET(cReplaySystemCD2Stream, m_bPlaying, 0x39))
};

class cReplaySystemCD2
{
public:
    bool IsRecording();                                 // CD2 0x828FB348
    // RuffKing's (out of line there, 0x82AE4C78); CD2 expands it into cReplicatedClass::ReplicateWrite (0x82829EB0).
    bool IsPlaying() { return m_Streams[m_nOldestStream]->IsPlaying(); }

    static cReplaySystemCD2 g_ReplaySystemCD2;          // CD2 0x83A05414
    bool m_bForceInit;                                  // 0x0

protected:
    bool m_bRecording;                                  // 0x1
    bool m_bPlaying;                                    // 0x2
    cReplaySystemCD2Stream *m_Streams[3];               // 0x4
    unsigned char m_nOldestStream;                      // 0x10
    unsigned char m_nCurrentStream;                     // 0x11

    CD2_LAYOUT_CHECKS(cReplaySystemCD2, CD2_OFFSET(cReplaySystemCD2, m_Streams, 0x4)
        CD2_OFFSET(cReplaySystemCD2, m_nOldestStream, 0x10))
};

#endif // CD2_REPLAY_CREPLAYSYSTEMCD2_H
