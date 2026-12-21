/**
 *
 * @file    FITKMeshIOAdaptorSurface.h
 * @brief   FITKMeshIO组件表面适配器
 * @author  lilongyuan (lilongyuan@diso.cn)
 * @date    2026-01-23
 *
 */
#ifndef __FITK_MESH_IO_ADAPTOR_SURFACE_H__
#define __FITK_MESH_IO_ADAPTOR_SURFACE_H__

#include "FITK_Component/FITKMeshIO/FITKMeshIOAdaptorBase.h"

namespace Interface
{
    class FITKComponentManager;
    class FITKMeshSurfaceNode;
    class FITKMeshSurfaceElement;
}

namespace Adaptor
{
    /**
     * @brief   FITKMeshIO组件表面适配器类
     * @author  lilongyuan (lilongyuan@diso.cn)
     * @date    2026-01-23
     */
    class FITKMeshIOAdaptorSurface : public FITKMeshIOAdaptorBase
    {
    public:
        /**
         * @brief   构造函数（默认）
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-23
         */
        explicit FITKMeshIOAdaptorSurface() = default;
        /**
         * @brief   析构函数（默认）
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-23
         */
        virtual ~FITKMeshIOAdaptorSurface() = default;
    public:
        /**
         * @brief   适配器读取数据
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-23
         */
        virtual bool adaptR() override;
        /**
         * @brief   适配器写入数据
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-23
         */
        virtual bool adaptW() override;
    private:
        /**
         * @brief   读取节点表面
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   map [in] FITKMeshIO组件ID映射表
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-10
         */
        bool readNodeSurface(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map);
        /**
         * @brief   读取节点表面数据
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   map [in] FITKMeshIO组件ID映射表
         * @param   surface [in] 节点表面
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-10
         */
        bool readNodeSurfaceData(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map, Interface::FITKMeshSurfaceNode* surface);
        /**
         * @brief   读取单元表面
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   map [in] FITKMeshIO组件ID映射表
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-10
         */
        bool readElementSurface(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map);
        /**
         * @brief   读取单元表面数据
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   map [in] FITKMeshIO组件ID映射表
         * @param   surface [in] 单元表面
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-10
         */
        bool readElementSurfaceData(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map, Interface::FITKMeshSurfaceElement* surface);
        /**
         * @brief   写入节点表面
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   list [in] 节点表面列表
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool writeNodeSurface(IO::FITKHDF5FileTool* tool, H5::Group* group, const QList<Interface::FITKMeshSurfaceNode*>& list);
        /**
         * @brief   写入节点表面数据
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   surface [in] 节点表面
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool writeNodeSurfaceData(IO::FITKHDF5FileTool* tool, H5::Group* group, Interface::FITKMeshSurfaceNode* surface);
        /**
         * @brief   写入单元表面
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   list [in] 单元表面列表
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool writeElementSurface(IO::FITKHDF5FileTool* tool, H5::Group* group, const QList<Interface::FITKMeshSurfaceElement*>& list);
        /**
         * @brief   写入单元表面数据
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   surface [in] 单元表面集合
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool writeElementSurfaceData(IO::FITKHDF5FileTool* tool, H5::Group* group, Interface::FITKMeshSurfaceElement* surface);
    };
    Register2FITKIOAdaptorFactory("FITKMeshIO", "Surface", FITKMeshIOAdaptorSurface);
}
#endif  // __FITK_MESH_IO_ADAPTOR_SURFACE_H__
