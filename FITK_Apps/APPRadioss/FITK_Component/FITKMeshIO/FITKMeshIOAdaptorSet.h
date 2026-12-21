/**
 *
 * @file    FITKMeshIOAdaptorSet.h
 * @brief   FITKMeshIO组件集合适配器
 * @author  lilongyuan (lilongyuan@diso.cn)
 * @date    2026-02-09
 *
 */
#ifndef __FITK_MESH_IO_ADAPTOR_SET_H__
#define __FITK_MESH_IO_ADAPTOR_SET_H__

#include "FITK_Component/FITKMeshIO/FITKMeshIOAdaptorBase.h"

namespace Interface
{
    class FITKComponentManager;
    class FITKModelSet;
}

namespace Adaptor
{
    /**
     * @brief   FITKMeshIO组件集合适配器类
     * @author  lilongyuan (lilongyuan@diso.cn)
     * @date    2026-02-09
     */
    class FITKMeshIOAdaptorSet : public FITKMeshIOAdaptorBase
    {
    public:
        /**
         * @brief   构造函数（默认）
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        explicit FITKMeshIOAdaptorSet() = default;
        /**
         * @brief   析构函数（默认）
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        virtual ~FITKMeshIOAdaptorSet() = default;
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
         * @date    2026-02-09
         */
        virtual bool adaptW() override;
    private:
        /**
         * @brief   读取节点集合数据
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   map [in] FITKMeshIO组件ID映射表
         * @param   count [in] 数量
         * @return  QList<Interface::FITKModelSet*> 点集列表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        QList<Interface::FITKModelSet*> readNodeSet(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map, int count);
        /**
         * @brief   读取单元集合数据
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   map [in] FITKMeshIO组件ID映射表
         * @param   count [in] 数量
         * @return  QList<Interface::FITKModelSet*> 点集列表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-27
         */
        QList<Interface::FITKModelSet*> readElementSet(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map, int count);
        /**
         * @brief   读取混合集合数据
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   map [in] FITKMeshIO组件ID映射表
         * @param   count [in] 数量
         * @return  QList<Interface::FITKModelSet*> 点集列表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        QList<Interface::FITKModelSet*> readMixSet(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map, int count);
        /**
         * @brief   读取混合点集子集数据
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   map [in] FITKMeshIO组件ID映射表
         * @param   set [in] 集合
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-27
         */
        bool readMixChild(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map, Interface::FITKModelSet* set);
        /**
         * @brief   读取集合数据
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   map [in] FITKMeshIO组件ID映射表
         * @param   set [in] 集合
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool readSetData(IO::FITKHDF5FileTool* tool, H5::Group* group, FITKMeshIO::FITKMeshIOIDMap* map, Interface::FITKModelSet* set);
        /**
         * @brief   写入节点集合数据
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   list [in] 节点集合列表
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool writeNodeSet(IO::FITKHDF5FileTool* tool, H5::Group* group, const QList<Interface::FITKModelSet*>& list);
        /**
         * @brief   写入单元集合数据
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   list [in] 单元集合列表
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool writeElementSet(IO::FITKHDF5FileTool* tool, H5::Group* group, const QList<Interface::FITKModelSet*>& list);
        /**
         * @brief   写入混合集合数据
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   list [in] 混合集合列表
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool writeMixSet(IO::FITKHDF5FileTool* tool, H5::Group* group, const QList<Interface::FITKModelSet*>& list);
        /**
         * @brief   写入集合列表数据
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   list [in] 集合列表
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool writeSetList(IO::FITKHDF5FileTool* tool, H5::Group* group, const QList<Interface::FITKModelSet*>& list);
        /**
         * @brief   写入集合数据
         * @param   tool [in] 辅助工具
         * @param   group [in] 组
         * @param   set [in] 集合
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        bool writeSetData(IO::FITKHDF5FileTool* tool, H5::Group* group, Interface::FITKModelSet* set);
    };
    Register2FITKIOAdaptorFactory("FITKMeshIO", "Set", FITKMeshIOAdaptorSet);
}
#endif  // __FITK_MESH_IO_ADAPTOR_SET_H__
