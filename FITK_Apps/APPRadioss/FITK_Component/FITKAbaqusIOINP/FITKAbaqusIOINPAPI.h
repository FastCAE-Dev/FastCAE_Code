/**
 *
 * @file FITKAbaqusIOINPAPI.h
 * @brief 声明接口
 * @author fulipeng (flipengqd@yeah.net)
 * @date 2024-03-15
 *
 */

#ifndef _FITKABAQUSIOINP_API_H_
#define _FITKABAQUSIOINP_API_H_

#include <QtCore/QtGlobal>


#if defined(FITKAbaqusIOINP_API)
#define FITKAbaqusIOINPAPI Q_DECL_EXPORT
#else
#define FITKAbaqusIOINPAPI Q_DECL_IMPORT
#endif

#ifndef FITKABAQUSIOINPVERSION
#define FITKABAQUSIOINPVERSION "1.0.0"
#endif

#endif // _FITKABAQUSIOINP_API_H_
