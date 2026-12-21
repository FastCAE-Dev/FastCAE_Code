/*****************************************************************//**
 *
 * @file   FITKAbaqusAdaptorMaterial.h
 * @brief  Abaqus Material 适配器 用于读取INP过程中的Material解析。
 * @author fulipeng (flipengqd@yeah.net)
 * @date   2024-03-19
 *
 *********************************************************************/
#ifndef __FITKABAQUSADAPTORMATERIAL__H__
#define __FITKABAQUSADAPTORMATERIAL__H__

#include "FITKAbaqusAbstractAdaptor.h"
#include "FITK_Kernel/FITKAdaptor/FITKIOAdaptorFactory.h"

//前置声明
ForwardDeclarNS(Interface, FITKAbaMaterial)
typedef void(*FunctionPointer)();
namespace IO
{
    /**
     * @brief Abaqus Material 读写适配器
     * @author fulipeng (fulipengqd@yeah.net)
     * @date 2024-03-15
     */
    class FITKAbaqusIOINPAPI FITKAbaqusAdaptorMaterial : public FITKAbaqusAbstractAdaptor
    {
    public:
        explicit FITKAbaqusAdaptorMaterial() = default;
        ~FITKAbaqusAdaptorMaterial() = default;

        /**
         * @brief 获取适配器数据类型名
         * @return 适配器数据类型名
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-20
         */
        QString getAdaptorClass() override;
        /**
         * @brief 适配器读取
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-20
         */
        bool adaptR() override;
        /**
         * @brief 适配器写出
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-20
         */
        bool adaptW() override;
    private:
        /**
         * @brief     读取材料信息
         * @param[i]  keyword 关键字
         * @return    执行结果：true成功，false失败
         * @author    lilongyuan (lilongyuan@diso.cn)
         * @date      2025-07-08
         */
        bool readMaterial(QString keyword);
        /**
         * @brief     写出材料信息
         * @param[i]  keyword 关键字
         * @return    执行结果：true成功，false失败
         * @author    lilongyuan (lilongyuan@diso.cn)
         * @date      2025-07-08
         */
        bool writeMaterial(QString keyword);
        //后续按照类型拆分
        //bool readElasticType(Interface::FITKAbaMaterialElasticType t);
        /**
         * @brief 读取阻尼
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-18
         */
        bool readDamping();
        /**
         * @brief 写出阻尼
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-18
         */
        bool writeDamping();
    private:
        /**
         * @brief 材料数据
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-20
         */
        Interface::FITKAbaMaterial* _materialData{};
    };
    Register2FITKIOAdaptorFactory(INP, Interface::FITKAbaMaterial, FITKAbaqusAdaptorMaterial)
}
#endif
