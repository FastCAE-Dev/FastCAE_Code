/**
 *
 * @file    FITKMeshIOAPI.h
 * @brief   FITKMeshIO组件接口宏定义
 * @author  lilongyuan (lilongyuan@diso.cn)
 * @date    2026-01-20
 *
 */
#ifndef __FITK_MESH_IO_API_H__
#define __FITK_MESH_IO_API_H__

#include <QtCore/QtGlobal>

#ifdef FITKMeshIO_API
#define FITKMESHIOAPI Q_DECL_EXPORT
#else
#define FITKMESHIOAPI Q_DECL_IMPORT
#endif

#ifndef FITKMESHIO_VERSION
#define FITKMESHIO_VERSION "1.0.0"
#endif  // FITKMESHIO_VERSION

#endif  // __FITK_MESH_IO_API_H__
