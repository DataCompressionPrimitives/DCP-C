#include "tpotobj.h"
#include "tpsplats.h"

#include "dcp/gfx/gslod.h"
#include "dcp/gfx/splatt.h"

#include <stdio.h>

#define SPLAT_LOD_CLUSTER_SIZE 32U

int main(int argc, char **argv)
{
    TeapotMesh mesh;
    DCP_GaussianSplat **splats;
    dcpSize splatCount;
    DCP_SplatCluster **clusters;
    dcpSize clusterCount;
    dcpSize clusterIndex;
    float reconstructed[3U * SPLAT_LOD_CLUSTER_SIZE];
    dcpSize childIndex;
    const DCP_GaussianSplat *child;
    float expected[3];
    dcpSize axis;
    float difference;
    int exact;
    DCP_SplatAttributeAtlas *atlas;
    DCP_SplatAttributeAtlas *forward;
    DCP_SplatAttributeAtlas *inverse;
    dcpSize width;
    dcpSize height;
    dcpSize channels;
    dcpSize pixels;
    float *originalPlane;
    float *restoredPlane;
    dcpSize channel;
    dcpSize index;
    double maxError;
    double doubleDifference;
    const DCP_Allocator *allocator;
    DCP_Status status;

    status = TeapotObjLoadDefault(&mesh, argc > 1 ? argv[1] : DCP_NULL);
    if (status != DCP_OK)
    {
        printf("Failed to load teapot.obj: %s\n", DCP_StatusString(status));
        return 1;
    }
    splats = DCP_NULL;
    splatCount = 0;
    status = ExampleSplatsCreate(mesh.vertices, mesh.vertexCount, &splats, &splatCount);
    if (status != DCP_OK)
    {
        TeapotMeshDestroy(&mesh);
        return 1;
    }
    clusters = DCP_NULL;
    clusterCount = 0;
    status =
        DCP_GaussianSplatBuildClusters((const DCP_GaussianSplat *const *)splats, splatCount,
                                       SPLAT_LOD_CLUSTER_SIZE, DCP_NULL, &clusters, &clusterCount);
    if (status != DCP_OK)
    {
        ExampleSplatsDestroy(splats, splatCount);
        TeapotMeshDestroy(&mesh);
        return 1;
    }
    exact = 1;
    for (clusterIndex = 0; exact != 0 && clusterIndex < clusterCount; clusterIndex++)
    {
        dcpSize childCount;

        childCount = DCP_SplatClusterChildCount(clusters[clusterIndex]);
        if (childCount > SPLAT_LOD_CLUSTER_SIZE)
        {
            exact = 0;
            break;
        }
        status = DCP_SplatClusterReconstructChildPositions(clusters[clusterIndex], reconstructed,
                                                           childCount * 3U);
        if (status != DCP_OK)
        {
            exact = 0;
            break;
        }
        for (childIndex = 0; exact != 0 && childIndex < childCount; childIndex++)
        {
            status = DCP_SplatClusterGetChild(clusters[clusterIndex], childIndex, &child);
            if (status != DCP_OK)
            {
                exact = 0;
                break;
            }
            status = DCP_GaussianSplatGetPosition(child, expected);
            if (status != DCP_OK)
            {
                exact = 0;
                break;
            }
            for (axis = 0; axis < 3U; axis++)
            {
                difference = expected[axis] - reconstructed[childIndex * 3U + axis];
                if (difference < 0.0f)
                {
                    difference = -difference;
                }
                if (difference > 1.0e-5f)
                {
                    exact = 0;
                    break;
                }
            }
        }
    }
    atlas = DCP_NULL;
    status = DCP_SplatAttributeAtlasFromSplats((const DCP_GaussianSplat *const *)splats, splatCount,
                                               DCP_NULL, &atlas);
    if (status != DCP_OK)
    {
        DCP_SplatClusterListDestroy(clusters, clusterCount);
        ExampleSplatsDestroy(splats, splatCount);
        TeapotMeshDestroy(&mesh);
        return 1;
    }
    forward = DCP_NULL;
    inverse = DCP_NULL;
    status = DCP_SplatAttributeAtlasWaveletForward(atlas, DCP_NULL, &forward);
    if (status == DCP_OK)
    {
        status = DCP_SplatAttributeAtlasWaveletInverse(forward, DCP_NULL, &inverse);
    }
    if (status != DCP_OK)
    {
        DCP_SplatAttributeAtlasDestroy(inverse);
        DCP_SplatAttributeAtlasDestroy(forward);
        DCP_SplatAttributeAtlasDestroy(atlas);
        DCP_SplatClusterListDestroy(clusters, clusterCount);
        ExampleSplatsDestroy(splats, splatCount);
        TeapotMeshDestroy(&mesh);
        return 1;
    }
    width = DCP_SplatAttributeAtlasWidth(atlas);
    height = DCP_SplatAttributeAtlasHeight(atlas);
    channels = DCP_SplatAttributeAtlasChannels(atlas);
    pixels = width * height;
    allocator = DCP_DefaultAllocator();
    originalPlane = (float *)DCP_AllocatorAllocate(allocator, pixels * sizeof(float));
    restoredPlane = (float *)DCP_AllocatorAllocate(allocator, pixels * sizeof(float));
    if (originalPlane == DCP_NULL || restoredPlane == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, originalPlane);
        DCP_AllocatorDeallocate(allocator, restoredPlane);
        DCP_SplatAttributeAtlasDestroy(inverse);
        DCP_SplatAttributeAtlasDestroy(forward);
        DCP_SplatAttributeAtlasDestroy(atlas);
        DCP_SplatClusterListDestroy(clusters, clusterCount);
        ExampleSplatsDestroy(splats, splatCount);
        TeapotMeshDestroy(&mesh);
        return 1;
    }
    maxError = 0.0;
    for (channel = 0; channel < channels; channel++)
    {
        status = DCP_SplatAttributeAtlasGetPlane(atlas, channel, originalPlane, pixels);
        if (status == DCP_OK)
        {
            status = DCP_SplatAttributeAtlasGetPlane(inverse, channel, restoredPlane, pixels);
        }
        if (status != DCP_OK)
        {
            break;
        }
        for (index = 0; index < pixels; index++)
        {
            doubleDifference = (double)originalPlane[index] - (double)restoredPlane[index];
            if (doubleDifference < 0.0)
            {
                doubleDifference = -doubleDifference;
            }
            if (doubleDifference > maxError)
            {
                maxError = doubleDifference;
            }
        }
    }
    printf("Teapot splat LOD: splats=%lu clusters=%lu atlas=%lux%lu residualsExact=%s "
           "waveletMaxError=%.6f\n",
           (unsigned long)splatCount, (unsigned long)clusterCount, (unsigned long)width,
           (unsigned long)height, exact != 0 ? "true" : "false", maxError);
    DCP_AllocatorDeallocate(allocator, originalPlane);
    DCP_AllocatorDeallocate(allocator, restoredPlane);
    DCP_SplatAttributeAtlasDestroy(inverse);
    DCP_SplatAttributeAtlasDestroy(forward);
    DCP_SplatAttributeAtlasDestroy(atlas);
    DCP_SplatClusterListDestroy(clusters, clusterCount);
    ExampleSplatsDestroy(splats, splatCount);
    TeapotMeshDestroy(&mesh);
    return status == DCP_OK && exact != 0 ? 0 : 1;
}
