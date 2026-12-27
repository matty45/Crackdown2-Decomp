// STAND-IN: RuffKing layout and sole virtual, inherited by cPositionalProxy.
#ifndef CD2_NETWORK_CBASEPROXY_H
#define CD2_NETWORK_CBASEPROXY_H
#include "cd2/layout.h"
class cBaseProxy
{
public:
    // CD2 expands it into cPositionalProxy::ResetProxy (0x82829B60).
    virtual void ResetProxy()
    {
        m_BaseProxyFlags = 0;
        m_CurrentUpdateTime = 0xFFFFFF;
        m_LastUpdateTime = 0xFFFFFF;
        m_Owner = 0xFF;
        m_Lod = 0;
    }
    unsigned int m_BaseProxyFlags;
    unsigned int m_CurrentUpdateTime;
    unsigned int m_LastUpdateTime;
    unsigned char m_Owner;
    unsigned char m_Lod;
    CD2_LAYOUT_CHECKS(cBaseProxy, CD2_SIZE(cBaseProxy, 0x14))
};
#endif
