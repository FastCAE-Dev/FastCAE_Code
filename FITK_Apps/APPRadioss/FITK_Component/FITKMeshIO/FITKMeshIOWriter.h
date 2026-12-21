/**
 *
 * @file    FITKMeshIOWriter.h
 * @brief   FITKMeshIO组件写入器
 * @author  lilongyuan (lilongyuan@diso.cn)
 * @date    2026-01-23
 *
 */
#ifndef __FITK_MESH_IO_WRITER_H__
#define __FITK_MESH_IO_WRITER_H__

#include "FITK_Interface/FITKInterfaceIO/FITKAbstractHDF5Writer.h"

namespace H5 { class Group; }

namespace IO
{
    class FITKMeshIOInterface;
    /**
     * @brief   FITKMeshIO组件写入器类
     * @author  lilongyuan (lilongyuan@diso.cn)
     * @date    2026-01-23
     */
    class FITKMeshIOWriter : public FITKAbstractHDF5Writer
    {
        Q_OBJECT
    public:
        /**
         * @brief   构造函数
         * @param   api [in] 对外接口
         * @param   isSuccess [in] 是否成功标志位
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-23
         */
        explicit FITKMeshIOWriter(IO::FITKMeshIOInterface* api, bool& isSuccess);
        /**
         * @brief   析构函数
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-23
         */
        virtual ~FITKMeshIOWriter();
    public:
        /**
         * @brief   打印控制台信息（重写基类）
         * @param   level [in] 日志等级：0-正常，1-警告，2-错误
         * @param   str [in] 信息
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-23
         */
        virtual void consoleMessage(int level, const QString& str) override {}
        /**
         * @brief   线程运行（重写基类）
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-23
         */
        virtual void run() override;
    private:
        /**
         * @brief   写入版本信息
         * @param   tool [in] HDF5辅助工具
         * @param   version [in] 版本号
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-06
         */
        bool writeVersion(IO::FITKHDF5FileTool* tool, double version);
        /**
         * @brief   写入非结构化网格数据
         * @param   tool [in] HDF5辅助工具
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-06
         */
        bool writeUnstructuredMesh(IO::FITKHDF5FileTool* tool);
        /**
         * @brief   写入结构化网格数据
         * @param   tool [in] HDF5辅助工具
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-06
         */
        bool writeStructuredMesh(IO::FITKHDF5FileTool* tool);
        /**
         * @brief   写入组件数据
         * @param   tool [in] HDF5辅助工具
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool writeComponent(IO::FITKHDF5FileTool* tool);
        /**
         * @brief   写入集合数据
         * @param   tool [in] HDF5辅助工具
         * @param   group [in] 组件组
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool writeSet(IO::FITKHDF5FileTool* tool, H5::Group* group);
        /**
         * @brief   写入表面数据
         * @param   tool [in] HDF5辅助工具
         * @param   group [in] 组件组
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool writeSurface(IO::FITKHDF5FileTool* tool, H5::Group* group);
    private:
        /**
         * @brief   对外接口
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-23
         */
        IO::FITKMeshIOInterface* m_api = nullptr;
        /**
         * @brief   是否成功标记位
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-23
         */
        bool& m_isSuccess;
    };
}
#endif  // __FITK_MESH_IO_WRITER_H__
