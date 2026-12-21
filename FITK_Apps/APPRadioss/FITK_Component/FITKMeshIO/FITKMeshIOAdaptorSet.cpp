#include "FITKMeshIOAdaptorSet.h"
#include "FITK_Interface/FITKInterfaceModel/FITKComponentManager.h"
#include "FITK_Interface/FITKInterfaceModel/FITKModelEnum.h"
#include "FITK_Interface/FITKInterfaceModel/FITKModelSet.h"
#include "FITK_Interface/FITKInterfaceIO/FITKHDF5FileTool.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOIDMap.h"
#include <QColor>

namespace Adaptor
{
    bool FITKMeshIOAdaptorSet::adaptR()
    {
        // 获取工具
        IO::FITKHDF5FileTool* tool = getHDF5Tool();
        if (tool == nullptr) return ERROR(QObject::tr("Failed to get the tool!"));

        // 获取组
        H5::Group* group = getHDF5Group();
        if (group == nullptr) return ERROR(QObject::tr("Failed to get the component group!"));

        // 获取FITKMeshIO组件ID映射表
        FITKMeshIO::FITKMeshIOIDMap* map = getFITKMeshIOIDMap();
        if (map == nullptr) return ERROR(QObject::tr("Failed to get the component id map!"));

        // 初始化组件列表
        QList<Interface::FITKAbstractModelComponent*> list = {};
        
        // 打开节点点集组
        std::tuple<bool, H5::Group> tupleNode = tool->openGp(*group, "NodeSet");
        if (!std::get<0>(tupleNode)) return ERROR(QObject::tr("Failed to open the node set group!"));
        H5::Group groupNode = std::get<1>(tupleNode);
        // 获取节点点集数量
        int countNode = 0;
        if (!tool->readGroupint(groupNode, "Count", &countNode)) return ERROR(QObject::tr("Failed to read the node set group attribute!"));
        // 读取节点点集
        QList<Interface::FITKModelSet*> listNode = readNodeSet(tool, &groupNode, map, countNode);
        groupNode.close();
        if (listNode.size() != countNode) return ERROR(QObject::tr("Failed to read the node set data!"));
        for (Interface::FITKModelSet* set : listNode) list.append(set);
        
        // 打开单元点集组
        std::tuple<bool, H5::Group> tupleElement = tool->openGp(*group, "ElementSet");
        if (!std::get<0>(tupleElement)) return ERROR(QObject::tr("Failed to open the element set group!"));
        H5::Group groupElement = std::get<1>(tupleElement);
        // 获取单元点集数量
        int countElement = 0;
        if (!tool->readGroupint(groupElement, "Count", &countElement)) return ERROR(QObject::tr("Failed to read the element set group attribute!"));
        // 读取单元点集
        QList<Interface::FITKModelSet*> listElement = readElementSet(tool, &groupElement, map, countElement);
        groupElement.close();
        if (listElement.size() != countElement) return ERROR(QObject::tr("Failed to read the element set data!"));
        for (Interface::FITKModelSet* set : listElement) list.append(set);
        
        // 打开混合点集组
        std::tuple<bool, H5::Group> tupleMix = tool->openGp(*group, "MixSet");
        if (!std::get<0>(tupleMix)) return ERROR(QObject::tr("Failed to open the mix set group!"));
        H5::Group groupMix = std::get<1>(tupleMix);
        // 获取混合点集数量
        int countMix = 0;
        if (!tool->readGroupint(groupMix, "Count", &countMix)) return ERROR(QObject::tr("Failed to read the mix set group attribute!"));
        // 读取混合点集
        QList<Interface::FITKModelSet*> listMix = readMixSet(tool, &groupMix, map, countMix);
        groupMix.close();
        if (listMix.size() != countMix) return ERROR(QObject::tr("Failed to read the mix set data!"));
        for (Interface::FITKModelSet* set : listMix) list.append(set);

        setComponentList(list);
        
        return true;
    }

    bool FITKMeshIOAdaptorSet::adaptW()
    {
        // 获取工具
        IO::FITKHDF5FileTool* tool = getHDF5Tool();
        if (tool == nullptr) return ERROR(QObject::tr("Failed to get the tool!"));

        // 获取组
        H5::Group* group = getHDF5Group();
        if (group == nullptr) return ERROR(QObject::tr("Failed to get the set group!"));

        // 根据类型获取集合
        QList<Interface::FITKAbstractModelComponent*> list = getComponentList();
        QList<Interface::FITKModelSet*> listNode = {}, listElement = {}, listMix = {};
        for (Interface::FITKAbstractModelComponent* component : list)
        {
            Interface::FITKModelSet* set = dynamic_cast<Interface::FITKModelSet*>(component);
            if (set == nullptr) continue;

            Interface::FITKModelEnum::FITKModelSetType setType = set->getModelSetType();
            if (setType == Interface::FITKModelEnum::FMSNode) listNode.append(set);
            else if (setType == Interface::FITKModelEnum::FMSElem) listElement.append(set);
            else if (setType == Interface::FITKModelEnum::FMSMIX) listMix.append(set);
            else continue;
        }
        
        // 写入点集
        bool ok = writeNodeSet(tool, group, listNode);
        ok &= writeElementSet(tool, group, listElement);
        ok &= writeMixSet(tool, group, listMix);

        return ok ? true : ERROR("Failed to write down the set!");
    }

    QList<Interface::FITKModelSet*> FITKMeshIOAdaptorSet::readNodeSet(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map, int count)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || map == nullptr) return QList<Interface::FITKModelSet*>();
        
        // Node
        QList<Interface::FITKModelSet*> listNull = {}, listSet = {};
        listSet.reserve(count);
        for (int i = 0; i < count; i++)
        {
            // 打开节点点集子组
            std::tuple<bool, H5::Group> tupleNodeChild = tool->openGp(*group, QString("Set_%1").arg(i).toLocal8Bit());
            if (!std::get<0>(tupleNodeChild)) return listNull;
            H5::Group groupNodeChild = std::get<1>(tupleNodeChild);

            Interface::FITKModelSet* set = new Interface::FITKModelSet();
            if (set == nullptr)
            {
                groupNodeChild.close();
                return listNull;
            }
            set->setModelSetType(Interface::FITKModelEnum::FMSNode);

            if (!readSetData(tool, &groupNodeChild, map, set))
            {
                groupNodeChild.close();
                return listNull;
            }

            groupNodeChild.close();

            listSet.append(set);
        }
        return listSet;
    }

    QList<Interface::FITKModelSet*> FITKMeshIOAdaptorSet::readElementSet(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map, int count)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || map == nullptr) return QList<Interface::FITKModelSet*>();
        
        // Element
        QList<Interface::FITKModelSet*> listNull = {}, listSet = {};
        listSet.reserve(count);
        for (int i = 0; i < count; i++)
        {
            std::tuple<bool, H5::Group> tuple = tool->openGp(*group, QString("Set_%1").arg(i).toLocal8Bit());
            if (!std::get<0>(tuple)) return listNull;
            H5::Group groupElementChild = std::get<1>(tuple);

            Interface::FITKModelSet* set = new Interface::FITKModelSet();
            if (set == nullptr)
            {
                groupElementChild.close();
                return listNull;
            }
            set->setModelSetType(Interface::FITKModelEnum::FMSElem);

            if (!readSetData(tool, &groupElementChild, map, set))
            {
                groupElementChild.close();
                return listNull;
            }

            groupElementChild.close();

            listSet.append(set);
        }
        return listSet;
    }

    QList<Interface::FITKModelSet*> FITKMeshIOAdaptorSet::readMixSet(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map, int count)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || map == nullptr) return QList<Interface::FITKModelSet*>();
        
        // 初始化点集列表
        QList<Interface::FITKModelSet*> listNull = {}, listSet = {};
        listSet.reserve(count);

        // 遍历点集
        for (int i = 0; i < count; i++)
        {
            // 打开混合点集组子组
            std::tuple<bool, H5::Group> tupleMixChild = tool->openGp(*group, QString("MixSet_%1").arg(i).toLocal8Bit());
            if (!std::get<0>(tupleMixChild)) return listNull;
            H5::Group groupMixChild = std::get<1>(tupleMixChild);

            // 创建混合点集
            Interface::FITKModelSet* set = new Interface::FITKModelSet();
            if (set == nullptr)
            {
                groupMixChild.close();
                return listNull;
            }
            set->setModelSetType(Interface::FITKModelEnum::FMSMIX);

            if (!readSetData(tool, &groupMixChild, map, set))
            {
                groupMixChild.close();
                return listNull;
            }

            bool ok = readMixChild(tool, &groupMixChild, map, set);
            groupMixChild.close();
            if (!ok)
            {
                ERROR(QObject::tr("Failed to read the mix set child set!"));
                return listNull;
            }

            listSet.append(set);
        }

        return listSet;
    }

    bool FITKMeshIOAdaptorSet::readMixChild(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map, Interface::FITKModelSet* set)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || map == nullptr || set == nullptr) return false;
        
        // Node
        std::tuple<bool, H5::Group> tupleNode = tool->openGp(*group, "NodeSet");
        if (!std::get<0>(tupleNode)) return ERROR(QObject::tr("Failed to open the mix set child node set group!"));
        H5::Group groupNode = std::get<1>(tupleNode);
        int countNode = 0;
        if (!tool->readGroupint(groupNode, "Count", &countNode))
        {
            groupNode.close();
            return ERROR(QObject::tr("Failed to get the mix set child node set count!"));
        }
        QList<Interface::FITKModelSet*> listNode = readNodeSet(tool, &groupNode, map, countNode);
        groupNode.close();
        if (listNode.size() != countNode) return ERROR(QObject::tr("Count mismatch!"));
        for (Interface::FITKModelSet* setNode : listNode) set->appendDataObj(setNode);

        // Element
        std::tuple<bool, H5::Group> tupleElement = tool->openGp(*group, "ElementSet");
        if (!std::get<0>(tupleElement)) return ERROR(QObject::tr("Failed to open the mix set child element set group!"));
        H5::Group groupElement = std::get<1>(tupleElement);
        int countElement = 0;
        if (!tool->readGroupint(groupElement, "Count", &countElement))
        {
            groupElement.close();
            return ERROR(QObject::tr("Failed to get the mix set child element set count!"));
        }
        QList<Interface::FITKModelSet*> listElement = readElementSet(tool, &groupElement, map, countElement);
        groupElement.close();
        if (listElement.size() != countElement) return ERROR(QObject::tr("Count mismatch!"));
        for (Interface::FITKModelSet* setElement : listElement) set->appendDataObj(setElement);

        // Mix
        std::tuple<bool, H5::Group> tupleMix = tool->openGp(*group, "MixSet");
        if (!std::get<0>(tupleMix)) return ERROR(QObject::tr("Failed to open the mix set child mix set group!"));
        H5::Group groupMix = std::get<1>(tupleMix);
        int countMix = 0;
        if (!tool->readGroupint(groupMix, "Count", &countMix))
        {
            groupMix.close();
            return ERROR(QObject::tr("Failed to get the mix set child mix set count!"));
        }
        QList<Interface::FITKModelSet*> listMix = readMixSet(tool, &groupMix, map, countMix);
        groupMix.close();
        if (listMix.size() != countMix) return ERROR(QObject::tr("Count mismatch!"));
        for (Interface::FITKModelSet* set : listMix) set->appendDataObj(set);

        return true;
    }

    bool FITKMeshIOAdaptorSet::readSetData(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map, Interface::FITKModelSet* set)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || map == nullptr || set == nullptr) return false;

        // 初始化读取状态
        bool ok = true;

        // 读取点集数据
        int id = -1;
        ok &= tool->readGroupint(*group, "DataObjectID", &id);
        int idAbsModel = -1;
        ok &= tool->readGroupint(*group, "AbsModelID", &idAbsModel);
        bool isInternal = true;
        ok &= tool->readGroupBool(*group, "isInternal", &isInternal);
        bool isGenerated = true;
        ok &= tool->readGroupBool(*group, "isGenerated", &isGenerated);
        std::string name = std::string();
        ok &= tool->readGroupStr(*group, "DataObjectName", name);
        std::vector<int> colors = { 0, 0, 0, 0 };
        ok &= tool->ReadOneDArrayDataSetInt(*group, "Color", colors);
        int countMember = -1;
        ok &= tool->readGroupint(*group, "MemberCount", &countMember);
        std::vector<int> members = {};
        if (countMember > 0)
        {
            members.reserve(countMember);
            ok &= tool->ReadOneDArrayDataSetInt(*group, "Member", members);
        }
        if (!ok) return false;

        // 设置点集数据
        map->addSetID(id, set->getDataObjectID());
        set->setDataObjectName(QString::fromStdString(name));
        set->setInternal(isInternal);
        set->setGenerated(isGenerated);
        set->setModel(map->getNewMeshID(idAbsModel));
        set->setColor(QColor(colors[0], colors[1], colors[2], colors[3]));
        QList<int> memberList = {};
        for (int i : members) memberList.append(i);
        set->setAbsoluteMember(memberList);

        return ok;
    }

    bool FITKMeshIOAdaptorSet::writeNodeSet(IO::FITKHDF5FileTool* tool, H5::Group* group, const QList<Interface::FITKModelSet*>& list)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr) return false;

        // 创建组
        std::tuple<bool, H5::Group> tuple = tool->createGp(*group, "NodeSet");
        if (!std::get<0>(tuple)) return ERROR(QObject::tr("Failed to create the node set group!"));
        H5::Group groupNode = std::get<1>(tuple);

        // 写入数据
        bool ok = writeSetList(tool, &groupNode, list);
        groupNode.close();

        return ok ? true : ERROR(QObject::tr("Failed to write down the node set!"));
    }

    bool FITKMeshIOAdaptorSet::writeElementSet(IO::FITKHDF5FileTool* tool, H5::Group* group, const QList<Interface::FITKModelSet*>& list)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr) return false;

        // 创建组
        std::tuple<bool, H5::Group> tuple = tool->createGp(*group, "ElementSet");
        if (!std::get<0>(tuple)) return ERROR(QObject::tr("Failed to create the element set group!"));
        H5::Group groupElement = std::get<1>(tuple);

        // 写入数据
        bool ok = writeSetList(tool, &groupElement, list);
        groupElement.close();

        return ok ? true : ERROR(QObject::tr("Failed to write down the element set!"));
    }

    bool FITKMeshIOAdaptorSet::writeMixSet(IO::FITKHDF5FileTool* tool, H5::Group* group, const QList<Interface::FITKModelSet*>& list)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr) return false;

        // 创建组
        std::tuple<bool, H5::Group> tuple = tool->createGp(*group, "MixSet");
        if (!std::get<0>(tuple)) return ERROR(QObject::tr("Failed to create the mix set group!"));
        H5::Group groupMix = std::get<1>(tuple);

        // 写入混合集合数量
        int count = list.size();
        if (!tool->writeGroupAttrInt(groupMix, "Count", count)) return ERROR(QObject::tr("Failed to write down the mix set group attribute!"));
        if (count == 0) return true;

        // 初始化写入结果
        bool ok = true;

        // 遍历混合集合
        for (int i = 0; i < count; i++)
        {
            // 获取集合
            Interface::FITKModelSet* set = list[i];
            if (set == nullptr) return ERROR(QObject::tr("Invalid the set!"));

            // 创建子组
            std::tuple<bool, H5::Group> tupleMixChild = tool->createGp(groupMix, QString("MixSet_%1").arg(i));
            if (!std::get<0>(tupleMixChild))
            {
                groupMix.close();
                return ERROR(QObject::tr("Failed to create the mix set child group!"));
            }
            H5::Group groupMixChild = std::get<1>(tupleMixChild);

            // 初始化集合列表
            QList<Interface::FITKModelSet*> listNode = {}, listElement = {}, listMix = {};

            // 获取子集数量
            int countMixChild = set->getDataCount();
            if (countMixChild <= 0)
            {
                groupMixChild.close();
                groupMix.close();
                return ERROR(QObject::tr("Invalid the mix set child set count!"));
            }

            // 根据类型获取集合
            for (int j = 0; j < countMixChild; j++)
            {
                Interface::FITKModelSet* setChild = dynamic_cast<Interface::FITKModelSet*>(set->getDataByIndex(j));
                if (setChild == nullptr) continue;

                Interface::FITKModelEnum::FITKModelSetType setType = setChild->getModelSetType();
                if (setType == Interface::FITKModelEnum::FMSNode) listNode.append(setChild);
                else if (setType == Interface::FITKModelEnum::FMSElem) listElement.append(setChild);
                else if (setType == Interface::FITKModelEnum::FMSMIX) listMix.append(setChild);
                else continue;
            }
            // 写入混合集合数据
            ok &= writeSetData(tool, &groupMixChild, set);
            ok &= writeNodeSet(tool, &groupMixChild, listNode);
            ok &= writeElementSet(tool, &groupMixChild, listElement);
            ok &= writeMixSet(tool, &groupMixChild, listMix);
            if (!ok) break;
        }

        return ok ? true : ERROR(QObject::tr("Failed to write down the mix set!"));
    }

    bool FITKMeshIOAdaptorSet::writeSetList(IO::FITKHDF5FileTool* tool, H5::Group* group, const QList<Interface::FITKModelSet*>& list)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr) return false;

        // 写入集合数量
        int count = list.size();
        if (!tool->writeGroupAttrInt(*group, "Count", count)) return ERROR(QObject::tr("Failed to write down the set group attribute!"));
        if (count == 0) return true;

        // 遍历集合
        for (int i = 0; i < count; i++)
        {
            // 获取集合
            Interface::FITKModelSet* set = list[i];
            if (set == nullptr) return ERROR(QObject::tr("Invalid the set!"));

            // 创建子组
            std::tuple<bool, H5::Group> tupleChild = tool->createGp(*group, QString("Set_%1").arg(i));
            if (!std::get<0>(tupleChild)) return ERROR(QObject::tr("Failed to create the set child group!"));
            H5::Group groupChild = std::get<1>(tupleChild);

            if (!writeSetData(tool, &groupChild, set))
            {
                groupChild.close();
                return ERROR(QObject::tr("Failed to write down the set data!"));
            }
            groupChild.close();
        }

        return true;
    }

    bool FITKMeshIOAdaptorSet::writeSetData(IO::FITKHDF5FileTool* tool, H5::Group* group, Interface::FITKModelSet* set)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || set == nullptr) return false;

        // 初始化写入状态
        bool ok = true;

        // DataObjectID
        ok &= tool->writeGroupAttrInt(*group, "DataObjectID", set->getDataObjectID());
        // AbsModelID
        ok &= tool->writeGroupAttrInt(*group, "AbsModelID", set->getAbsModelID());
        // isInternal
        ok &= tool->writeGroupAttrBool(*group, "isInternal", set->isInternal());
        // isGenerated
        ok &= tool->writeGroupAttrBool(*group, "isGenerated", set->isGenerated());
        // DataObjectName
        ok &= tool->writeGroupAttrStr(*group, "DataObjectName", set->getDataObjectName().toStdString());
        // Color
        QColor color = set->getColor();
        std::vector<int> colors = { color.red(), color.green(), color.blue(), color.alpha() };
        ok &= tool->CreateOneDarrayDataSetInt(*group, "Color", colors);
        // Member
        QList<int> listIDs = set->getAbsoluteMember();
        int countListIDs = listIDs.size();
        ok &= tool->writeGroupAttrInt(*group, "MemberCount", countListIDs);
        if (countListIDs > 0)
        {
            std::vector<int> vectorIDs;
            vectorIDs.reserve(listIDs.size());
            for (int id : listIDs) vectorIDs.push_back(id);
            ok &= tool->CreateOneDarrayDataSetInt(*group, "Member", vectorIDs);
        }
        
        return ok;
    }
}
