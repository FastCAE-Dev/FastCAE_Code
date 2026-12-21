/**
 *
 * @file    FITKMeshIOReader.h
 * @brief   FITKMeshIO组件读取器
 * @author  lilongyuan (lilongyuan@diso.cn)
 * @date    2026-01-25
 *
 */
#ifndef __FITK_MESH_IO_READER_H__
#define __FITK_MESH_IO_READER_H__

#include "FITK_Interface/FITKInterfaceIO/FITKAbstractHDF5Reader.h"

namespace FITKMeshIO { class FITKMeshIOIDMap; }
namespace Interface { class FITKAbstractModelComponent; }

namespace IO
{
    class FITKMeshIOInterface;
    /**
     * @brief   FITKMeshIO组件读取器类
     * @author  lilongyuan (lilongyuan@diso.cn)
     * @date    2026-01-25
     */
    class FITKMeshIOReader : public FITKAbstractHDF5Reader
    {
        Q_OBJECT
    public:
        /**
         * @brief   构造函数
         * @param   api [in] 对外接口
         * @param   isSuccess [in] 是否成功标志位
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-25
         */
        explicit FITKMeshIOReader(IO::FITKMeshIOInterface* api, bool& isSuccess);
        /**
         * @brief   析构函数
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-25
         */
        virtual ~FITKMeshIOReader();
    public:
        /**
         * @brief   打印控制台信息（重写基类）
         * @param   level [in] 日志等级：0-正常，1-警告，2-错误
         * @param   str [in] 信息
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-25
         */
        virtual void consoleMessage(int level, const QString& str) override {}
        /**
         * @brief   线程运行（重写基类）
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-25
         */
        virtual void run() override;
    private:
        /**
         * @brief   读取版本
         * @param   tool [in] HDF5辅助工具
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-06
         */
        bool readVersion(IO::FITKHDF5FileTool* tool);
        /**
         * @brief   读取非结构化网格
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-25
         */
        bool readUnstructuredMesh(IO::FITKHDF5FileTool* tool);
        /**
         * @brief   读取结构化网格
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-25
         */
        bool readStructuredMesh(IO::FITKHDF5FileTool* tool);
        /**
         * @brief   读取组件数据
         * @param   tool [in] HDF5辅助工具
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool readComponent(IO::FITKHDF5FileTool* tool);
        /**
         * @brief   读取集合数据
         * @param   tool [in] HDF5辅助工具
         * @param   group [in] 组件组
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool readSet(IO::FITKHDF5FileTool* tool, H5::Group* group);
        /**
         * @brief   读取表面数据
         * @param   tool [in] HDF5辅助工具
         * @param   group [in] 组件组
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool readSurface(IO::FITKHDF5FileTool* tool, H5::Group* group);
    private:
        /**
         * @brief   对外接口
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-25
         */
        IO::FITKMeshIOInterface* m_api = nullptr;
        /**
         * @brief   是否成功标记位
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-25
         */
        bool& m_isSuccess;
        /**
         * @brief   FITKMeshIO组件ID映射表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-11
         */
        FITKMeshIO::FITKMeshIOIDMap* m_idmap = nullptr;
        /**
         * @brief   集合列表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-10
         */
        QList<Interface::FITKAbstractModelComponent*> m_listComponent = {};
    };
}
#endif  // __FITK_MESH_IO_READER_H__
