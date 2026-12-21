#include "FITKMeshIOAdaptorMeshStructured.h"
#include "FITK_Interface/FITKInterfaceModel/FITKStructuredMesh.h"

namespace Adaptor
{
    bool FITKMeshIOAdaptorMeshStructured::adaptR()
    {
        return true;
    }

    bool FITKMeshIOAdaptorMeshStructured::adaptW()
    {
        return true;
    }
}