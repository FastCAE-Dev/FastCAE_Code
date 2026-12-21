/**
 *
 * @file    FITKMeshIOInterface.h
 * @brief   FITKMeshIO组件外部接口，提供FITKMeshIO组件能够被外部调用的接口
 * @author  lilongyuan (lilongyuan@diso.cn)
 * @date    2026-01-20
 *
 */
#ifndef __FITK_MESH_IO_INTERFACE_H__
#define __FITK_MESH_IO_INTERFACE_H__

#include "FITK_Component/FITKMeshIO/FITKMeshIOAPI.h"
#include "FITK_Kernel/FITKAppFramework/FITKComponentInterface.h"
#include <QList>

namespace Interface
{
    class FITKAbstractIO;
    class FITKStructuredMesh;
    class FITKUnstructuredMesh;
    class FITKAbstractModelComponent;
}

namespace IO
{
    /**
     * @brief   FITKMeshIO组件外部接口类
     * @author  lilongyuan (lilongyuan@diso.cn)
     * @date    2026-01-20
     */
    class FITKMESHIOAPI FITKMeshIOInterface : public QObject, public AppFrame::FITKComponentInterface
    {
        Q_OBJECT
    public:
        /**
         * @brief   构造函数
         * @param   parent [in] 父对象
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        explicit FITKMeshIOInterface(QObject* parent = nullptr);
        /**
         * @brief   析构函数
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        virtual ~FITKMeshIOInterface();
    public:
        /**
         * @brief   获取组件名称
         * @return  QString 组件名称
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        virtual QString getComponentName() override;
        /**
         * @brief   执行组件
         * @param   indexPort [in] 端口号：1-读取，2-写出
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        virtual bool exec(const int indexPort) override;
        /**
         * @brief   是否在独立线程执行读写
         * @param   isRuninThread [in] 是否在独立线程执行读写
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        void setRunInThread(bool isRuninThread = true);
        /**
         * @brief   是否执行成功
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        bool isSuccess();
    public:
        /**
         * @brief   设置文件名称
         * @param   filename [in] 文件名称
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        void setFileName(const QString& filename);
        /**
         * @brief   获取文件名称
         * @return  const QString 文件名称
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        QString getFileName() const;
        /**
         * @brief   设置版本号
         * @param   version [in] 版本号：1.0系列-非结构化网格，2.0系列结构化网格，3.0系列全部网格
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        void setVersion(const double version);
        /**
         * @brief   获取版本号
         * @return  const double 版本号
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        double getVersion() const;
        /**
         * @brief   设置结构化网格列表
         * @param   list [in] 结构化网格列表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        void setStructuredMeshList(const QList<Interface::FITKStructuredMesh*>& list);
        /**
         * @brief   获取结构化网格列表
         * @return  QList<Interface::FITKStructuredMesh*>& 结构化网格列表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        QList<Interface::FITKStructuredMesh*>& getStructuredMeshList();
        /**
         * @brief   设置非结构化网格列表
         * @param   list [in] 非结构化网格列表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        void setUnstructuredMeshList(const QList<Interface::FITKUnstructuredMesh*>& list);
        /**
         * @brief   获取非结构化网格列表
         * @return  QList<Interface::FITKUnstructuredMesh*>& 非结构化网格列表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        QList<Interface::FITKUnstructuredMesh*>& getUnstructuredMeshList();
        /**
         * @brief   设置组件列表
         * @param   list [in] 组件列表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        void setComponentList(const QList<Interface::FITKAbstractModelComponent*>& list);
        /**
         * @brief   获取组件列表
         * @return  QList<Interface::FITKAbstractModelComponent*>& 组件列表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        QList<Interface::FITKAbstractModelComponent*>& getComponentList();
        /**
         * @brief   清理缓存数据
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-10
         */
        void clear();
        /**
         * @brief   清理缓存结构化网格数据
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-27
         */
        void clearStructuredMesh();
        /**
         * @brief   清理缓存非结构化网格数据
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-25
         */
        void clearUnstructuredMesh();
        /**
         * @brief   清理缓存组件列表数据
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-27
         */
        void clearComponentList();
    signals:
        /**
         * @brief   读写线程结束信号
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        void ioThreadFinishedSig();
    private:
        /**
         * @brief   文件名称
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        QString m_filename = "";
        /**
         * @brief   版本号
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        double m_version = 0.0;
        /**
         * @brief   结构化网格列表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        QList<Interface::FITKStructuredMesh*> m_listStructuredMesh = QList<Interface::FITKStructuredMesh*>();
        /**
         * @brief   非结构化网格列表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        QList<Interface::FITKUnstructuredMesh*> m_listUnstructuredMesh = QList<Interface::FITKUnstructuredMesh*>();
        /**
         * @brief   组件列表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        QList<Interface::FITKAbstractModelComponent*> m_listComponent = QList<Interface::FITKAbstractModelComponent*>();
        /**
         * @brief   读写线程
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        Interface::FITKAbstractIO* m_io = nullptr;
        /**
         * @brief   是否在线程运行
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        bool m_runInThread = true;
        /**
         * @brief   线程执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        bool m_result = false;
    };
}
#endif  // __FITK_MESH_IO_INTERFACE_H__
