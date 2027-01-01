#ifndef EXAMPLE_TPOTOBJ_H
#define EXAMPLE_TPOTOBJ_H

#include "dcp/dcp.h"

typedef struct TeapotMesh
{
    double *vertices;
    dcpSize vertexCount;
    dcpI32 *faces;
    dcpSize triangleCount;
    dcpSize faceCount;
} TeapotMesh;

DCP_Status TeapotObjLoadFile(TeapotMesh *mesh, const char *path);
DCP_Status TeapotObjLoadDefault(TeapotMesh *mesh, const char *overridePath);
void TeapotMeshDestroy(TeapotMesh *mesh);

#endif
