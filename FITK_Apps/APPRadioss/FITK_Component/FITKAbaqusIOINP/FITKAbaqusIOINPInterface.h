/**
 *
 * @file FITKAbaqusINPIOInterface.h
 * @brief abauqs的INP文件读取接口
 * @author fulipeng (flipengqd@yeah.net)
 * @date 2024-03-07
 *
 */

#ifndef  _FITKABAQUSINPIOINTERAFACE_H___
#define  _FITKABAQUSINPIOINTERAFACE_H___

#include <QObject>
#include "FITKAbaqusIOINPAPI.h"
#include "FITK_Kernel/FITKCore/FITKCoreMacros.h"
#include "FITK_Kernel/FITKCore/FITKAbstractObjectContainer.hpp"
#include "FITK_Kernel/FITKAppFramework/FITKComponentInterface.h"

ForwardDeclarNS(Core, FITKAbstractDataObject);
ForwardDeclarNS(Interface, FITKAbstractIO);

namespace IO
{

    /**
     * @brief INP 读取等级
     * @author fulipeng (fulipengqd@yeah.net)
     * @date 2024-02-27
     */
    enum INPReadLevel
    {
        ReadPart = 1,      ///<  仅读取部件
        ReadAssembly = 2,  ///<  仅读取部件和装配体
        ReadALL = 4        ///<  读取整个模型
    };


    /**
     * @brief abauqs的INP文件读取接口
     * @author fulipeng (fulipengqd@yeah.net)
     * @date 2024-03-12
     */
    class FITKAbaqusIOINPAPI FITKAbaqusINPIO : public QObject,
        public AppFrame::FITKComponentInterface
    {
        Q_OBJECT
    public:
        using AppFrame::FITKComponentInterface::FITKComponentInterface;
        virtual ~FITKAbaqusINPIO() = default;

        /**
         * @brief 设置读取等级，只在读取时生效，写出时不生效,默认读取全部信息
         * @param level 等级
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-11
         */
        void setReadLevel(INPReadLevel level = ReadALL);

        /**
         * @brief 设置文件名称
         * @param fileName 文件名称
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-15
         */
        void setFileName(const QString& fileName);

        /**
        * @brief 获取部件名称，不能重复  return "AbaqusINPIO"
        * @return QString
        * @author LiBaojun (libaojunqd@foxmail.com)
        * @date 2024-03-04
        */
        virtual QString getComponentName() override;

        /**
         * @brief 文件读写时的数据对象
         * @param dataObject 数据对象
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-07
         */
        void setDataObject(Core::FITKAbstractDataObject* dataObject);

        void setPartId(int id);

        /**
         * @brief 执行读取或写出
         * @param indexPort  1：读取 2：写出
         * @return
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-07
         */
        virtual bool exec(const int indexPort) override;
        /**
         * @brief 获取是否执行成功标记
         * @return bool
         * @author libaojun (libaojunqd@foxmail.com)
         * @date 2024-03-25
         */
        bool isSuccess();

        /**
         * @brief 是否在执行中
         * @return true 执行中 false未在执行
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-04-12
         */
        bool isRunning();
        /**
        * @brief 设置是否在独立的线程运行。默认true，为在独立线程执行
        * @param r 是否在独立线程运行
        * @author LiBaojun (libaojunqd@foxmail.com)
        * @date 2024-05-11
        */
        void setRunInThread(bool r = true);
        /**
         * @brief    设置Part的共面区域
         * @param[i] coplanes                   <PartId，共面区域>
         * @author   BaGuijun (baguijun@163.com)
         * @date     2026-01-28
         */
        void setCoplanesOfPart(QHash<int, QList<int>> coplanes);
    signals:
        /**
        * @brief 读取线程结束发送信号
        * @author LiBaojun (libaojunqd@foxmail.com)
        * @date 2024-03-04
        */
        void ioThreadFinishedSig();

    private slots:
        /**
       * @brief 读取线程结束处理槽函数
       * @author LiBaojun (libaojunqd@foxmail.com)
       * @date 2024-03-04
       */
        void ioThreadFinishedSlot();

    private:
        /**
        * @brief 文件名
        * @author fulipeng (fulipengqd@yeah.net)
        * @date 2024-03-07
        */
        QString _fileName{};

        /**
         * @brief 数据对象
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-07
         */
        Core::FITKAbstractDataObject* _dataObject{};

        /**
         * @brief 读取等级 默认读取整个模型
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-07
         */
        INPReadLevel _readLevel = ReadALL;

        /**
         * @brief 是否执行成功标记
         * @author libaojun (libaojunqd@foxmail.com)
         * @date 2024-03-25
         */
        bool _success{ false };
        /**
       * @brief 读写线程
       * @author LiBaojun (libaojunqd@foxmail.com)
       * @date 2024-03-04
       */
        Core::FITKAbstractObjectContainer<Interface::FITKAbstractIO> _io{nullptr};
//        Interface::FITKAbstractIO * io = nullptr;
        /**
       * @brief 是否在线程运行
       * @author LiBaojun (libaojunqd@foxmail.com)
       * @date 2024-03-04
       */
        bool _runInThread{ true };

        int _PartId{-1};
        /**
         * @brief  共面区域<PartId，共面区域>
         * @author BaGuijun (baguijun@163.com)
         * @date   2026-01-28
         */
        QHash<int, QList<int>> _coplanes = {};
    };
}


#endif // 