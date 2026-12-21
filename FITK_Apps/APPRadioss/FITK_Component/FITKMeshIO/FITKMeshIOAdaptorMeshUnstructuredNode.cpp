#include "FITKMeshIOAdaptorMeshUnstructuredNode.h"
#include "FITK_Kernel/FITKCore/FITKVec3D.h"
#include "FITK_Interface/FITKInterfaceModel/FITKUnstructuredMesh.h"
#include "FITK_Interface/FITKInterfaceIO/FITKHDF5FileTool.h"

namespace Adaptor
{
    bool FITKMeshIOAdaptorMeshUnstructuredNode::adaptR()
    {
        // 获取非结构化网格节点
        Interface::FITKNodeList* mesh = dynamic_cast<Interface::FITKNodeList*>(_dataObj);
        if (mesh == nullptr) return ERROR(QObject::tr("Invalid unstructured mesh node data!"));

        // 获取HDF5辅助工具
        IO::FITKHDF5FileTool* tool = getHDF5Tool();
        if (tool == nullptr) return ERROR(QObject::tr("Failed to get the tool!"));

        // 获取非结构化网格子组单元组
        H5::Group* group = getHDF5Group();
        if (group == nullptr) return ERROR(QObject::tr("Failed to get the unstructured mesh node group!"));

        // 获取节点数量
        int count = -1;
        bool ok = tool->readGroupint(*group, "Count", &count);
        if (!ok || count < 1) return ERROR(QObject::tr("Invalid node count!"));

        // 初始化容器
        std::vector<double> coordxs = std::vector<double>(), coordys = std::vector<double>(), coordzs = std::vector<double>();
        coordxs.reserve(count);
        coordys.reserve(count);
        coordzs.reserve(count);
        std::vector<int> ids = std::vector<int>();  // , tags = std::vector<int>(), flags = std::vector<int>()
        ids.reserve(count);
        //tags.reserve(count);
        //flags.reserve(count);

        // 读取数据
        if (ok) ok &= tool->ReadOneDArrayDataSetInt(*group, "ID", ids);
        if (ok) ok &= tool->ReadOneDArrayDataSetDouble(*group, "CoordX", coordxs);
        if (ok) ok &= tool->ReadOneDArrayDataSetDouble(*group, "CoordY", coordys);
        if (ok) ok &= tool->ReadOneDArrayDataSetDouble(*group, "CoordZ", coordzs);
    /*    if (ok) ok &= tool->ReadOneDArrayDataSetInt(*group, "Tag", tags);
        if (ok) ok &= tool->ReadOneDArrayDataSetInt(*group, "Flag", flags);*/
        if (!ok) return ERROR(QObject::tr("Failed to read the unstructured mesh node data!"));

        // 遍历节点，存储节点信息
        for (int i = 0; i < count; i++)
        {
            // 创建节点
            Core::FITKNode* node = new Core::FITKNode();
            if (node == nullptr) return ERROR(QObject::tr("Failed to create the node data!"));
            
            node->setNodeID(ids[i]);
            node->setCoor(coordxs[i], coordys[i], coordzs[i]);
      /*      node->setTag((unsigned int)tags[i]);
            node->setNativeFlag(flags[i] == 1);*/
            mesh->addNode(node);
        }

        return ok;
    }

    bool FITKMeshIOAdaptorMeshUnstructuredNode::adaptW()
    {
        // 获取非结构化网格节点数据
        Interface::FITKNodeList* data = dynamic_cast<Interface::FITKNodeList*>(_dataObj);
        if (data == nullptr) return ERROR(QObject::tr("Failed to get the unstructured mesh node data!"));
        
        // 获取HDF5辅助工具
        IO::FITKHDF5FileTool* tool = getHDF5Tool();
        if (tool == nullptr) return ERROR(QObject::tr("Failed to get the tool!"));

        // 获取节点组
        H5::Group* group = getHDF5Group();
        if (group == nullptr) return ERROR(QObject::tr("Failed to get the unstructured mesh node group!"));

        // 获取节点数量
        int count = data->getNodeCount();
        if (count <= 0) return ERROR(QObject::tr("Failed to get the unstructured mesh node count!"));

        // 初始化容器
        std::vector<double> coordxs, coordys, coordzs;
        coordxs.reserve(count);
        coordys.reserve(count);
        coordzs.reserve(count);
        std::vector<int> ids;  // , tags, flags
        ids.reserve(count);
        //tags.reserve(count);
        //flags.reserve(count);
        
        // 遍历节点，获取节点信息
        for (int i = 0; i < count; i++)
        {
            // 获取节点
            Core::FITKNode* node = data->getNodeAt(i);
            if (node == nullptr) return ERROR(QObject::tr("Invalid node data!"));

            ids.push_back(node->getNodeID());
            double coord[3] = { 0.0, 0.0, 0.0 };
            node->getCoor(coord);
            coordxs.push_back(coord[0]);
            coordys.push_back(coord[1]);
            coordzs.push_back(coord[2]);
            //tags.push_back((int)node->getTag());
            //flags.push_back(node->getNativeFlag() ? 1 : 0);
        }

        // 写入数据
        bool ok = tool->createAttribute(*group, "Count", count);
        ok &= tool->CreateOneDarrayDataSetInt(*group, "ID", ids);
        ok &= tool->CreateOneDarrayDataSetDouble(*group, "CoordX", coordxs);
        ok &= tool->CreateOneDarrayDataSetDouble(*group, "CoordY", coordys);
        ok &= tool->CreateOneDarrayDataSetDouble(*group, "CoordZ", coordzs);
        //ok &= tool->CreateOneDarrayDataSetInt(*group, "Tag", tags);
        //ok &= tool->CreateOneDarrayDataSetInt(*group, "Flag", flags);

        return ok;
    }
}
