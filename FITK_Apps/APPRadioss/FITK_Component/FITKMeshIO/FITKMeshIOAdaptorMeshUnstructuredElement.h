/**
 *
 * @file    FITKMeshIOAdaptorMeshUnstructuredElement.h
 * @brief   FITKMeshIO组件非结构化网格单元适配器
 * @author  lilongyuan (lilongyuan@diso.cn)
 * @date    2026-01-22
 *
 */
#ifndef __FITK_MESH_IO_ADAPTOR_MESH_UNSTRUCTURED_ELEMENT_H__
#define __FITK_MESH_IO_ADAPTOR_MESH_UNSTRUCTURED_ELEMENT_H__

#include "FITK_Component/FITKMeshIO/FITKMeshIOAdaptorBase.h"
#include <QList>

namespace Interface { class FITKAbstractElement; }

namespace Adaptor
{
    /**
     * @brief   FITKMeshIO组件非结构化网格单元适配器类
     * @author  lilongyuan (lilongyuan@diso.cn)
     * @date    2026-01-22
     */
    class FITKMeshIOAdaptorMeshUnstructuredElement : public FITKMeshIOAdaptorBase
    {
    public:
        /**
         * @brief   构造函数（默认）
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-22
         */
        explicit FITKMeshIOAdaptorMeshUnstructuredElement() = default;
        /**
         * @brief   析构函数（默认）
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-22
         */
        virtual ~FITKMeshIOAdaptorMeshUnstructuredElement() = default;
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
         * @brief   读取单元
         * @param   tool [in] HDF5辅助工具
         * @param   group [in] 单元组
         * @param   data [in] 组件数据结构
         * @param   type [in] 单元类型
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-26
         */
        bool readElement(IO::FITKHDF5FileTool* tool, H5::Group* group, const QString& type);
        /**
         * @brief   读取单元数据
         * @param   tool [in] HDF5辅助工具
         * @param   group [in] 单元子组
         * @param   data [in] 组件数据结构
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-01-26
         */
        bool readElementData(IO::FITKHDF5FileTool* tool, H5::Group* group, const QString& type);
        /**
         * @brief   写入单元
         * @param   tool [in] HDF5辅助工具
         * @param   group [in] 单元组
         * @param   list [in] 单元列表
         * @param   type [in] 单元类型
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-06
         */
        bool writeElement(IO::FITKHDF5FileTool* tool, H5::Group* group, const QList<Interface::FITKAbstractElement*>& list, const QString& type);
        /**
         * @brief   写入单元数据
         * @param   tool [in] HDF5辅助工具
         * @param   group [in] 单元类型组
         * @param   list [in] 单元列表
         * @param   type [in] 单元类型
         * @return  bool 执行结果
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-06
         */
        bool writeElementData(IO::FITKHDF5FileTool* tool, H5::Group* group, const QList<Interface::FITKAbstractElement*>& list, const QString& type);
    };
    Register2FITKIOAdaptorFactory("FITKMeshIO", "UnstructuredMeshElement", FITKMeshIOAdaptorMeshUnstructuredElement);
}
#endif  // __FITK_MESH_IO_ADAPTOR_MESH_UNSTRUCTURED_ELEMENT_H__
