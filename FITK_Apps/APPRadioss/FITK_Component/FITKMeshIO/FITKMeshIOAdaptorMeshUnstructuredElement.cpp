#include "FITKMeshIOAdaptorMeshUnstructuredElement.h"
#include "FITK_Interface/FITKInterfaceModel/FITKUnstructuredMesh.h"
#include "FITK_Interface/FITKInterfaceModel/FITKModelEnum.h"
#include "FITK_Interface/FITKInterfaceModel/FITKElementVertex.h"
#include "FITK_Interface/FITKInterfaceModel/FITKElementLine.h"
#include "FITK_Interface/FITKInterfaceModel/FITKElementTri.h"
#include "FITK_Interface/FITKInterfaceModel/FITKElementQuad.h"
#include "FITK_Interface/FITKInterfaceModel/FITKElementTet.h"
#include "FITK_Interface/FITKInterfaceModel/FITKElementWedge.h"
#include "FITK_Interface/FITKInterfaceModel/FITKElementHex.h"
#include "FITK_Interface/FITKInterfaceModel/FITKElementPolygon.h"
#include "FITK_Interface/FITKInterfaceIO/FITKHDF5FileTool.h"

namespace Adaptor
{
    bool FITKMeshIOAdaptorMeshUnstructuredElement::adaptR()
    {
        // 获取HDF5辅助工具
        IO::FITKHDF5FileTool* tool = getHDF5Tool();
        if (tool == nullptr) return ERROR(QObject::tr("Failed to get the tool!"));

        // 获取非结构化网格组
        H5::Group* group = getHDF5Group();
        if (group == nullptr) return ERROR(QObject::tr("Failed to get the unstructured mesh element group!"));

        // 写入单元
        bool ok = readElement(tool, group, "Vertex1");
        if (ok) ok &= readElement(tool, group, "Line2");
        if (ok) ok &= readElement(tool, group, "Line3");
        if (ok) ok &= readElement(tool, group, "Tri3");
        if (ok) ok &= readElement(tool, group, "Tri6");
        if (ok) ok &= readElement(tool, group, "Quad4");
        if (ok) ok &= readElement(tool, group, "Quad8");
        if (ok) ok &= readElement(tool, group, "Tet4");
        if (ok) ok &= readElement(tool, group, "Tet10");
        if (ok) ok &= readElement(tool, group, "Wedge6");
        if (ok) ok &= readElement(tool, group, "Wedge15");
        if (ok) ok &= readElement(tool, group, "Hex8");
        if (ok) ok &= readElement(tool, group, "Hex20");
        if (ok) ok &= readElement(tool, group, "Polygon");

        return ok;
    }

    bool FITKMeshIOAdaptorMeshUnstructuredElement::adaptW()
    {
        // 获取非结构化网格单元数据
        Interface::FITKElementList* data = dynamic_cast<Interface::FITKElementList*>(_dataObj);
        if (data == nullptr) return ERROR(QObject::tr("Failed to get the unstructured mesh element data!"));
        
        // 获取HDF5辅助工具
        IO::FITKHDF5FileTool* tool = getHDF5Tool();
        if (tool == nullptr) return ERROR(QObject::tr("Failed to get the tool!"));

        // 获取单元组
        H5::Group* group = getHDF5Group();
        if (group == nullptr) return ERROR(QObject::tr("Failed to get the unstructured mesh element group!"));
        
        // 获取单元数量
        int count = data->getElementCount();
        if (count == 0) return ERROR(QObject::tr("Failed to get the unstructured mesh element count!"));

        // 根据单元类型进行分类
        QList<Interface::FITKAbstractElement*> listVertex1, listLine2, listLine3, listTri3, listTri6, listQuad4, listQuad8, listTet4, listTet10, listWedge6, listWedge15, listHex8, listHex20, listPolygon;
        listVertex1 = listLine2 = listLine3 = listTri3 = listTri6 = listQuad4 = listQuad8 = listTet4 = listTet10 = listWedge6 = listWedge15 = listHex8 = listHex20 = listPolygon = QList<Interface::FITKAbstractElement*>();
        for (int i = 0; i < count; ++i)
        {
            // 获取单元
            Interface::FITKAbstractElement* element = data->getElementAt(i);
            if (element == nullptr) return ERROR(QObject::tr("Invalid element!"));
            
            // 获取单元类型
            Interface::FITKModelEnum::FITKEleType type = element->getEleType();
            if (type == Interface::FITKModelEnum::Vertex1) listVertex1.append(element);
            else if (type == Interface::FITKModelEnum::Line2) listLine2.append(element);
            else if (type == Interface::FITKModelEnum::Line3) listLine3.append(element);
            else if (type == Interface::FITKModelEnum::Tri3) listTri3.append(element);
            else if (type == Interface::FITKModelEnum::Tri6) listTri6.append(element);
            else if (type == Interface::FITKModelEnum::Quad4) listQuad4.append(element);
            else if (type == Interface::FITKModelEnum::Quad8) listQuad8.append(element);
            else if (type == Interface::FITKModelEnum::Tet4) listTet4.append(element);
            else if (type == Interface::FITKModelEnum::Tet10) listTet10.append(element);
            else if (type == Interface::FITKModelEnum::Wedge6) listWedge6.append(element);
            else if (type == Interface::FITKModelEnum::Wedge15) listWedge15.append(element);
            else if (type == Interface::FITKModelEnum::Hex8) listHex8.append(element);
            else if (type == Interface::FITKModelEnum::Hex20) listHex20.append(element);
            else if (type == Interface::FITKModelEnum::Polygon) listPolygon.append(element);
            else return ERROR(QObject::tr("Invalid element type!"));
        }

        // 写入单元
        bool ok = writeElement(tool, group, listVertex1, "Vertex1");
        if (ok) ok &= writeElement(tool, group, listLine2, "Line2");
        if (ok) ok &= writeElement(tool, group, listLine3, "Line3");
        if (ok) ok &= writeElement(tool, group, listTri3, "Tri3");
        if (ok) ok &= writeElement(tool, group, listTri6, "Tri6");
        if (ok) ok &= writeElement(tool, group, listQuad4, "Quad4");
        if (ok) ok &= writeElement(tool, group, listQuad8, "Quad8");
        if (ok) ok &= writeElement(tool, group, listTet4, "Tet4");
        if (ok) ok &= writeElement(tool, group, listTet10, "Tet10");
        if (ok) ok &= writeElement(tool, group, listWedge6, "Wedge6");
        if (ok) ok &= writeElement(tool, group, listWedge15, "Wedge15");
        if (ok) ok &= writeElement(tool, group, listHex8, "Hex8");
        if (ok) ok &= writeElement(tool, group, listHex20, "Hex20");
        if (ok) ok &= writeElement(tool, group, listPolygon, "Polygon");
        
        return ok;
    }

    bool FITKMeshIOAdaptorMeshUnstructuredElement::readElement(IO::FITKHDF5FileTool* tool, H5::Group* group, const QString& type)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || type.isEmpty()) return false;

        // 打开单元子组
        std::tuple<bool, H5::Group> tuple = tool->openGp(*group, type.toLocal8Bit());
        if (!std::get<0>(tuple)) return ERROR(QObject::tr("Failed to open the unstructured mesh element child group!"));
        H5::Group groupChild = std::get<1>(tuple);

        // 读取单元数据
        bool ok = readElementData(tool, &groupChild, type);
        groupChild.close();

        return ok ? true : ERROR(QObject::tr("Failed to read the unstructured mesh element data!"));
    }

    bool FITKMeshIOAdaptorMeshUnstructuredElement::readElementData(IO::FITKHDF5FileTool* tool, H5::Group* group, const QString& type)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || type.isEmpty()) return false;
        
        // 获取单元数量
        int elementCount = -1;
        if (!tool->readGroupint(*group, "Count", &elementCount)) return ERROR(QObject::tr("Failed to read the unstructured mesh element count!"));
        if (elementCount == 0) return true;

        // 获取单元节点数量
        int elementNodeCount = -1;
        if (!tool->readGroupint(*group, "NodeCount", &elementNodeCount)) return ERROR(QObject::tr("Failed to read the unstructured mesh element node count!"));
        if (elementCount == 0) return ERROR(QObject::tr("Invalid element node count!"));

        // 判断是否是线型
        bool isLine = type == "Line2" || type == "Line3";

        // 初始化容器
        std::vector<int> ids = std::vector<int>(), blockids = std::vector<int>(), dirnodeids = std::vector<int>();  // , tags = std::vector<int>(), flags = std::vector<int>()
        ids.reserve(elementCount);
        blockids.reserve(elementCount);
        /*tags.reserve(elementCount);
        flags.reserve(elementCount);*/
        if (isLine) dirnodeids.reserve(elementCount);
        std::vector<std::vector<int>> nodes = std::vector<std::vector<int>>();
        nodes.resize(elementCount);

        // 读取数据
        bool ok = tool->ReadOneDArrayDataSetInt(*group, "ID", ids);
        if (ok) ok &= tool->ReadTwoArrayDataSetInt(*group, "Node", nodes);
        if (ok) ok &= tool->ReadOneDArrayDataSetInt(*group, "BlockID", blockids);
        /*if (ok) ok &= tool->ReadOneDArrayDataSetInt(*group, "Tag", tags);
        if (ok) ok &= tool->ReadOneDArrayDataSetInt(*group, "Flag", flags);*/
        if (ok && isLine) ok &= tool->ReadOneDArrayDataSetInt(*group, "DirectionNodeID", dirnodeids);
        if (!ok) return false;

        // 获取非结构化网格节点
        Interface::FITKElementList* mesh = dynamic_cast<Interface::FITKElementList*>(_dataObj);
        if (mesh == nullptr) return ERROR(QObject::tr("Invalid unstructured mesh data!"));

        for (int i = 0; i < elementCount; ++i)
        {
            Interface::FITKAbstractElement* element = nullptr;
            if (type == "Vertex1") element = new Interface::FITKElementVertex1();
            else if (type == "Line2") element = new Interface::FITKElementLine2();
            else if (type == "Line3") element = new Interface::FITKElementLine3();
            else if (type == "Tri3") element = new Interface::FITKElementTri3();
            else if (type == "Tri6") element = new Interface::FITKElementTri6();
            else if (type == "Quad4") element = new Interface::FITKElementQuad4();
            else if (type == "Quad8") element = new Interface::FITKElementQuad8();
            else if (type == "Tet4") element = new Interface::FITKElementTet4();
            else if (type == "Tet10") element = new Interface::FITKElementTet10();
            else if (type == "Wedge6") element = new Interface::FITKElementWedge6();
            else if (type == "Wedge15") element = new Interface::FITKElementWedge15();
            else if (type == "Hex8") element = new Interface::FITKElementHex8();
            else if (type == "Hex20") element = new Interface::FITKElementHex20();
            else if (type == "Polygon") element = new Interface::FITKElementPolygon();
            else return ERROR(QObject::tr("Invalid unstructured mesh element type!"));
            if (element == nullptr) return ERROR(QObject::tr("Invalid unstructured mesh element!"));
            
            element->setEleID(ids[i]);
            for (int j = 0; j < elementNodeCount; ++j) element->setNodeID(j, nodes[i][j]);
            element->setBlockTag((unsigned int)blockids[i]);
       /*     element->setTag((unsigned int)tags[i]);
            element->setNativeFlag(flags[i] == 1);*/

            if (isLine)
            {
                Interface::FITKAbstractElementLine* elementLine = dynamic_cast<Interface::FITKAbstractElementLine*>(element);
                if (elementLine == nullptr) return ERROR(QObject::tr("Invalid unstructured mesh line element!"));
                elementLine->setDirectionNodeID(dirnodeids[i]);
            }

            mesh->appendElement(element);
        }

        return true;
    }

    bool FITKMeshIOAdaptorMeshUnstructuredElement::writeElement(IO::FITKHDF5FileTool* tool, H5::Group* group, const QList<Interface::FITKAbstractElement*>& list, const QString& type)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || type.isEmpty()) return false;

        // 创建单元类型组
        std::tuple<bool, H5::Group> tuple = tool->createGp(*group, type);
        if (!std::get<0>(tuple)) return ERROR(QObject::tr("Failed to create the unstructured mesh %1 element group!").arg(type));
        H5::Group groupElement = std::get<1>(tuple);

        // 写入单元数据
        bool ok = writeElementData(tool, &groupElement, list, type);
        groupElement.close();

        return ok ? true : ERROR(QObject::tr("Failed to write down the unstructured mesh %1 element data!").arg(type));
    }

    bool FITKMeshIOAdaptorMeshUnstructuredElement::writeElementData(IO::FITKHDF5FileTool* tool, H5::Group* group, const QList<Interface::FITKAbstractElement*>& list, const QString& type)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || type.isEmpty()) return false;

        // 获取单元数量
        int count = list.size();
        if (!tool->writeGroupAttrInt(*group, "Count", count)) return ERROR(QObject::tr("Failed to create the unstructured mesh %1 element attribute!").arg(type));
        if (count == 0) return true;

        // 获取单元节点数量
        int countNode = list[0]->getNodeCount();
        if (countNode < 1) return ERROR(QObject::tr("Failed to get the unstructured mesh %1 element node count!").arg(type));
        if (!tool->writeGroupAttrInt(*group, "NodeCount", countNode)) return ERROR(QObject::tr("Failed to create the unstructured mesh %1 element attribute!").arg(type));

        // 初始化容器
        bool isLine = type == "Line2" || type == "Line3", ok = true;
        std::vector<int> ids = {}, blockids = {}, dirnodeids = {};  // , tags = {}, flags = {}
        ids.reserve(count);
        blockids.reserve(count);
      /*  tags.reserve(count);
        flags.reserve(count);*/
        if (isLine) dirnodeids.reserve(count);
        std::vector<std::vector<int>> nodes = {};
        nodes.resize(count);
        for (std::vector<int> node : nodes) node.reserve(countNode);

        // 遍历单元
        for (int i = 0; i < count; i++)
        {
            Interface::FITKAbstractElement* element = list.at(i);
            if (element == nullptr) return ERROR(QObject::tr("Failed to get the unstructured mesh %1 element data!").arg(type));

            ids.push_back(element->getEleID());
            for (int j = 0; j < countNode; j++) nodes[i].push_back(element->getNodeID(j));
            blockids.push_back((int)element->getBlockTag());
    /*        tags.push_back((int)element->getTag());
            flags.push_back(element->getNativeFlag() ? 1 : 0);*/

            if (!isLine) continue;

            Interface::FITKAbstractElementLine* elementLine = dynamic_cast<Interface::FITKAbstractElementLine*>(element);
            if (elementLine == nullptr) return ERROR(QObject::tr("Failed to get the unstructured mesh %1 element data!").arg(type));
            dirnodeids.push_back((int)elementLine->getDirectionNodeID());
        }

        // 创建HDF5数据集
        if (ok) ok &= tool->CreateOneDarrayDataSetInt(*group, "ID", ids);
        if (ok) ok &= tool->CreateTwoArrayDataSetInt(*group, "Node", nodes);
        if (ok) ok &= tool->CreateOneDarrayDataSetInt(*group, "BlockID", blockids);
        //if (ok) ok &= tool->CreateOneDarrayDataSetInt(*group, "Tag", tags);
        //if (ok) ok &= tool->CreateOneDarrayDataSetInt(*group, "Flag", flags);
        if (ok && isLine) ok &= tool->CreateOneDarrayDataSetInt(*group, "DirectionNodeID", dirnodeids);

        return ok ? true : ERROR(QObject::tr("Failed to create the unstructured mesh %1 element dataset!").arg(type));
    }
}