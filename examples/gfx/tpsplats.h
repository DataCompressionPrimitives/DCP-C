#ifndef EXAMPLE_TPSPLATS_H
#define EXAMPLE_TPSPLATS_H

#include "dcp/dcp.h"
#include "dcp/gfx/gslod.h"

DCP_Status ExampleSplatsCreate(const double *vertices, dcpSize vertexCount,
                               DCP_GaussianSplat ***splatsOut, dcpSize *countOut);
void ExampleSplatsDestroy(DCP_GaussianSplat **splats, dcpSize count);

#endif
