#include "FITKMeshIOReader.h"
#include "FITK_Kernel/FITKAppFramework/FITKMessage.h"
#include "FITK_Interface/FITKInterfaceModel/FITKStructuredMesh.h"
#include "FITK_Interface/FITKInterfaceModel/FITKUnstructuredMesh.h"
#include "FITK_Interface/FITKInterfaceModel/FITKComponentManager.h"
#include "FITK_Interface/FITKInterfaceIO/FITKHDF5FileTool.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOInterface.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOIDMap.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOAdaptorMeshStructured.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOAdaptorMeshUnstructured.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOAdaptorSet.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOAdaptorSurface.h"

namespace IO
{
    FITKMeshIOReader::FITKMeshIOReader(IO::FITKMeshIOInterface* api, bool& isSuccess)
        : m_api(api), m_isSuccess(isSuccess)
    {
        m_idmap = new FITKMeshIO::FITKMeshIOIDMap();
        m_listComponent = {};
    }

    FITKMeshIOReader::~FITKMeshIOReader()
    {
        m_api = nullptr;
        if (m_idmap != nullptr) delete m_idmap;
        m_idmap = nullptr;
        m_listComponent.clear();
        QList<Interface::FITKAbstractModelComponent*>().swap(m_listComponent);
    }
    
    void FITKMeshIOReader::run()
    {
        // 初始化
        m_isSuccess = false;
        
        // 检查接口
        if (m_api == nullptr || m_idmap == nullptr) return;

        // 初始化HDF5文件指针
        this->setFileName(m_api->getFileName());
        QString error = "";
        if (!createContext(error))
        {
            AppFrame::FITKMessageError(error);
            return;
        }

        // 获取HDF5辅助工具
        IO::FITKHDF5FileTool* tool = getHDF5FileTool();
        if (tool == nullptr) return;
        
        // 开始
        AppFrame::FITKMessageNormal(tr("Start importing the FITKMesh file! Location: %1").arg(m_api->getFileName()));
        emit sendProcessSig(this, 1);

        // 读取版本
        m_isSuccess = readVersion(tool);
        emit sendProcessSig(this, 10);

        // 读取非结构化网格
        if (m_isSuccess) m_isSuccess &= readUnstructuredMesh(tool);
        emit sendProcessSig(this, 40);
        // 读取结构化网格
        if (m_isSuccess) m_isSuccess &= readStructuredMesh(tool);
        emit sendProcessSig(this, 70);
        // 读取组件
        if (m_isSuccess) m_isSuccess &= readComponent(tool);
        emit sendProcessSig(this, 100);

        closeFile();
    }

    bool FITKMeshIOReader::readVersion(IO::FITKHDF5FileTool* tool)
    {
        // 检查参数
        if (tool == nullptr || m_api == nullptr || m_idmap == nullptr) return false;

        // 打开版本组
        std::tuple<bool, H5::Group> tuple = tool->openGp("Version");
        if (!std::get<0>(tuple))
        {
            AppFrame::FITKMessageError(tr("Failed to open the version group!"));
            return false;
        }
        H5::Group group = std::get<1>(tuple);

        // 获取版本号
        double version = 0.0;
        if (!tool->readGroupDouble(group, "Version", &version))
        {
            AppFrame::FITKMessageError(tr("Failed to get the version!"));
            group.close();
            return false;
        }
        group.close();
        m_api->setVersion(version);

        return true;
    }

    bool FITKMeshIOReader::readUnstructuredMesh(IO::FITKHDF5FileTool* tool)
    {
        // 检查参数
        if (tool == nullptr || m_api == nullptr || m_idmap == nullptr) return false;

        // 打开非结构化网格组
        std::tuple<bool, H5::Group> tuple = tool->openGp("UnstructuredMesh");
        if (!std::get<0>(tuple))
        {
            AppFrame::FITKMessageError(tr("Failed to open the unstructured mesh group!"));
            return false;
        }
        H5::Group group = std::get<1>(tuple);

        // 获取非结构化网格数量
        int count = 0;
        if (!tool->readGroupint(group, "Count", &count))
        {
            AppFrame::FITKMessageError(tr("Failed to get the unstructured mesh count!"));
            group.close();
            return false;
        }
        
        // 初始化写入结果
        bool ok = true;

        // 读取非结构化网格
        if (count > 0)
        {
            // 创建适配器
            Adaptor::FITKMeshIOAdaptorMeshUnstructured* adaptor = new Adaptor::FITKMeshIOAdaptorMeshUnstructured();
            if (adaptor == nullptr)
            {
                AppFrame::FITKMessageError(tr("Failed to create the unstructured mesh adaptor!"));
                group.close();
                return false;
            }

            // 初始化非结构化网格列表
            QList<Interface::FITKUnstructuredMesh*> list = {};
            list.reserve(count);

            // 遍历非结构化网格
            AppFrame::FITKMessageNormal(tr("Start importing the unstructured mesh data!"));
            for (int i = 0; i < count; ++i)
            {
                if (!ok) break;

                std::tuple<bool, H5::Group> tupleChild = tool->openGp(group, QString("UnstructuredMesh_%1").arg(i + 1).toLocal8Bit());
                if (!std::get<0>(tupleChild))
                {
                    AppFrame::FITKMessageError(tr("Failed to open the unstructured mesh child group!"));
                    group.close();
                    return false;
                }
                H5::Group groupChild = std::get<1>(tupleChild);

                list.append(new Interface::FITKUnstructuredMesh());
                adaptor->setDataObject(list[i]);
                adaptor->setHDF5Tool(tool);
                adaptor->setHDF5Group(&groupChild);
                adaptor->setFITKMeshIOIDMap(m_idmap);
                
                ok = adaptor->adaptR();

                groupChild.close();
            }

            // 删除适配器
            if (adaptor != nullptr) delete adaptor;
            adaptor = nullptr;

            m_api->setUnstructuredMeshList(list);
        }

        // 关闭非结构化网格组
        group.close();

        // 输出结果
        ok ? AppFrame::FITKMessageNormal(tr("Read the unstructured mesh data successfully.")) : AppFrame::FITKMessageError(tr("Failed to read the unstructured mesh data!"));

        return ok;
    }

    bool FITKMeshIOReader::readStructuredMesh(IO::FITKHDF5FileTool* tool)
    {
        // 检查参数
        if (tool == nullptr || m_api == nullptr || m_idmap == nullptr) return false;

        // 打开结构化网格组
        std::tuple<bool, H5::Group> tuple = tool->openGp("StructuredMesh");
        if (!std::get<0>(tuple))
        {
            AppFrame::FITKMessageError(tr("Failed to open the structured mesh group!"));
            return false;
        }
        H5::Group group = std::get<1>(tuple);

        // 获取结构化网格数量
        int count = 0;
        if (!tool->readGroupint(group, "Count", &count))
        {
            AppFrame::FITKMessageError(tr("Failed to get the structured mesh count!"));
            group.close();
            return false;
        }

        // 初始化写入结果
        bool ok = true;

        // 读取结构化网格
        if (count > 0)
        {
            // 创建适配器
            Adaptor::FITKMeshIOAdaptorMeshStructured* adaptor = new Adaptor::FITKMeshIOAdaptorMeshStructured();
            if (adaptor == nullptr)
            {
                AppFrame::FITKMessageError(tr("Failed to create the structured mesh adaptor!"));
                group.close();
                return false;
            }

            // 初始结构化网格列表
            QList<Interface::FITKStructuredMesh*> list = {};
            list.reserve(count);

            // 遍历结构化网格
            AppFrame::FITKMessageNormal(tr("Start importing the structured mesh data!"));
            for (int i = 0; i < count; ++i)
            {
                if (!ok) break;

                std::tuple<bool, H5::Group> tupleChild = tool->openGp(group, QString("StructuredMesh_%1").arg(i + 1).toLocal8Bit());
                if (!std::get<0>(tupleChild))
                {
                    AppFrame::FITKMessageError(tr("Failed to open the structured mesh child group!"));
                    group.close();
                    return false;
                }
                H5::Group groupChild = std::get<1>(tupleChild);

                list.append(nullptr);  // new Interface::FITKStructuredMesh()
                adaptor->setDataObject(list[i]);
                adaptor->setHDF5Tool(tool);
                adaptor->setHDF5Group(&groupChild);
                adaptor->setFITKMeshIOIDMap(m_idmap);

                ok = adaptor->adaptR();

                groupChild.close();
            }

            // 删除适配器
            if (adaptor != nullptr) delete adaptor;
            adaptor = nullptr;

            m_api->setStructuredMeshList(list);
        }

        // 关闭结构化网格组
        group.close();

        // 输出结果
        ok ? AppFrame::FITKMessageNormal(tr("Read the structured mesh data successfully.")) : AppFrame::FITKMessageError(tr("Failed to read the structured mesh data!"));

        return ok;
    }

    bool FITKMeshIOReader::readComponent(IO::FITKHDF5FileTool* tool)
    {
        // 检查参数
        if (tool == nullptr || m_api == nullptr || m_idmap == nullptr) return false;

        // 打开集合组
        std::tuple<bool, H5::Group> tuple = tool->openGp("Component");
        if (!std::get<0>(tuple))
        {
            AppFrame::FITKMessageError(tr("Failed to open the component group!"));
            return false;
        }
        H5::Group group = std::get<1>(tuple);

        // 开始
        AppFrame::FITKMessageNormal(tr("Start importing the component data!"));

        // 读取组件数据
        QList<Interface::FITKAbstractModelComponent*> list = m_api->getComponentList();
        list.clear();

        if (!readSet(tool, &group))
        {
            AppFrame::FITKMessageError(tr("Failed to read the set!"));
            group.close();
            return false;
        }
        if (!readSurface(tool, &group))
        {
            AppFrame::FITKMessageError(tr("Failed to read the surface!"));
            group.close();
            return false;
        }

        m_api->setComponentList(m_listComponent);

        // 关闭集合组
        group.close();

        // 输出结果
        AppFrame::FITKMessageNormal(tr("Read the component data successfully."));

        return true;
    }

    bool FITKMeshIOReader::readSet(IO::FITKHDF5FileTool* tool, H5::Group* group)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || m_api == nullptr || m_idmap == nullptr) return false;

        // 打开集合组
        std::tuple<bool, H5::Group> tuple = tool->openGp(*group, "Set");
        if (!std::get<0>(tuple))
        {
            AppFrame::FITKMessageError(tr("Failed to open the set group!"));
            return false;
        }
        H5::Group groupSet = std::get<1>(tuple);

        // 创建集合适配器，执行读取
        Adaptor::FITKMeshIOAdaptorSet* adaptor = new Adaptor::FITKMeshIOAdaptorSet();
        if (adaptor == nullptr)
        {
            AppFrame::FITKMessageError(tr("Failed to create the set adaptor!"));
            groupSet.close();
            return false;
        }
        adaptor->setHDF5Tool(tool);
        adaptor->setHDF5Group(&groupSet);
        adaptor->setFITKMeshIOIDMap(m_idmap);
        bool ok = adaptor->adaptR();
        m_listComponent.append(adaptor->getComponentList());
        groupSet.close();

        // 删除点集适配器
        if (adaptor != nullptr) delete adaptor;
        adaptor = nullptr;

        return ok;
    }

    bool FITKMeshIOReader::readSurface(IO::FITKHDF5FileTool* tool, H5::Group* group)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr || m_api == nullptr || m_idmap == nullptr) return false;

        // 打开表面组
        std::tuple<bool, H5::Group> tuple = tool->openGp(*group, "Surface");
        if (!std::get<0>(tuple))
        {
            AppFrame::FITKMessageError(tr("Failed to open the surface group!"));
            return false;
        }
        H5::Group groupSurface = std::get<1>(tuple);

        // 创建表面适配器，执行读取
        Adaptor::FITKMeshIOAdaptorSurface* adaptor = new Adaptor::FITKMeshIOAdaptorSurface();
        if (adaptor == nullptr)
        {
            AppFrame::FITKMessageError(tr("Failed to create the surface adaptor!"));
            groupSurface.close();
            return false;
        }
        adaptor->setHDF5Tool(tool);
        adaptor->setHDF5Group(&groupSurface);
        adaptor->setFITKMeshIOIDMap(m_idmap);
        bool ok = adaptor->adaptR();
        m_listComponent.append(adaptor->getComponentList());
        groupSurface.close();

        // 删除面集适配器
        if (adaptor != nullptr) delete adaptor;
        adaptor = nullptr;

        return ok;
    }
}