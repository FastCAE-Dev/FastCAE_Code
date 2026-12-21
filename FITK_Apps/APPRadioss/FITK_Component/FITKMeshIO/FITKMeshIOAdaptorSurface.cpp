#include "FITKMeshIOAdaptorSurface.h"
#include "FITK_Interface/FITKInterfaceModel/FITKComponentManager.h"
#include "FITK_Interface/FITKInterfaceModel/FITKAbstractModel.h"
#include "FITK_Interface/FITKInterfaceModel/FITKMeshSurfaceNode.h"
#include "FITK_Interface/FITKInterfaceModel/FITKMeshSurfaceElement.h"
#include "FITK_Interface/FITKInterfaceIO/FITKHDF5FileTool.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOIDMap.h"
#include <QColor>

namespace Adaptor
{
    bool FITKMeshIOAdaptorSurface::adaptR()
    {
        // 获取工具
        IO::FITKHDF5FileTool* tool = getHDF5Tool();
        if (tool == nullptr) return ERROR(QObject::tr("Failed to get the tool!"));

        // 获取组
        H5::Group* group = getHDF5Group();
        if (group == nullptr) return ERROR(QObject::tr("Failed to get the surface group!"));

        // 获取FITKMeshIO组件ID映射表
        FITKMeshIO::FITKMeshIOIDMap* map = getFITKMeshIOIDMap();
        if (map == nullptr) return ERROR(QObject::tr("Failed to get the component id map!"));

        QList<Interface::FITKAbstractModelComponent*> list = {};
        
        // Node Surface 节点表面
        std::tuple<bool, H5::Group> tupleNodeSurface = tool->openGp(*group, "NodeSurface");
        if (!std::get<0>(tupleNodeSurface)) return ERROR(QObject::tr("Failed to open the node surface group!"));
        H5::Group groupNodeSurface = std::get<1>(tupleNodeSurface);
        bool ok = readNodeSurface(tool, &groupNodeSurface, map);
        groupNodeSurface.close();
        if (!ok) return ERROR(QObject::tr("Failed to read the node surface!"));
        list.append(getComponentList());

        // Element Surface 单元表面
        std::tuple<bool, H5::Group> tupleElementSurface = tool->openGp(*group, "ElementSurface");
        if (!std::get<0>(tupleElementSurface)) return ERROR(QObject::tr("Failed to open the element surface group!"));
        H5::Group groupElementSurface = std::get<1>(tupleElementSurface);
        ok = readElementSurface(tool, &groupElementSurface, map);
        groupElementSurface.close();
        if (!ok) return ERROR(QObject::tr("Failed to read the element surface!"));
        list.append(getComponentList());

        setComponentList(list);

        return ok;
    }

    bool FITKMeshIOAdaptorSurface::adaptW()
    {
        // 获取工具
        IO::FITKHDF5FileTool* tool = getHDF5Tool();
        if (tool == nullptr) return ERROR(QObject::tr("Failed to get the tool!"));

        // 获取组
        H5::Group* group = getHDF5Group();
        if (group == nullptr) return ERROR(QObject::tr("Failed to get the surface group!"));

        // 根据类型获取表面
        QList<Interface::FITKAbstractModelComponent*> list = getComponentList();
        QList<Interface::FITKMeshSurfaceNode*> listNode = {};
        QList<Interface::FITKMeshSurfaceElement*> listElement = {};
        for (Interface::FITKAbstractModelComponent* component : list)
        {
            Interface::FITKMeshSurfaceNode* surfaceNode = dynamic_cast<Interface::FITKMeshSurfaceNode*>(component);
            if (surfaceNode != nullptr)
            {
                listNode.append(surfaceNode);
                continue;
            }

            Interface::FITKMeshSurfaceElement* surfaceElement = dynamic_cast<Interface::FITKMeshSurfaceElement*>(component);
            if (surfaceElement != nullptr) listElement.append(surfaceElement);
        }
        
        // Node Surface 节点表面
        std::tuple<bool, H5::Group> tupleNodeSurface = tool->createGp(*group, "NodeSurface");
        if (!std::get<0>(tupleNodeSurface)) return ERROR(QObject::tr("Failed to create the node surface group!"));
        H5::Group groupNodeSurface = std::get<1>(tupleNodeSurface);
        bool ok = writeNodeSurface(tool, &groupNodeSurface, listNode);
        groupNodeSurface.close();
        if (!ok) return ERROR(QObject::tr("Failed to write down the node surface!"));

        // Element Surface 单元表面
        std::tuple<bool, H5::Group> tupleElementSurface = tool->createGp(*group, "ElementSurface");
        if (!std::get<0>(tupleElementSurface)) return ERROR(QObject::tr("Failed to create the element surface group!"));
        H5::Group groupElementSurface = std::get<1>(tupleElementSurface);
        ok = writeElementSurface(tool, &groupElementSurface, listElement);
        groupElementSurface.close();
        if (!ok) return ERROR(QObject::tr("Failed to write down the element surface!"));

        return ok;
    }

    bool FITKMeshIOAdaptorSurface::readNodeSurface(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || map == nullptr) return false;

        // 节点表面数量
        int count = 0;
        if (!tool->readGroupint(*group, "Count", &count)) return ERROR(QObject::tr("Failed to get the node surface group attribute!"));

        QList<Interface::FITKAbstractModelComponent*> list = {};

        // 遍历节点表面
        for (int i = 0; i < count; i++)
        {
            // NodeSurface_%1
            std::tuple<bool, H5::Group> tupleNodeChild = tool->openGp(*group, QString("NodeSurface_%1").arg(i).toLocal8Bit());
            if (!std::get<0>(tupleNodeChild)) return ERROR(QObject::tr("Failed to open the node surface child group!"));
            H5::Group groupNodeChild = std::get<1>(tupleNodeChild);

            // 创建节点表面
            Interface::FITKMeshSurfaceNode* surface = new Interface::FITKMeshSurfaceNode();
            if (surface == nullptr) return ERROR(QObject::tr("Failed to create the node surface!"));

            // 读取节点表面数据
            bool ok = readNodeSurfaceData(tool, &groupNodeChild, map, surface);
            groupNodeChild.close();
            if (!ok) return ERROR(QObject::tr("Failed to read the node surface data!"));
            list.append(surface);
        }

        setComponentList(list);

        return true;
    }

    bool FITKMeshIOAdaptorSurface::readNodeSurfaceData(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map, Interface::FITKMeshSurfaceNode* surface)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || map == nullptr || surface == nullptr) return false;

        // 初始化读取状态
        bool ok = true;

        // 读取属性
        std::string name = std::string();
        bool isEnable = true, isInternal = true;
        int id = -1, idAbsModel = -1, countSet = 0;
        if (ok) ok &= tool->readGroupint(*group, "ID", &id);
        if (ok) ok &= tool->readGroupStr(*group, "Name", name);
        if (ok) ok &= tool->readGroupBool(*group, "isEnable", &isEnable);
        if (ok) ok &= tool->readGroupBool(*group, "isInternal", &isInternal);
        if (ok) ok &= tool->readGroupint(*group, "AbsModelID", &idAbsModel);
        if (ok) ok &= tool->readGroupint(*group, "SetCount", &countSet);
        
        // 读取数据集
        std::vector<int> colors = {}, idModel = {}, idSet = {};
        std::vector<double> values = {};
        colors.reserve(4);
        idModel.reserve(countSet);
        idSet.reserve(countSet);
        values.reserve(countSet);
        if (ok) ok &= tool->ReadOneDArrayDataSetInt(*group, "Color", colors);
        if (ok) ok &= tool->ReadOneDArrayDataSetInt(*group, "ModelID", idModel);
        if (ok) ok &= tool->ReadOneDArrayDataSetInt(*group, "SetID", idSet);
        if (ok) ok &= tool->ReadOneDArrayDataSetDouble(*group, "Value", values);

        // 检查数据
        if (!ok) return ok;

        // 设置数据
        surface->setDataObjectName(QString::fromStdString(name));
        surface->enable(isEnable);
        surface->isInternal(isInternal);
        surface->setModel(map->getNewMeshID(idAbsModel));
        surface->setColor(QColor(colors[0], colors[1], colors[2], colors[3]));
        for (int i = 0; i < countSet; i++) surface->addMeshSet(map->getNewMeshID(idModel[i]), map->getNewSetID(idSet[i]), values[i]);

        return ok;
    }

    bool FITKMeshIOAdaptorSurface::readElementSurface(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || map == nullptr) return false;

        // 单元表面数量
        int count = 0;
        if (!tool->readGroupint(*group, "Count", &count)) return ERROR(QObject::tr("Failed to get the element surface group attribute!"));

        QList<Interface::FITKAbstractModelComponent*> list = {};

        // 遍历单元表面
        for (int i = 0; i < count; i++)
        {
            // ElementSurface_%1
            std::tuple<bool, H5::Group> tupleElementChild = tool->openGp(*group, QString("ElementSurface_%1").arg(i).toLocal8Bit());
            if (!std::get<0>(tupleElementChild)) return ERROR(QObject::tr("Failed to open the element surface child group!"));
            H5::Group groupElementChild = std::get<1>(tupleElementChild);

            // 创建单元表面
            Interface::FITKMeshSurfaceElement* surface = new Interface::FITKMeshSurfaceElement();
            if (surface == nullptr) return ERROR(QObject::tr("Failed to create the node surface!"));

            // 读取节点表面数据
            bool ok = readElementSurfaceData(tool, &groupElementChild, map, surface);
            groupElementChild.close();
            if (!ok) return ERROR(QObject::tr("Failed to read the element surface data!"));
            list.append(surface);
        }

        setComponentList(list);

        return true;
    }

    bool FITKMeshIOAdaptorSurface::readElementSurfaceData(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map, Interface::FITKMeshSurfaceElement* surface)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || map == nullptr || surface == nullptr) return false;

        // 初始化读取状态
        bool ok = true;

        // 读取属性
        std::string name = std::string();
        bool isEnable = true, isInternal = true;
        int id = -1, idAbsModel = -1, countSet = 0;
        if (ok) ok &= tool->readGroupint(*group, "ID", &id);
        if (ok) ok &= tool->readGroupStr(*group, "Name", name);
        if (ok) ok &= tool->readGroupBool(*group, "isEnable", &isEnable);
        if (ok) ok &= tool->readGroupBool(*group, "isInternal", &isInternal);
        if (ok) ok &= tool->readGroupint(*group, "AbsModelID", &idAbsModel);
        if (ok) ok &= tool->readGroupint(*group, "SetCount", &countSet);

        // 读取数据集
        std::vector<int> colors = {}, idModel = {}, idSet = {}, indexs = {};
        colors.reserve(4);
        idModel.reserve(countSet);
        idSet.reserve(countSet);
        indexs.reserve(countSet);
        if (ok) ok &= tool->ReadOneDArrayDataSetInt(*group, "Color", colors);
        if (ok) ok &= tool->ReadOneDArrayDataSetInt(*group, "ModelID", idModel);
        if (ok) ok &= tool->ReadOneDArrayDataSetInt(*group, "SetID", idSet);
        if (ok) ok &= tool->ReadOneDArrayDataSetInt(*group, "SurfaceIndex", indexs);

        // 检查数据
        if (!ok) return ok;

        // 设置数据
        surface->setDataObjectName(QString::fromStdString(name));
        surface->enable(isEnable);
        surface->isInternal(isInternal);
        surface->setModel(map->getNewMeshID(idAbsModel));
        surface->setColor(QColor(colors[0], colors[1], colors[2], colors[3]));
        for (int i = 0; i < countSet; i++) surface->addMeshSet(map->getNewMeshID(idModel[i]), map->getNewSetID(idSet[i]), indexs[i]);

        return ok;
    }

    bool FITKMeshIOAdaptorSurface::writeNodeSurface(IO::FITKHDF5FileTool* tool, H5::Group* group, const QList<Interface::FITKMeshSurfaceNode*>& list)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr) return false;
        
        // 节点表面数量
        int count = list.size();
        if (!tool->writeGroupAttrInt(*group, "Count", count)) return ERROR(QObject::tr("Failed to create the node surface group attribute!"));
        
        // 遍历节点表面
        for (int i = 0; i < count; i++)
        {
            // NodeSurface_%1
            std::tuple<bool, H5::Group> tupleChild = tool->createGp(*group, QString("NodeSurface_%1").arg(i));
            if (!std::get<0>(tupleChild)) return ERROR(QObject::tr("Failed to create the node surface child group!"));
            H5::Group groupChild = std::get<1>(tupleChild);

            // 写入节点表面数据
            bool ok = writeNodeSurfaceData(tool, &groupChild, list[i]);
            groupChild.close();
            if (!ok) return ERROR(QObject::tr("Failed to write down the node surface data!"));
        }

        return true;
    }

    bool FITKMeshIOAdaptorSurface::writeNodeSurfaceData(IO::FITKHDF5FileTool* tool, H5::Group* group, Interface::FITKMeshSurfaceNode* surface)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || surface == nullptr) return false;

        // 初始化写入状态
        bool ok = true;

        // 写入属性
        if (ok) ok &= tool->writeGroupAttrInt(*group, "ID", surface->getDataObjectID());
        if (ok) ok &= tool->writeGroupAttrStr(*group, "Name", surface->getDataObjectName().toStdString());
        if (ok) ok &= tool->writeGroupAttrBool(*group, "isEnable", surface->isEnable());
        if (ok) ok &= tool->writeGroupAttrBool(*group, "isInternal", surface->isInternal());
        if (ok) ok &= tool->writeGroupAttrInt(*group, "AbsModelID", surface->getAbsModelID());
        int countSet = surface->getSetCount();
        if (ok) ok &= tool->writeGroupAttrInt(*group, "SetCount", countSet);
        
        // 写入数据集
        QColor color = surface->getColor();
        std::vector<int> colors = { color.red(), color.green(), color.blue(), color.alpha() };
        if (ok) ok &= tool->CreateOneDarrayDataSetInt(*group, "Color", colors);
        std::vector<int> idModel = {}, idSet = {};
        idModel.reserve(countSet);
        idSet.reserve(countSet);
        std::vector<double> values = {};
        values.reserve(countSet);
        for (int i = 0; i < countSet; i++)
        {
            Interface::FITKAbstractModel* model = surface->getModelAt(i);
            if (model == nullptr) return false;

            idModel.push_back(model->getDataObjectID());
            idSet.push_back(surface->getSetIDAt(i));
            values.push_back(surface->getValueAt(i));
        }
        if (ok) ok &= tool->CreateOneDarrayDataSetInt(*group, "ModelID", idModel);
        if (ok) ok &= tool->CreateOneDarrayDataSetInt(*group, "SetID", idSet);
        if (ok) ok &= tool->CreateOneDarrayDataSetDouble(*group, "Value", values);

        return ok;
    }

    bool FITKMeshIOAdaptorSurface::writeElementSurface(IO::FITKHDF5FileTool* tool, H5::Group* group, const QList<Interface::FITKMeshSurfaceElement*>& list)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr) return false;

        // 单元表面数量
        int count = list.size();
        if (!tool->writeGroupAttrInt(*group, "Count", count)) return ERROR(QObject::tr("Failed to create the element surface group attribute!"));
        
        // 遍历单元表面
        for (int i = 0; i < count; i++)
        {
            // ElementSurface_%1
            std::tuple<bool, H5::Group> tupleChild = tool->createGp(*group, QString("ElementSurface_%1").arg(i));
            if (!std::get<0>(tupleChild)) return ERROR(QObject::tr("Failed to create the element surface child group!"));
            H5::Group groupChild = std::get<1>(tupleChild);

            // 写入单元表面数据
            bool ok = writeElementSurfaceData(tool, &groupChild, list[i]);
            groupChild.close();
            if (!ok) return ERROR(QObject::tr("Failed to write down the element surface data!"));
        }

        return true;
    }

    bool FITKMeshIOAdaptorSurface::writeElementSurfaceData(IO::FITKHDF5FileTool* tool, H5::Group* group, Interface::FITKMeshSurfaceElement* surface)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || surface == nullptr) return false;

        // 初始化写入状态
        bool ok = true;

        // 写入属性
        int countSet = surface->getSetCount();
        
        if (ok) ok &= tool->writeGroupAttrInt(*group, "ID", surface->getDataObjectID());
        if (ok) ok &= tool->writeGroupAttrStr(*group, "Name", surface->getDataObjectName().toStdString());
        if (ok) ok &= tool->writeGroupAttrBool(*group, "isEnable", surface->isEnable());
        if (ok) ok &= tool->writeGroupAttrBool(*group, "isInternal", surface->isInternal());
        if (ok) ok &= tool->writeGroupAttrInt(*group, "AbsModelID", surface->getAbsModelID());
        if (ok) ok &= tool->writeGroupAttrInt(*group, "SetCount", countSet);

        // 写入数据集
        QColor color = surface->getColor();
        std::vector<int> colors = { color.red(), color.green(), color.blue(), color.alpha() };
        if (ok) ok &= tool->CreateOneDarrayDataSetInt(*group, "Color", colors);
        std::vector<int> idModel = {}, idSet = {}, indexs = {};
        idModel.reserve(countSet);
        idSet.reserve(countSet);
        indexs.reserve(countSet);
        for (int i = 0; i < countSet; i++)
        {
            Interface::FITKAbstractModel* model = surface->getModelAt(i);
            if (model == nullptr) return false;

            idModel.push_back(model->getDataObjectID());
            idSet.push_back(surface->getSetIDAt(i));
            indexs.push_back(surface->getSurfaceIndexAt(i));
        }
        if (ok) ok &= tool->CreateOneDarrayDataSetInt(*group, "ModelID", idModel);
        if (ok) ok &= tool->CreateOneDarrayDataSetInt(*group, "SetID", idSet);
        if (ok) ok &= tool->CreateOneDarrayDataSetInt(*group, "SurfaceIndex", indexs);

        return ok;
    }
}