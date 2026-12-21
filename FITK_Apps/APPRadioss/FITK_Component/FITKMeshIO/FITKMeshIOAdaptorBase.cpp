#include "FITKMeshIOAdaptorBase.h"
#include "FITK_Kernel/FITKAppFramework/FITKMessage.h"
#include "FITK_Interface/FITKInterfaceIO/FITKHDF5FileTool.h"
#include "FITK_Interface/FITKInterfaceModel/FITKAbstractModelComponent.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOIDMap.h"
#include "H5Cpp.h"

namespace Adaptor
{
    FITKMeshIOAdaptorBase::FITKMeshIOAdaptorBase()
    {
        m_tool = nullptr;
        m_group = nullptr;
        m_idmap = nullptr;
        m_listComponent = {};
    }

    FITKMeshIOAdaptorBase::~FITKMeshIOAdaptorBase()
    {
        // 仅避免悬空指针，不释放内存
        m_tool = nullptr;
        m_group = nullptr;
        m_idmap = nullptr;
        m_listComponent.clear();
        QList<Interface::FITKAbstractModelComponent*>().swap(m_listComponent);
    }

    void FITKMeshIOAdaptorBase::setHDF5Tool(IO::FITKHDF5FileTool* tool)
    {
        m_tool = tool;
    }

    IO::FITKHDF5FileTool* FITKMeshIOAdaptorBase::getHDF5Tool()
    {
        return m_tool;
    }

    void FITKMeshIOAdaptorBase::setHDF5Group(H5::Group* group)
    {
        m_group = group;
    }

    H5::Group* FITKMeshIOAdaptorBase::getHDF5Group()
    {
        return m_group;
    }

    void FITKMeshIOAdaptorBase::setFITKMeshIOIDMap(FITKMeshIO::FITKMeshIOIDMap* map)
    {
        m_idmap = map;
    }

    FITKMeshIO::FITKMeshIOIDMap* FITKMeshIOAdaptorBase::getFITKMeshIOIDMap()
    {
        return m_idmap;
    }

    void FITKMeshIOAdaptorBase::setComponentList(const QList<Interface::FITKAbstractModelComponent*>& list)
    {
        m_listComponent = list;
    }

    QList<Interface::FITKAbstractModelComponent*>& FITKMeshIOAdaptorBase::getComponentList()
    {
        return m_listComponent;
    }

    void FITKMeshIOAdaptorBase::NORMAL(const QString& message)
    {
        AppFrame::FITKMessageNormal(message);
    }

    void FITKMeshIOAdaptorBase::WARNING(const QString& message)
    {
        AppFrame::FITKMessageWarning(message);
    }

    bool FITKMeshIOAdaptorBase::ERROR(const QString& message)
    {
        AppFrame::FITKMessageError(message);
        return false;
    }
}
