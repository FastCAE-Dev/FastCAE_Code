/*****************************************************************//**
 *
 * @file   FITKAbaqusAdaptorPart.h
 * @brief  Abaqus Part 适配器 用于读取INP过程中的Part解析。
 * @author fulipeng (flipengqd@yeah.net)
 * @date   2024-03-15
 *
 *********************************************************************/
#ifndef __FITKABAQUSADAPTORSET__H__
#define __FITKABAQUSADAPTORSET__H__

#include "FITKAbaqusAbstractAdaptor.h"
#include "FITK_Kernel/FITKAdaptor/FITKIOAdaptorFactory.h"

 //前置声明
ForwardDeclarNS(Interface, FITKModelSet);
ForwardDeclarNS(Interface, FITKComponentManager);
ForwardDeclarNS(AbaqusData, FITKAbaqusPart);
ForwardDeclarNS(AbaqusData, FITKDataCase);

namespace Interface {
    class FITKGeoToMeshMapper;
    class FITKAbaMeshPartVTK;
}

namespace IO
{

    /**
     * @brief Abaqus Set 读写适配器
     * @author fulipeng (fulipengqd@yeah.net)
     * @date 2024-03-15
     */
    class FITKAbaqusAdaptorSet : public FITKAbaqusAbstractAdaptor
    {
    public:
        explicit FITKAbaqusAdaptorSet() = default;
        ~FITKAbaqusAdaptorSet() = default;

        /**
         * @brief 获取适配器数据类型名
         * @return 适配器数据类型名
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-21
         */
        QString getAdaptorClass() override;

        /**
         * @brief 设置算例数据对象
         * @param caseData
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-25
         */
        void setCaseData(AbaqusData::FITKDataCase* caseData);
        /**
         * @brief    设置集合表面管理器
         * @param[i] setSurfMager               集合表面管理器
         * @author   BaGuijun (baguijun@163.com)
         * @date     2025-10-11
         */
        void setSetSurfManager(Interface::FITKComponentManager* setSurfMager);

        /**
         * @brief 适配器读取
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-21
         */
        bool adaptR() override;

        /**
         * @brief 适配器写出
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-21
         */
        bool adaptW() override;

        /**
         * @brief 写出set
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-04-23
         */
        bool writeSet(Interface::FITKModelSet* set);


        /**
         * @brief 获取实例名称
         * @return instance 名称 如果没有则返回空
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-21
         */
        QString getInstanceName();

        /**
         * @brief 是否是局部坐标系
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-05-27
         */
        bool isTransform();

    private:
        /**
         * @brief 写出连接器集合
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-07-02
         */
        bool writeConnectSet(Interface::FITKModelSet* set);
        /**
         * @brief    判断当前集合是否是几何集合
         * @param[i] isGeoSet                   是否是几何集合
         * @param[i] sets                       几何类型
         * @return   bool                       是否有效
         * @author   BaGuijun (baguijun@163.com)
         * @date     2025-09-30
         */
        bool curSetIsGeoSet(bool& isGeoSet, QHash<int, QList<Interface::FITKModelSet*>>& sets);
        /**
         * @brief    获取所有的set
         * @return   QHash<int,QList<Interface::FITKModelSet*>> set集合
         * @author   BaGuijun (baguijun@163.com)
         * @date     2025-09-30
         */
        QHash<int, QList<Interface::FITKModelSet*>> getSets();
        /**
         * @brief    获取当前set的子级set
         * @param[i] set                        当前set
         * @param[i] result                     结果
         * @author   BaGuijun (baguijun@163.com)
         * @date     2025-09-30
         */
        void getSubSet(Interface::FITKModelSet* set, QHash<int, QList<Interface::FITKModelSet*>>& result);
        /**
         * @brief    书写几何集合
         * @param[i] setsOfType                 集合列表
         * @return   bool                       是否成功
         * @author   BaGuijun (baguijun@163.com)
         * @date     2025-09-30
         */
        bool writeGeoSets(const QHash<int, QList<Interface::FITKModelSet*>>& setsOfType);
        /**
         * @brief    书写几何集合
         * @param[i] meshID                     模型ID、网格点或网格单元ID
         * @param[i] isNode                     是否是节点
         * @author   BaGuijun (baguijun@163.com)
         * @date     2025-09-30
         */
        void writeGeoSets(const QHash<int, QList<int>>& meshID, bool isNode);
        /**
         * @brief    获取Set对应的Mesh
         * @param[i] set                                集合
         * @return   Interface::FITKAbaMeshPartVTK*     网格
         * @author   BaGuijun (baguijun@163.com)
         * @date     2025-09-30
         */
        Interface::FITKAbaMeshPartVTK* getMeshOfSet(Interface::FITKModelSet* set);
        /**
         * @brief    几何是否被表面用到
         * @return   bool                       是否
         * @author   BaGuijun (baguijun@163.com)
         * @date     2025-10-22
         */
        bool isSetCNS();
        /**
         * @brief    写出表面节点
         * @author   BaGuijun (baguijun@163.com)
         * @date     2025-10-22
         */
        void writeSetCNS();
    private:
        /**
         * @brief 算例数据
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-25
         */
        AbaqusData::FITKDataCase* _caseData{};

        /**
         * @brief 集合（Set）数据  NSet\ElSet
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-21
         */
        Interface::FITKModelSet* _setData{};

        /**
         * @brief instance名称，如果没有则为空
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-21
         */
        QString _instanceName;

        /**
         * @brief 是否是局部坐标系
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-05-27
         */
        bool _isTrans{ false };
        /**
         * @brief  集合表面管理器
         * @author BaGuijun (baguijun@163.com)
         * @date   2025-10-11
         */
        Interface::FITKComponentManager* _setSurfMager = nullptr;
    };

    Register2FITKIOAdaptorFactory(INP, Interface::FITKModelSet, FITKAbaqusAdaptorSet)

}

#endif
