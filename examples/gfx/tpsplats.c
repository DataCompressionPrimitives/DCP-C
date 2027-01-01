#include "tpsplats.h"

DCP_Status ExampleSplatsCreate(const double *vertices, dcpSize vertexCount,
                               DCP_GaussianSplat ***splatsOut, dcpSize *countOut)
{
    const DCP_Allocator *allocator;
    DCP_GaussianSplat **splats;
    dcpSize index;
    float position[3];
    float scale[3];
    float harmonics[3];
    DCP_Status status;

    if (splatsOut == DCP_NULL || countOut == DCP_NULL || vertices == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *splatsOut = DCP_NULL;
    *countOut = 0;
    allocator = DCP_DefaultAllocator();
    splats = (DCP_GaussianSplat **)DCP_AllocatorAllocate(
        allocator, (vertexCount == 0 ? 1U : vertexCount) * sizeof(DCP_GaussianSplat *));
    if (splats == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < vertexCount; index++)
    {
        splats[index] = DCP_NULL;
    }
    scale[0] = 0.05f;
    scale[1] = 0.05f;
    scale[2] = 0.05f;
    for (index = 0; index < vertexCount; index++)
    {
        position[0] = (float)vertices[index * 3U];
        position[1] = (float)vertices[index * 3U + 1U];
        position[2] = (float)vertices[index * 3U + 2U];
        harmonics[0] = position[0];
        harmonics[1] = position[1];
        harmonics[2] = position[2];
        status = DCP_GaussianSplatCreate(position, scale, 0U, 0.8f, harmonics, 3U, allocator,
                                         &splats[index]);
        if (status != DCP_OK)
        {
            ExampleSplatsDestroy(splats, vertexCount);
            return status;
        }
    }
    *splatsOut = splats;
    *countOut = vertexCount;
    return DCP_OK;
}

void ExampleSplatsDestroy(DCP_GaussianSplat **splats, dcpSize count)
{
    const DCP_Allocator *allocator;
    dcpSize index;

    if (splats == DCP_NULL)
    {
        return;
    }
    allocator = DCP_DefaultAllocator();
    for (index = 0; index < count; index++)
    {
        if (splats[index] != DCP_NULL)
        {
            DCP_GaussianSplatDestroy(splats[index]);
        }
    }
    DCP_AllocatorDeallocate(allocator, splats);
}
