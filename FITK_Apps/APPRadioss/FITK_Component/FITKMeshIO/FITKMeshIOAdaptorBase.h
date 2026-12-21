/**
 *
 * @file    FITKMeshIOAdaptorBase.h
 * @brief   FITKMeshIO组件适配器基类，提供FITKMeshIO组件适配器部分的通用接口
 * @author  lilongyuan (lilongyuan@diso.cn)
 * @date    2026-01-20
 *
 */
#ifndef __FITK_MESH_IO_ADAPTOR_BASE_H__
#define __FITK_MESH_IO_ADAPTOR_BASE_H__

#include "FITK_Kernel/FITKAdaptor/FITKAbstractIOAdaptor.h"
#include "FITK_Kernel/FITKAdaptor/FITKIOAdaptorFactory.h"

namespace H5 { class Group; }
namespace IO { class FITKHDF5FileTool; }
namespace FITKMeshIO { class FITKMeshIOIDMap; }
namespace Interface { class FITKAbstractModelComponent; }

namespace Adaptor
{
    /**
     * @brief   FITKMeshIO组件适配器基类
     * @author  lilongyuan (lilongyuan@diso.cn)
     * @date    2026-01-20
     */
    class FITKMeshIOAdaptorBase : public FITKAbstractIOAdaptor
    {
    public:
        /**
         * @brief   构造函数（默认）
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        explicit FITKMeshIOAdaptorBase();
        /**
         * @brief   析构函数
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        virtual ~FITKMeshIOAdaptorBase();
    public:
        /**
         * @brief   设置HDF5辅助工具
         * @param   tool [in] HDF5辅助工具
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-21
         */
        void setHDF5Tool(IO::FITKHDF5FileTool* tool);
        /**
         * @brief   获取HDF5辅助工具
         * @return  IO::FITKHDF5FileTool* HDF5辅助工具
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-21
         */
        IO::FITKHDF5FileTool* getHDF5Tool();
        /**
         * @brief   设置HDF5组
         * @param   group [in] HDF5组
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-21
         */
        void setHDF5Group(H5::Group* group);
        /**
         * @brief   获取HDF5组
         * @return  H5::Group* HDF5组
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-21
         */
        H5::Group* getHDF5Group();
        /**
         * @brief   设置FITKMeshIO组件ID映射表
         * @param   map [in] FITKMeshIO组件ID映射表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-11
         */
        void setFITKMeshIOIDMap(FITKMeshIO::FITKMeshIOIDMap* map);
        /**
         * @brief   获取FITKMeshIO组件ID映射表
         * @return  FITKMeshIO::FITKMeshIOIDMap* FITKMeshIO组件ID映射表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-11
         */
        FITKMeshIO::FITKMeshIOIDMap* getFITKMeshIOIDMap();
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
    protected:
        /**
         * @brief   打印正常信息
         * @param   message [in] 信息
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        void NORMAL(const QString& message);
        /**
         * @brief   打印警告信息
         * @param   message [in] 信息
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        void WARNING(const QString& message);
        /**
         * @brief   打印错误信息
         * @param   message [in] 信息
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-20
         */
        bool ERROR(const QString& message);
    private:
        /**
         * @brief   HDF5辅助工具
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-21
         */
        IO::FITKHDF5FileTool* m_tool{};
        /**
         * @brief   HDF5组
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-21
         */
        H5::Group* m_group{};
        /**
         * @brief   FITKMeshIO组件ID映射表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-06
         */
        FITKMeshIO::FITKMeshIOIDMap* m_idmap{};
        /**
         * @brief   组件列表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        QList<Interface::FITKAbstractModelComponent*> m_listComponent = {};
    };
}
#endif  // __FITK_MESH_IO_ADAPTOR_BASE_H__
