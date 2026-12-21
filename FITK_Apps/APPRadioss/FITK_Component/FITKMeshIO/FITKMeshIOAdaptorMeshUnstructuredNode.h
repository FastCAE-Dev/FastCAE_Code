/**
 *
 * @file    FITKMeshIOAdaptorMeshUnstructuredNode.h
 * @brief   FITKMeshIO组件非结构化网格节点适配器
 * @author  lilongyuan (lilongyuan@diso.cn)
 * @date    2026-01-22
 *
 */
#ifndef __FITK_MESH_IO_ADAPTOR_MESH_UNSTRUCTURED_NODE_H__
#define __FITK_MESH_IO_ADAPTOR_MESH_UNSTRUCTURED_NODE_H__

#include "FITK_Component/FITKMeshIO/FITKMeshIOAdaptorBase.h"

namespace Adaptor
{
    /**
     * @brief   FITKMeshIO组件非结构化网格节点适配器类
     * @author  lilongyuan (lilongyuan@diso.cn)
     * @date    2026-01-22
     */
    class FITKMeshIOAdaptorMeshUnstructuredNode : public FITKMeshIOAdaptorBase
    {
    public:
        /**
         * @brief   构造函数（默认）
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-22
         */
        explicit FITKMeshIOAdaptorMeshUnstructuredNode() = default;
        /**
         * @brief   析构函数（默认）
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-22
         */
        virtual ~FITKMeshIOAdaptorMeshUnstructuredNode() = default;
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
    };
    Register2FITKIOAdaptorFactory("FITKMeshIO", "UnstructuredMeshNode", FITKMeshIOAdaptorMeshUnstructuredNode);
}
#endif  // __FITK_MESH_IO_ADAPTOR_MESH_UNSTRUCTURED_NODE_H__
