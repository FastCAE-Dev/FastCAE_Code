/**
 *
 * @file    FITKMeshIOEnum.h
 * @brief   FITKMeshIO组件枚举
 * @author  lilongyuan (lilongyuan@diso.cn)
 * @date    2026-02-28
 *
 */
#ifndef __FITK_MESH_IO_ENUM_H__
#define __FITK_MESH_IO_ENUM_H__

#include "FITK_Component/FITKMeshIO/FITKMeshIOAPI.h"

namespace FITKMeshIO
{
    /**
    * @brief   表面索引枚举
    * @author  lilongyuan (lilongyuan@diso.cn)
    * @date    2026-02-28
    */
    enum FITKMESHIOAPI EnumSurfaceIndex
    {
        // Invalid 无效
        ESI_None   = 0,     ///< 无效
        // Surface 表面
        ESI_S1     = 1000,  ///< S1
        ESI_S2     = 1001,  ///< S2
        ESI_S3     = 1002,  ///< S3
        ESI_S4     = 1003,  ///< S4
        ESI_S5     = 1004,  ///< S5
        ESI_S6     = 1005,  ///< S6
        // Edge 边
        ESI_E1     = 2000,  ///< E1
        ESI_E2     = 2001,  ///< E2
        ESI_E3     = 2002,  ///< E3
        ESI_E4     = 2003,  ///< E4
        ESI_E5     = 2004,  ///< E5
        ESI_E6     = 2005,  ///< E6
        ESI_E7     = 2006,  ///< E7
        ESI_E8     = 2007,  ///< E8
        ESI_E9     = 2008,  ///< E9
        ESI_E10    = 2009,  ///< E10
        ESI_E11    = 2010,  ///< E11
        // Other 其他
        ESI_SPOS   = 3000,  ///< SPOS
        ESI_SNEG   = 3001,  ///< SNEG
        // Geo 几何
        ESI_GEO_SE = 5000,  ///< 几何壳面边
    };
}
#endif  // __FITK_MESH_IO_ENUM_H__
