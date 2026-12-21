#include "FITKMeshIOAdaptorMeshUnstructured.h"
#include "FITK_Interface/FITKInterfaceModel/FITKUnstructuredMesh.h"
#include "FITK_Interface/FITKInterfaceIO/FITKHDF5FileTool.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOIDMap.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOAdaptorMeshUnstructuredNode.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOAdaptorMeshUnstructuredElement.h"

namespace Adaptor
{
    bool FITKMeshIOAdaptorMeshUnstructured::adaptR()
    {
        // 获取HDF5辅助工具
        IO::FITKHDF5FileTool* tool = getHDF5Tool();
        if (tool == nullptr) return ERROR(QObject::tr("Failed to get the tool!"));

        // 获取非结构化网格子组
        H5::Group* group = getHDF5Group();
        if (group == nullptr) return ERROR(QObject::tr("Failed to get the unstructured mesh child group!"));

        // 获取组件数据结构
        FITKMeshIO::FITKMeshIOIDMap* data = getFITKMeshIOIDMap();
        if (data == nullptr) return ERROR(QObject::tr("Failed to get the component data!"));

        return readUnstructuredMeshInfo(tool, group, data) && readUnstructuredMeshNode(tool, group) && readUnstructuredMeshElement(tool, group);
    }

    bool FITKMeshIOAdaptorMeshUnstructured::adaptW()
    {
        // 获取HDF5辅助工具
        IO::FITKHDF5FileTool* tool = getHDF5Tool();
        if (tool == nullptr) return ERROR(QObject::tr("Failed to get the tool!"));

        // 获取非结构化网格子组
        H5::Group* group = getHDF5Group();
        if (group == nullptr) return ERROR(QObject::tr("Failed to get the unstructured mesh child group!"));

        return writeUnstructuredMeshInfo(tool, group) && writeUnstructuredMeshNode(tool, group) && writeUnstructuredMeshElement(tool, group);
    }
    
    bool FITKMeshIOAdaptorMeshUnstructured::readUnstructuredMeshInfo(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || map == nullptr) return false;

        // 获取非结构化网格
        Interface::FITKUnstructuredMesh* mesh = dynamic_cast<Interface::FITKUnstructuredMesh*>(_dataObj);
        if (mesh == nullptr) return ERROR(QObject::tr("Invalid unstructured mesh data!"));

        // 读取信息
        std::string name = std::string();
        bool ok = tool->readGroupStr(*group, "DataObjectName", name);
        if (ok) mesh->setDataObjectName(QString::fromStdString(name));
        bool isEnable = true;
        ok &= tool->readGroupBool(*group, "Enable", &isEnable);
        if (ok) mesh->enable(isEnable);
        int id = -1;
        ok &= tool->readGroupint(*group, "DataObjectID", &id);
        if (ok) map->addMeshID(id, mesh->getDataObjectID());

        return ok ? true : ERROR(QObject::tr("Read the unstructured mesh info failed!"));
    }

    bool FITKMeshIOAdaptorMeshUnstructured::readUnstructuredMeshNode(IO::FITKHDF5FileTool* tool, H5::Group* group)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr) return false;

        // 打开非结构化网格子组节点组
        std::tuple<bool, H5::Group> tuple = tool->openGp(*group, "Node");
        if (!std::get<0>(tuple)) return ERROR(QObject::tr("Failed to open the unstructured mesh node group!"));
        H5::Group groupNode = std::get<1>(tuple);

        // 创建节点适配器，并读取数据
        FITKMeshIOAdaptorMeshUnstructuredNode* adaptor = new FITKMeshIOAdaptorMeshUnstructuredNode();
        if (adaptor == nullptr)
        {
            groupNode.close();
            return ERROR(QObject::tr("Failed to create the unstructured mesh node adaptor!"));
        }
        adaptor->setDataObject(_dataObj);
        adaptor->setHDF5Tool(tool);
        adaptor->setHDF5Group(&groupNode);
        bool ok = adaptor->adaptR();
        groupNode.close();
        if (adaptor != nullptr) delete adaptor;
        adaptor = nullptr;

        return ok ? true : ERROR(QObject::tr("Failed to read the unstructured mesh node data!"));
    }

    bool FITKMeshIOAdaptorMeshUnstructured::readUnstructuredMeshElement(IO::FITKHDF5FileTool* tool, H5::Group* group)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr) return false;

        // 打开非结构化网格子组单元组
        std::tuple<bool, H5::Group> tuple = tool->openGp(*group, "Element");
        if (!std::get<0>(tuple)) return ERROR(QObject::tr("Failed to open the unstructured mesh element group!"));
        H5::Group groupElement = std::get<1>(tuple);

        // 创建单元适配器，并读取数据
        FITKMeshIOAdaptorMeshUnstructuredElement* adaptor = new FITKMeshIOAdaptorMeshUnstructuredElement();
        if (adaptor == nullptr)
        {
            groupElement.close();
            return ERROR(QObject::tr("Failed to create the unstructured mesh element adaptor!"));
        }
        adaptor->setDataObject(_dataObj);
        adaptor->setHDF5Tool(tool);
        adaptor->setHDF5Group(&groupElement);
        bool ok = adaptor->adaptR();
        groupElement.close();
        if (adaptor != nullptr) delete adaptor;
        adaptor = nullptr;

        return ok ? true : ERROR(QObject::tr("Failed to read the unstructured mesh element data!"));
    }

    bool FITKMeshIOAdaptorMeshUnstructured::writeUnstructuredMeshInfo(IO::FITKHDF5FileTool* tool, H5::Group* group)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr) return false;

        // 获取非结构化网格
        Interface::FITKUnstructuredMesh* mesh = dynamic_cast<Interface::FITKUnstructuredMesh*>(_dataObj);
        if (mesh == nullptr) return ERROR(QObject::tr("Failed to get the unstructured mesh data!"));

        // 写入信息
        bool ok = tool->writeGroupAttrStr(*group, "DataObjectName", mesh->getDataObjectName().toStdString());
        ok &= tool->writeGroupAttrInt(*group, "DataObjectID", mesh->getDataObjectID());
        ok &= tool->writeGroupAttrBool(*group, "Enable", mesh->isEnable());

        return ok ? true : ERROR(QObject::tr("Filed to write down the unstructured mesh information!"));
    }

    bool FITKMeshIOAdaptorMeshUnstructured::writeUnstructuredMeshNode(IO::FITKHDF5FileTool* tool, H5::Group* group)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr) return false;
        
        // 创建节点组
        std::tuple<bool, H5::Group> tuple = tool->createGp(*group, "Node");
        if (!std::get<0>(tuple)) return ERROR(QObject::tr("Failed to create the node group!"));
        H5::Group groupNode = std::get<1>(tuple);

        // 创建非结构化网格节点适配器，并写入数据
        FITKMeshIOAdaptorMeshUnstructuredNode* adaptor = new FITKMeshIOAdaptorMeshUnstructuredNode();
        if (adaptor == nullptr)
        {
            groupNode.close();
            return ERROR(QObject::tr("Failed to create the unstructured mesh node adaptor!"));
        }

        adaptor->setDataObject(_dataObj);
        adaptor->setHDF5Tool(tool);
        adaptor->setHDF5Group(&groupNode);
        
        bool ok = adaptor->adaptW();
        
        groupNode.close();
        delete adaptor;
        adaptor = nullptr;

        return ok ? true : ERROR(QObject::tr("Failed to write down the unstructured mesh node data!"));
    }

    bool FITKMeshIOAdaptorMeshUnstructured::writeUnstructuredMeshElement(IO::FITKHDF5FileTool* tool, H5::Group* group)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr) return false;

        // 创建单元组
        std::tuple<bool, H5::Group> tuple = tool->createGp(*group, "Element");
        if (!std::get<0>(tuple)) return ERROR(QObject::tr("Failed to create the element group!"));
        H5::Group groupElement = std::get<1>(tuple);

        // 创建非结构化网格单元适配器，并写入数据
        FITKMeshIOAdaptorMeshUnstructuredElement* adaptor = new FITKMeshIOAdaptorMeshUnstructuredElement();
        if (adaptor == nullptr)
        {
            groupElement.close();
            return ERROR(QObject::tr("Failed to create the unstructured mesh element adaptor!"));
        }
        
        adaptor->setDataObject(_dataObj);
        adaptor->setHDF5Tool(tool);
        adaptor->setHDF5Group(&groupElement);

        bool ok = adaptor->adaptW();

        groupElement.close();
        delete adaptor;
        adaptor = nullptr;

        return ok ? true : ERROR(QObject::tr("Failed to write down the unstructured mesh element data!"));
    }
}
