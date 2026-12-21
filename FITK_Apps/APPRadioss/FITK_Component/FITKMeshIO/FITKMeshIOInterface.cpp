#include "FITKMeshIOInterface.h"
#include "FITK_Kernel/FITKAppFramework/FITKMessage.h"
#include "FITK_Kernel/FITKCore/FITKLibInfo.h"
#include "FITK_Kernel/FITKCore/FITKThreadPool.h"
#include "FITK_Interface/FITKInterfaceModel/FITKStructuredMesh.h"
#include "FITK_Interface/FITKInterfaceModel/FITKUnstructuredMesh.h"
#include "FITK_Interface/FITKInterfaceModel/FITKComponentManager.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOReader.h"
#include "FITK_Component/FITKMeshIO/FITKMeshIOWriter.h"
#include <QThread>

FITKLIBINFOREGISTER(FITKMeshIO, FITKMESHIO_VERSION);

namespace IO
{
    FITKMeshIOInterface::FITKMeshIOInterface(QObject* parent) : QObject(parent)
    {
        m_filename = "";
        m_version = 0.0;
        m_listStructuredMesh = QList<Interface::FITKStructuredMesh*>();
        m_listUnstructuredMesh = QList<Interface::FITKUnstructuredMesh*>();
        m_listComponent = QList<Interface::FITKAbstractModelComponent*>();
        m_io = nullptr;
        m_runInThread = true;
        m_result = false;
    }

    FITKMeshIOInterface::~FITKMeshIOInterface()
    {
        clear();
    }

    QString FITKMeshIOInterface::getComponentName()
    {
        return "FITKMeshIO";
    }

    bool FITKMeshIOInterface::exec(const int indexPort)
    {
        // 初始化线程执行结果
        m_result = false;

        // 等待线程执行结束
        Core::FITKThreadPool::getInstance()->wait();
        
        // 创建IO对象
        if (indexPort == 1) m_io = new FITKMeshIOReader(this, m_result);  // 读取
        else if (indexPort == 2) m_io = new FITKMeshIOWriter(this, m_result);  // 写出
        else
        {
            AppFrame::FITKMessageError(tr("Invalid port number!"));
            return m_result;
        }
        if (m_io == nullptr)
        {
            AppFrame::FITKMessageError(tr("Thread creation failed!"));
            return m_result;
        }

        // 文件名不能为空
        if (m_filename.isEmpty())
        {
            AppFrame::FITKMessageError(tr("Invalid file name!"));
            return m_result;
        }
        m_io->setFileName(m_filename);

        // 运行IO线程
        if (m_runInThread)
        {
            connect(m_io, &Interface::FITKAbstractIO::taskFinishedSig, this, &FITKMeshIOInterface::ioThreadFinishedSig);
            m_io->push2ThreadPool();
            QThread::msleep(100);
        }
        else
        {
            m_io->run();
            if (m_io) delete m_io;
            m_io = nullptr;
            emit ioThreadFinishedSig();
        }

        //参数传递完成，清空参数
        this->resetDataObjects();

        return m_result;
    }

    void FITKMeshIOInterface::setRunInThread(bool isRuninThread)
    {
        m_runInThread = isRuninThread;
    }

    bool FITKMeshIOInterface::isSuccess()
    {
        return m_result;
    }

    void FITKMeshIOInterface::setFileName(const QString& filename)
    {
        m_filename = filename;
    }

    QString FITKMeshIOInterface::getFileName() const
    {
        return m_filename;
    }

    void FITKMeshIOInterface::setVersion(const double version)
    {
        m_version = version;
    }

    double FITKMeshIOInterface::getVersion() const
    {
        return m_version;
    }
    
    void FITKMeshIOInterface::setStructuredMeshList(const QList<Interface::FITKStructuredMesh*>& list)
    {
        m_listStructuredMesh = list;
    }
    
    QList<Interface::FITKStructuredMesh*>& FITKMeshIOInterface::getStructuredMeshList()
    {
        return m_listStructuredMesh;
    }
    
    void FITKMeshIOInterface::setUnstructuredMeshList(const QList<Interface::FITKUnstructuredMesh*>& list)
    {
        m_listUnstructuredMesh = list;
    }
    
    QList<Interface::FITKUnstructuredMesh*>& FITKMeshIOInterface::getUnstructuredMeshList()
    {
        return m_listUnstructuredMesh;
    }

    void FITKMeshIOInterface::setComponentList(const QList<Interface::FITKAbstractModelComponent*>& list)
    {
        m_listComponent = list;
    }

    QList<Interface::FITKAbstractModelComponent*>& FITKMeshIOInterface::getComponentList()
    {
        return m_listComponent;
    }

    void FITKMeshIOInterface::clear()
    {
        m_filename.clear();
        m_version = 0.0;

        m_listStructuredMesh.clear();
        QList<Interface::FITKStructuredMesh*>().swap(m_listStructuredMesh);
        m_listUnstructuredMesh.clear();
        QList<Interface::FITKUnstructuredMesh*>().swap(m_listUnstructuredMesh);
        m_listComponent.clear();
        QList<Interface::FITKAbstractModelComponent*>().swap(m_listComponent);

        m_io = nullptr;
        m_runInThread = true;
        m_result = false;
    }

    void FITKMeshIOInterface::clearStructuredMesh()
    {
        qDeleteAll(m_listStructuredMesh);
        m_listStructuredMesh.clear();
        QList<Interface::FITKStructuredMesh*>().swap(m_listStructuredMesh);
    }

    void FITKMeshIOInterface::clearUnstructuredMesh()
    {
        qDeleteAll(m_listUnstructuredMesh);
        m_listUnstructuredMesh.clear();
        QList<Interface::FITKUnstructuredMesh*>().swap(m_listUnstructuredMesh);
    }

    void FITKMeshIOInterface::clearComponentList()
    {
        qDeleteAll(m_listComponent);
        m_listComponent.clear();
        QList<Interface::FITKAbstractModelComponent*>().swap(m_listComponent);
    }
}
