/**
 *
 * @file    FITKMeshIOIDMap.h
 * @brief   FITKMeshIO组件ID映射表
 * @author  lilongyuan (lilongyuan@diso.cn)
 * @date    2026-02-11
 *
 */
#ifndef __FITK_MESH_IO_ID_MAP_H__
#define __FITK_MESH_IO_ID_MAP_H__

#include <QHash>

namespace FITKMeshIO
{
    /**
     * @brief   FITKMeshIO组件ID映射表
     * @author  lilongyuan (lilongyuan@diso.cn)
     * @date    2026-02-11
     */
    class FITKMeshIOIDMap
    {
    public:
        /**
         * @brief   构造函数
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-11
         */
        explicit FITKMeshIOIDMap();
        /**
         * @brief   析构函数
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-11
         */
        virtual ~FITKMeshIOIDMap();
    public:
        /**
         * @brief   添加网格ID映射
         * @param   idOld [in] 旧ID
         * @param   idNew [in] 新ID
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        void addMeshID(int idOld, int idNew);
        /**
         * @brief   获取新网格ID
         * @param   idOld [in] 旧ID
         * @return  int 新ID
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        int getNewMeshID(int idOld);
        /**
         * @brief   添加集合ID映射
         * @param   idOld [in] 旧ID
         * @param   idNew [in] 新ID
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        void addSetID(int idOld, int idNew);
        /**
         * @brief   获取新集合ID
         * @param   idOld [in] 旧ID
         * @return  int 新ID
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        int getNewSetID(int idOld);
    private:
        /**
         * @brief   网格ID映射表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        QHash<int, int> m_hashMesh{};
        /**
         * @brief   集合ID映射表
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2026-02-09
         */
        QHash<int, int> m_hashSet{};
    };
}
#endif  // __FITK_MESH_IO_ID_MAP_H__
