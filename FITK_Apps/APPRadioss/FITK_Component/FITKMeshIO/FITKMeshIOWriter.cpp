#include "FITKMeshIOWriter.h"
#include "FITK_Kernel/FITKAppFramework/FITKMessage.h"
#include "FITK_Interface/FITKInterfaceModel/FITKUnstructuredMesh.h"
#include "FITK_Interface/FITKInterfaceModel/FITKStructuredMesh.h"
#include "FITK_Interface/FITKInterfaceModel/FITKComponentManager.h"
#include "FITK_Interface/FITKInterfaceIO/FITKHDF5FileTool.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOInterface.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOAdaptorMeshUnstructured.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOAdaptorMeshStructured.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOAdaptorSet.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOAdaptorSurface.h"
#include "H5Cpp.h"

namespace IO
{
    FITKMeshIOWriter::FITKMeshIOWriter(IO::FITKMeshIOInterface* api, bool& isSuccess)
        : m_api(api), m_isSuccess(isSuccess)
    {
    }

    FITKMeshIOWriter::~FITKMeshIOWriter()
    {
        m_api = nullptr;
    }

    void FITKMeshIOWriter::run()
    {
        // 初始化
        m_isSuccess = false;

        // 检查接口
        if (m_api == nullptr) return;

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
        AppFrame::FITKMessageNormal(tr("Start exporting the FITKMesh file! Location: %1").arg(m_api->getFileName()));
        emit sendProcessSig(this, 1);

        // 写入版本信息
        m_isSuccess = writeVersion(tool, m_api->getVersion());
        emit sendProcessSig(this, 10);
        // 写入非结构化网格
        if (m_isSuccess) m_isSuccess &= writeUnstructuredMesh(tool);
        emit sendProcessSig(this, 40);
        // 写入结构化网格
        if (m_isSuccess) m_isSuccess &= writeStructuredMesh(tool);
        emit sendProcessSig(this, 70);
        // 写入组件
        if (m_isSuccess) m_isSuccess &= writeComponent(tool);
        emit sendProcessSig(this, 100);

        closeFile();
    }

    bool FITKMeshIOWriter::writeVersion(IO::FITKHDF5FileTool* tool, double version)
    {
        // 检查参数
        if (tool == nullptr || version < 1.0 || version >= 4.0) return false;

        // 创建版本组
        std::tuple<bool, H5::Group> tuple = tool->createGp("Version");
        if (!std::get<0>(tuple))
        {
            AppFrame::FITKMessageError(tr("Failed to create the version group!"));
            return false;
        }
        H5::Group group = std::get<1>(tuple);
        
        return tool->writeGroupAttrDouble(group, "Version", version);
    }

    bool FITKMeshIOWriter::writeUnstructuredMesh(IO::FITKHDF5FileTool* tool)
    {
        // 检查参数
        if (tool == nullptr) return false;
        
        // 创建非结构化网格组
        std::tuple<bool, H5::Group> tuple = tool->createGp("UnstructuredMesh");
        if (!std::get<0>(tuple))
        {
            AppFrame::FITKMessageError(tr("Failed to create the unstructured mesh group!"));
            return false;
        }
        H5::Group group = std::get<1>(tuple);

        // 获取非结构化网格列表
        QList<Interface::FITKUnstructuredMesh*> list = m_api->getUnstructuredMeshList();

        // 写入非结构化网格数量
        int count = list.size();
        if (!tool->writeGroupAttrInt(group, "Count", count))
        {
            AppFrame::FITKMessageError(tr("Failed to create the unstructured mesh group attribute!"));
            group.close();
            return false;
        }

        // 初始化写入结果
        bool ok = true;

        // 写入非结构化网格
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

            // 遍历非结构化网格
            AppFrame::FITKMessageNormal(tr("Start exporting the unstructured mesh data!"));
            for (int i = 0; i < count; ++i)
            {
                if (!ok) break;

                std::tuple<bool, H5::Group> tupleChild = tool->createGp(group, QString("UnstructuredMesh_%1").arg(i + 1));
                if (!std::get<0>(tupleChild))
                {
                    AppFrame::FITKMessageError(tr("Failed to create the unstructured mesh child group!"));
                    group.close();
                    return false;
                }
                H5::Group groupChild = std::get<1>(tupleChild);

                adaptor->setDataObject(list.at(i));
                adaptor->setHDF5Tool(tool);
                adaptor->setHDF5Group(&groupChild);

                ok = adaptor->adaptW();
                
                groupChild.close();
            }

            // 删除适配器
            if (adaptor != nullptr) delete adaptor;
            adaptor = nullptr;
        }

        // 关闭非结构化网格组
        group.close();

        // 输出结果
        ok ? AppFrame::FITKMessageNormal(tr("Write the unstructured mesh data down successfully.")) : AppFrame::FITKMessageError(tr("Failed to write down the unstructured mesh data!"));

        return ok;
    }

    bool FITKMeshIOWriter::writeStructuredMesh(IO::FITKHDF5FileTool* tool)
    {
        // 检查参数
        if (tool == nullptr) return false;

        // 创建结构化网格组
        std::tuple<bool, H5::Group> tuple = tool->createGp("StructuredMesh");
        if (!std::get<0>(tuple))
        {
            AppFrame::FITKMessageError(tr("Failed to create the structured mesh group!"));
            return false;
        }
        H5::Group group = std::get<1>(tuple);

        // 获取结构化网格列表
        QList<Interface::FITKStructuredMesh*> list = m_api->getStructuredMeshList();

        // 写入结构化网格数量
        int count = list.size();
        if (!tool->writeGroupAttrInt(group, "Count", count))
        {
            AppFrame::FITKMessageError(tr("Failed to create the structured mesh group attribute!"));
            group.close();
            return false;
        }

        // 初始化写入结果
        bool ok = true;

        // 写入结构化网格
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

            // 遍历结构化网格
            AppFrame::FITKMessageNormal(tr("Start exporting the structured mesh data!"));
            for (int i = 0; i < count; ++i)
            {
                if (!ok) break;

                std::tuple<bool, H5::Group> tupleChild = tool->createGp(group, QString("StructuredMesh_%1").arg(i + 1));
                if (!std::get<0>(tupleChild))
                {
                    AppFrame::FITKMessageError(tr("Failed to create the structured mesh child group!"));
                    group.close();
                    return false;
                }
                H5::Group groupChild = std::get<1>(tupleChild);

                adaptor->setDataObject(list.at(i));
                adaptor->setHDF5Tool(tool);
                adaptor->setHDF5Group(&groupChild);

                ok = adaptor->adaptW();

                groupChild.close();
            }

            // 删除适配器
            if (adaptor != nullptr) delete adaptor;
            adaptor = nullptr;
        }

        // 关闭结构化网格组
        group.close();

        // 输出结果
        ok ? AppFrame::FITKMessageNormal(tr("Write the structured mesh data down successfully.")) : AppFrame::FITKMessageError(tr("Failed to write down the structured mesh data!"));

        return ok;
    }

    bool FITKMeshIOWriter::writeComponent(IO::FITKHDF5FileTool* tool)
    {
        // 检查参数
        if (tool == nullptr) return false;

        // 创建集合组
        std::tuple<bool, H5::Group> tuple = tool->createGp("Component");
        if (!std::get<0>(tuple))
        {
            AppFrame::FITKMessageError(tr("Failed to create the component group!"));
            return false;
        }
        H5::Group group = std::get<1>(tuple);

        // 开始
        AppFrame::FITKMessageNormal(tr("Start exporting the component data!"));

        // Set
        if (!writeSet(tool, &group))
        {
            AppFrame::FITKMessageError(tr("Failed to write down the set data!"));
            group.close();
            return false;
        }

        // Surface
        if (!writeSurface(tool, &group))
        {
            AppFrame::FITKMessageError(tr("Failed to write down the surface data!"));
            group.close();
            return false;
        }
        group.close();

        // 输出结果
        AppFrame::FITKMessageNormal(tr("Write the component data down successfully."));

        return true;
    }
    
    bool FITKMeshIOWriter::writeSet(IO::FITKHDF5FileTool* tool, H5::Group* group)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr) return false;

        // 创建组
        std::tuple<bool, H5::Group> tuple = tool->createGp(*group, "Set");
        if (!std::get<0>(tuple))
        {
            AppFrame::FITKMessageError(tr("Failed to create the set group!"));
            return false;
        }
        H5::Group groupSet = std::get<1>(tuple);

        // 创建集合适配器，执行写入
        Adaptor::FITKMeshIOAdaptorSet* adaptor = new Adaptor::FITKMeshIOAdaptorSet();
        if (adaptor == nullptr)
        {
            AppFrame::FITKMessageError(tr("Failed to create the set adaptor!"));
            groupSet.close();
            return false;
        }

        adaptor->setHDF5Tool(tool);
        adaptor->setHDF5Group(&groupSet);
        adaptor->setComponentList(m_api->getComponentList());

        bool ok = adaptor->adaptW();

        groupSet.close();

        // 删除适配器
        if (adaptor != nullptr) delete adaptor;
        adaptor = nullptr;

        return ok;
    }

    bool FITKMeshIOWriter::writeSurface(IO::FITKHDF5FileTool* tool, H5::Group* group)
    {
        // 检查参数
        if (tool == nullptr || group == nullptr) return false;

        // 创建组
        std::tuple<bool, H5::Group> tuple = tool->createGp(*group, "Surface");
        if (!std::get<0>(tuple))
        {
            AppFrame::FITKMessageError(tr("Failed to create the surface group!"));
            return false;
        }
        H5::Group groupSurface = std::get<1>(tuple);

        // 创建表面适配器，执行写入
        Adaptor::FITKMeshIOAdaptorSurface* adaptor = new Adaptor::FITKMeshIOAdaptorSurface();
        if (adaptor == nullptr)
        {
            AppFrame::FITKMessageError(tr("Failed to create the surface adaptor!"));
            groupSurface.close();
            return false;
        }

        adaptor->setHDF5Tool(tool);
        adaptor->setHDF5Group(&groupSurface);
        adaptor->setComponentList(m_api->getComponentList());

        bool ok = adaptor->adaptW();

        groupSurface.close();

        // 删除适配器
        if (adaptor != nullptr) delete adaptor;
        adaptor = nullptr;

        return ok;
    }
}
