// src/Network/NetReplicationCD2.cpp
//
// cReplicatedClass's replication code (RuffKing's NetReplicationCD2.obj, Libraries/Shared/Network/NetReplicationCD2.cpp).
// The address range and its evidence are in config/splits.txt; the class is declared in network/cReplicatedClass.h.
// CD2's build drops the reference build's debug field-name parameters. The open functions:
//     py -I tools/cd2.py tasks src/Network/NetReplicationCD2.cpp

#include "network/cReplicatedClass.h"
#include "fun_runtime/vec3.h"

// CD2 0x8282C328: on a read pass, the field is read only when it is the next one in the stream; otherwise the bits just
// read are given back. A write pass sends the vector.
bool cReplicatedClass::ReplicateGlobalPosition(__vector4 *pVal, int field)
{
    if (m_iReadWrite == 199)
    {
        if (ReadField(field) == field)
        {
            Fun_Runtime::Vec3 vPos = m_ReadBitStream.ReadGlobalPosition();
            *pVal = vPos.v;
            return true;
        }
        RestoreField();
        return false;
    }
    WriteGlobalPosition(*pVal, field);
    return true;
}
