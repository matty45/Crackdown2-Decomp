// GameManagement::cGMMResourceHolder<T>: the game-mode manager's table of arenas or prototypes. RuffKing and Burn
// declare it in GameManagement/cGMMResource.h with these members and functions. CD2 keeps RegisterResource and
// UnregisterResource, once for each holder (0x828418A8 to 0x82841D58), and expands the others: the vector is at +0 and the
// map at +0x10 of the two holders (0x8392D444, 0x8392D460).
#ifndef GAMEMANAGEMENT_CGMMRESOURCEHOLDER_H
#define GAMEMANAGEMENT_CGMMRESOURCEHOLDER_H

#include "fun_runtime/map.h"
#include "fun_runtime/string.h"
#include "fun_runtime/vector.h"
#include "cd2/layout.h"

namespace GameManagement
{
    template <class T>
    class cGMMResourceHolder
    {
    public:
        typedef Fun_Runtime::cVector<T *> tResourceVector;

        // Takes the first free entry, or a new one, and returns its index.
        int RegisterResource(T *pResource)
        {
            int nID = m_vResource.size();
            for (int i = 0; i < nID; ++i)
            {
                if (!m_vResource[i])
                {
                    nID = i;
                    break;
                }
            }
            if (nID == m_vResource.size())
                m_vResource.push_back(pResource);
            else
                m_vResource[nID] = pResource;
            m_ResourceMap.insert(std::make_pair(pResource->RetResourceName(), nID));
            return nID;
        }
        void UnregisterResource(int nID)
        {
            typename tResourceMap::iterator it = m_ResourceMap.find(m_vResource[nID]->RetResourceName());
            m_ResourceMap.erase(it);
            m_vResource[nID] = 0;
            for (int i = m_vResource.size() - 1; i >= 0 && !m_vResource[i]; --i)
                m_vResource.resize(m_vResource.size() - 1);
        }
        T *Find(int nID) { return m_vResource[nID]; }
        T *Find(const Fun_Runtime::cString &sName)
        {
            typename tResourceMap::iterator it = m_ResourceMap.find(sName);
            if (it != m_ResourceMap.end())
                return m_vResource[it->second];
            return 0;
        }
        T *operator[](int nID) { return m_vResource[nID]; }
        unsigned int Size() const { return m_vResource.size(); }

    private:
        typedef Fun_Runtime::cMap<Fun_Runtime::cString, unsigned int> tResourceMap;

        tResourceVector m_vResource;                            // 0x0
        tResourceMap m_ResourceMap;                             // 0x10
    };
}

#endif
