#include "FITKMeshIOIDMap.h"

namespace FITKMeshIO
{
    FITKMeshIOIDMap::FITKMeshIOIDMap()
    {
        m_hashMesh = {};
        m_hashMesh.reserve(20000000);
        m_hashSet = {};
        m_hashSet.reserve(20000000);
    }

    FITKMeshIOIDMap::~FITKMeshIOIDMap()
    {
        m_hashMesh.clear();
        QHash<int, int>().swap(m_hashMesh);
        m_hashSet.clear();
        QHash<int, int>().swap(m_hashSet);
    }

    void FITKMeshIOIDMap::addMeshID(int idOld, int idNew)
    {
        if (m_hashMesh.contains(idOld)) m_hashMesh[idOld] = idNew;
        else m_hashMesh.insert(idOld, idNew);
    }

    int FITKMeshIOIDMap::getNewMeshID(int idOld)
    {
        if (!m_hashMesh.contains(idOld)) return -1;
        return m_hashMesh[idOld];
    }

    void FITKMeshIOIDMap::addSetID(int idOld, int idNew)
    {
        if (m_hashSet.contains(idOld)) m_hashSet[idOld] = idNew;
        else m_hashSet.insert(idOld, idNew);
    }

    int FITKMeshIOIDMap::getNewSetID(int idOld)
    {
        if (!m_hashSet.contains(idOld)) return -1;
        return m_hashSet[idOld];
    }
}
