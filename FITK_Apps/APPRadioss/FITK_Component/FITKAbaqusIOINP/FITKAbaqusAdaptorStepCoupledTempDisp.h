/**********************************************************************
 * @file   FITKAbaqusAdaptorStepCoupledTempDisp.h
 * @brief  Abaqus Step 适配器 用于读取INP过程中的Step解析。
 * @author liuzhonghua (liuzhonghuaszch@163.com)
 * @date   2025-11-25
 *********************************************************************/
#ifndef __FITKABAQUSADAPTORSTEPCOUPLEDTEMPDISP__H__
#define __FITKABAQUSADAPTORSTEPCOUPLEDTEMPDISP__H__

#include "FITKAbaqusAbstractAdaptor.h"
#include "FITK_Kernel/FITKAdaptor/FITKIOAdaptorFactory.h"

 //前置声明
ForwardDeclarNS(AbaqusData, FITKDataCase)
ForwardDeclarNS(Interface, FITKAbaStepManager)
ForwardDeclarNS(Interface, FITKAbaStepCoupledTempDisp)

namespace IO
{
    /**
     * @brief  Abaqus Step 读写适配器
     * @author liuzhonghua (liuzhonghuaszch@163.com)
     * @date   2025-11-25
     */
    class FITKAbaqusAdaptorStepCoupledTempDisp : public FITKAbaqusAbstractAdaptor
    {
    public:
        explicit FITKAbaqusAdaptorStepCoupledTempDisp() = default;
        ~FITKAbaqusAdaptorStepCoupledTempDisp() = default;

        /**
         * @brief  获取适配器数据类型名
         * @return QString 适配器数据类型名
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date   2025-11-25
         */
        QString getAdaptorClass() override;

        /**
         * @brief    设置算例数据对象
         * @param[i] caseData 算例数据对象
         * @author   liuzhonghua (liuzhonghuaszch@163.com)
         * @date     2025-11-25
         */
        void setCaseData(AbaqusData::FITKDataCase* caseData);

        /**
         * @brief  适配器读取
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date   2025-11-25
         */
        bool adaptR() override;

        /**
         * @brief  适配器写出
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date   2025-11-25
         */
        bool adaptW() override;


    private:

    private:

        /**
         * @brief  分析步（Step）数据
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date   2025-11-25
         */
        Interface::FITKAbaStepCoupledTempDisp* _stepData{};

        /**
         * @brief  算例数据
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date   2025-11-25
         */
        AbaqusData::FITKDataCase* _caseData{};

    };

    Register2FITKIOAdaptorFactory(INP, Interface::FITKAbaStepCoupledTempDisp, FITKAbaqusAdaptorStepCoupledTempDisp)
}

#endif