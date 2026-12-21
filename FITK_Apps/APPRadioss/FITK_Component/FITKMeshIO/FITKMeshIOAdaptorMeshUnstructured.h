/**
 *
 * @file    FITKMeshIOAdaptorMeshUnstructured.h
 * @brief   FITKMeshIO组件非结构化网格适配器
 * @author  lilongyuan (lilongyuan@diso.cn)
 * @date    2026-01-22
 *
 */
#ifndef __FITK_MESH_IO_ADAPTOR_MESH_UNSTRUCTURED_H__
#define __FITK_MESH_IO_ADAPTOR_MESH_UNSTRUCTURED_H__

#include "FITK_Component/FITKMeshIO/FITKMeshIOAdaptorBase.h"

namespace Adaptor
{
    /**
     * @brief   FITKMeshIO组件非结构化网格适配器类
     * @author  lilongyuan (lilongyuan@diso.cn)
     * @date    2026-01-22
     */
    class FITKMeshIOAdaptorMeshUnstructured : public FITKMeshIOAdaptorBase
    {
    public:
        /**
         * @brief   构造函数（默认）
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-22
         */
        explicit FITKMeshIOAdaptorMeshUnstructured() = default;
        /**
         * @brief   析构函数（默认）
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-22
         */
        virtual ~FITKMeshIOAdaptorMeshUnstructured() = default;
    public:
        /**
         * @brief   适配器读取数据
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-22
         */
        virtual bool adaptR() override;
        /**
         * @brief   适配器写入数据
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-22
         */
        virtual bool adaptW() override;
    private:
        /**
         * @brief   读取非结构化网格信息
         * @param   tool [in] HDF5辅助工具
         * @param   group [in] 非结构化网格子组
         * @param   map [in] FITKMeshIO组件ID映射表
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool readUnstructuredMeshInfo(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map);
        /**
         * @brief   读取非结构化网格节点数据
         * @param   tool [in] HDF5辅助工具
         * @param   group [in] 非结构化网格子组
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool readUnstructuredMeshNode(IO::FITKHDF5FileTool* tool, H5::Group* group);
        /**
         * @brief   读取非结构化网格单元数据
         * @param   tool [in] HDF5辅助工具
         * @param   group [in] 非结构化网格子组
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool readUnstructuredMeshElement(IO::FITKHDF5FileTool* tool, H5::Group* group);
        /**
         * @brief   写入非结构化网格信息
         * @param   tool [in] HDF5辅助工具
         * @param   group [in] 非结构化网格子组
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-06
         */
        bool writeUnstructuredMeshInfo(IO::FITKHDF5FileTool* tool, H5::Group* group);
        /**
         * @brief   写入非结构化网格节点数据
         * @param   tool [in] HDF5辅助工具
         * @param   group [in] 非结构化网格子组
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-06
         */
        bool writeUnstructuredMeshNode(IO::FITKHDF5FileTool* tool, H5::Group* group);
        /**
         * @brief   写入非结构化网格单元数据
         * @param   tool [in] HDF5辅助工具
         * @param   group [in] 非结构化网格子组
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-06
         */
        bool writeUnstructuredMeshElement(IO::FITKHDF5FileTool* tool, H5::Group* group);
    };
    Register2FITKIOAdaptorFactory("FITKMeshIO", "UnstructuredMesh", FITKMeshIOAdaptorMeshUnstructured);
}
#endif  // __FITK_MESH_IO_ADAPTOR_MESH_UNSTRUCTURED_H__
