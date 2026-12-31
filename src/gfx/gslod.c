#include "dcp/gfx/gslod.h"

#include "dcp/gfx/morton3d.h"

struct DCP_GaussianSplat
{
    const DCP_Allocator *allocator;
    float position[3];
    float scale[3];
    dcpU32 packedRotation;
    float opacity;
    float *sphericalHarmonics;
    dcpSize harmonicCount;
};

struct DCP_SplatCluster
{
    const DCP_Allocator *allocator;
    DCP_GaussianSplat *parent;
    const DCP_GaussianSplat **children;
    float *residuals;
    dcpSize childCount;
};

static DCP_Status dcpGslodSplatCreate(const float position[3], const float scale[3],
                                      dcpU32 packedRotation, float opacity,
                                      const float *sphericalHarmonics, dcpSize harmonicCount,
                                      const DCP_Allocator *allocator, DCP_GaussianSplat **out)
{
    const DCP_Allocator *selected;
    DCP_GaussianSplat *splat;
    dcpU32 index;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (position == DCP_NULL || scale == DCP_NULL || sphericalHarmonics == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (harmonicCount > ((dcpSize)-1) / sizeof(float))
    {
        return DCP_ERROR_OVERFLOW;
    }
    selected = allocator != DCP_NULL ? allocator : DCP_DefaultAllocator();
    splat =
        (DCP_GaussianSplat *)DCP_AllocatorAllocate(selected, (dcpSize)sizeof(DCP_GaussianSplat));
    if (splat == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    splat->allocator = selected;
    splat->packedRotation = packedRotation;
    splat->opacity = opacity;
    splat->harmonicCount = harmonicCount;
    splat->sphericalHarmonics = DCP_NULL;
    for (index = 0; index < 3; index++)
    {
        splat->position[index] = position[index];
        splat->scale[index] = scale[index];
    }
    if (harmonicCount > 0)
    {
        splat->sphericalHarmonics =
            (float *)DCP_AllocatorAllocate(selected, harmonicCount * sizeof(float));
        if (splat->sphericalHarmonics == DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, splat);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        for (index = 0; index < harmonicCount; index++)
        {
            splat->sphericalHarmonics[index] = sphericalHarmonics[index];
        }
    }
    *out = splat;
    return DCP_OK;
}

DCP_Status DCP_GaussianSplatCreate(const float position[3], const float scale[3],
                                   dcpU32 packedRotation, float opacity,
                                   const float *sphericalHarmonics, dcpSize harmonicCount,
                                   const DCP_Allocator *allocator, DCP_GaussianSplat **out)
{
    return dcpGslodSplatCreate(position, scale, packedRotation, opacity, sphericalHarmonics,
                               harmonicCount, allocator, out);
}

DCP_Status DCP_GaussianSplatDestroy(DCP_GaussianSplat *splat)
{
    if (splat == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    DCP_AllocatorDeallocate(splat->allocator, splat->sphericalHarmonics);
    DCP_AllocatorDeallocate(splat->allocator, splat);
    return DCP_OK;
}

dcpSize DCP_GaussianSplatHarmonicCount(const DCP_GaussianSplat *splat)
{
    return splat != DCP_NULL ? splat->harmonicCount : 0;
}

DCP_Status DCP_GaussianSplatGetPosition(const DCP_GaussianSplat *splat, float position[3])
{
    dcpU32 index;

    if (splat == DCP_NULL || position == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < 3; index++)
    {
        position[index] = splat->position[index];
    }
    return DCP_OK;
}

DCP_Status DCP_GaussianSplatGetScale(const DCP_GaussianSplat *splat, float scale[3])
{
    dcpU32 index;

    if (splat == DCP_NULL || scale == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < 3; index++)
    {
        scale[index] = splat->scale[index];
    }
    return DCP_OK;
}

DCP_Status DCP_GaussianSplatGetRotation(const DCP_GaussianSplat *splat, dcpU32 *packedRotation)
{
    if (splat == DCP_NULL || packedRotation == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *packedRotation = splat->packedRotation;
    return DCP_OK;
}

DCP_Status DCP_GaussianSplatGetOpacity(const DCP_GaussianSplat *splat, float *opacity)
{
    if (splat == DCP_NULL || opacity == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *opacity = splat->opacity;
    return DCP_OK;
}

DCP_Status DCP_GaussianSplatGetSphericalHarmonics(const DCP_GaussianSplat *splat,
                                                  float *sphericalHarmonics, dcpSize capacity)
{
    dcpSize index;

    if (splat == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (capacity < splat->harmonicCount)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    if (splat->harmonicCount > 0 && sphericalHarmonics == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < splat->harmonicCount; index++)
    {
        sphericalHarmonics[index] = splat->sphericalHarmonics[index];
    }
    return DCP_OK;
}

static dcpI32 dcpGslodQuantize(float value, float minimum, float maximum, dcpI32 maximumCoordinate)
{
    float span;
    float normalized;
    float scaled;

    span = maximum - minimum;
    if (span == 0.0f)
    {
        return 0;
    }
    normalized = (value - minimum) / span;
    scaled = normalized * (float)maximumCoordinate;
    if (!(scaled > 0.0f))
    {
        return 0;
    }
    scaled = scaled + 0.5f;
    if (scaled >= (float)maximumCoordinate)
    {
        return maximumCoordinate;
    }
    return (dcpI32)scaled;
}

DCP_Status DCP_GaussianSplatSortByMorton(const DCP_GaussianSplat *const *splats, dcpSize count,
                                         const DCP_GaussianSplat **sorted,
                                         const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    const DCP_GaussianSplat *splat;
    float minimum[3];
    float maximum[3];
    dcpI32 *coordinates;
    dcpSize *order;
    dcpSize index;
    dcpU32 axis;
    float value;
    DCP_Status status;

    if (splats == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (sorted == DCP_NULL && count > 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < count; index++)
    {
        if (splats[index] == DCP_NULL)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    if (count == 0)
    {
        return DCP_OK;
    }
    if (count > ((dcpSize)-1) / 3 || count * 3 > ((dcpSize)-1) / sizeof(dcpI32) ||
        count > ((dcpSize)-1) / sizeof(dcpSize))
    {
        return DCP_ERROR_OVERFLOW;
    }
    splat = splats[0];
    for (axis = 0; axis < 3; axis++)
    {
        minimum[axis] = splat->position[axis];
        maximum[axis] = splat->position[axis];
    }
    for (index = 0; index < count; index++)
    {
        splat = splats[index];
        for (axis = 0; axis < 3; axis++)
        {
            value = splat->position[axis];
            if (value < minimum[axis])
            {
                minimum[axis] = value;
            }
            if (value > maximum[axis])
            {
                maximum[axis] = value;
            }
        }
    }
    selected = allocator != DCP_NULL ? allocator : DCP_DefaultAllocator();
    coordinates = (dcpI32 *)DCP_AllocatorAllocate(selected, count * 3 * sizeof(dcpI32));
    order = (dcpSize *)DCP_AllocatorAllocate(selected, count * sizeof(dcpSize));
    if (coordinates == DCP_NULL || order == DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, coordinates);
        DCP_AllocatorDeallocate(selected, order);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < count; index++)
    {
        splat = splats[index];
        coordinates[index] = dcpGslodQuantize(splat->position[0], minimum[0], maximum[0],
                                              DCP_MORTON3D_MAXIMUM_COORDINATE);
        coordinates[count + index] = dcpGslodQuantize(splat->position[1], minimum[1], maximum[1],
                                                      DCP_MORTON3D_MAXIMUM_COORDINATE);
        coordinates[2 * count + index] = dcpGslodQuantize(
            splat->position[2], minimum[2], maximum[2], DCP_MORTON3D_MAXIMUM_COORDINATE);
    }
    status = DCP_Morton3DSortOrder(coordinates, coordinates + count, coordinates + 2 * count, count,
                                   order, selected);
    if (status == DCP_OK)
    {
        for (index = 0; index < count; index++)
        {
            sorted[index] = splats[order[index]];
        }
    }
    DCP_AllocatorDeallocate(selected, coordinates);
    DCP_AllocatorDeallocate(selected, order);
    return status;
}

static void dcpGslodClusterFree(DCP_SplatCluster *cluster)
{
    const DCP_Allocator *allocator;

    if (cluster == DCP_NULL)
    {
        return;
    }
    allocator = cluster->allocator;
    if (cluster->parent != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, cluster->parent->sphericalHarmonics);
        DCP_AllocatorDeallocate(allocator, cluster->parent);
    }
    DCP_AllocatorDeallocate(allocator, cluster->children);
    DCP_AllocatorDeallocate(allocator, cluster->residuals);
    DCP_AllocatorDeallocate(allocator, cluster);
}

static DCP_Status dcpGslodBuildCluster(const DCP_GaussianSplat *const *sorted, dcpSize start,
                                       dcpSize end, const DCP_Allocator *allocator,
                                       DCP_SplatCluster **out)
{
    const DCP_Allocator *selected;
    dcpSize count;
    dcpSize harmonicCount;
    dcpSize index;
    dcpSize harmonic;
    dcpU32 axis;
    double position[3];
    double scale[3];
    double opacity;
    double *harmonics;
    float parentPosition[3];
    float parentScale[3];
    float parentOpacity;
    float dummyHarmonic;
    float *parentHarmonics;
    DCP_GaussianSplat *parent;
    DCP_SplatCluster *cluster;
    const DCP_GaussianSplat *splat;
    DCP_Status status;

    *out = DCP_NULL;
    count = end - start;
    selected = allocator != DCP_NULL ? allocator : DCP_DefaultAllocator();
    harmonicCount = sorted[start]->harmonicCount;
    harmonics = DCP_NULL;
    parentHarmonics = DCP_NULL;
    if (harmonicCount > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (count > ((dcpSize)-1) / 3 || count * 3 > ((dcpSize)-1) / sizeof(float) ||
        count > ((dcpSize)-1) / sizeof(const DCP_GaussianSplat *))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (harmonicCount > 0)
    {
        if (harmonicCount > ((dcpSize)-1) / sizeof(float))
        {
            return DCP_ERROR_OVERFLOW;
        }
        harmonics = (double *)DCP_AllocatorAllocate(selected, harmonicCount * sizeof(double));
        parentHarmonics = (float *)DCP_AllocatorAllocate(selected, harmonicCount * sizeof(float));
        if (harmonics == DCP_NULL || parentHarmonics == DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, harmonics);
            DCP_AllocatorDeallocate(selected, parentHarmonics);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        for (harmonic = 0; harmonic < harmonicCount; harmonic++)
        {
            harmonics[harmonic] = 0.0;
        }
    }
    for (axis = 0; axis < 3; axis++)
    {
        position[axis] = 0.0;
        scale[axis] = 0.0;
    }
    opacity = 0.0;
    for (index = start; index < end; index++)
    {
        splat = sorted[index];
        if (splat->harmonicCount != harmonicCount)
        {
            DCP_AllocatorDeallocate(selected, harmonics);
            DCP_AllocatorDeallocate(selected, parentHarmonics);
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        for (axis = 0; axis < 3; axis++)
        {
            position[axis] += (double)splat->position[axis];
            scale[axis] += (double)splat->scale[axis];
        }
        opacity += (double)splat->opacity;
        for (harmonic = 0; harmonic < harmonicCount; harmonic++)
        {
            harmonics[harmonic] += (double)splat->sphericalHarmonics[harmonic];
        }
    }
    for (axis = 0; axis < 3; axis++)
    {
        parentPosition[axis] = (float)(position[axis] / (double)count);
        parentScale[axis] = (float)(scale[axis] / (double)count);
    }
    parentOpacity = (float)(opacity / (double)count);
    for (harmonic = 0; harmonic < harmonicCount; harmonic++)
    {
        parentHarmonics[harmonic] = (float)(harmonics[harmonic] / (double)count);
    }
    DCP_AllocatorDeallocate(selected, harmonics);
    dummyHarmonic = 0.0f;
    status = dcpGslodSplatCreate(
        parentPosition, parentScale, sorted[start]->packedRotation, parentOpacity,
        harmonicCount > 0 ? parentHarmonics : &dummyHarmonic, harmonicCount, selected, &parent);
    DCP_AllocatorDeallocate(selected, parentHarmonics);
    if (status != DCP_OK)
    {
        return status;
    }
    cluster =
        (DCP_SplatCluster *)DCP_AllocatorAllocate(selected, (dcpSize)sizeof(DCP_SplatCluster));
    if (cluster == DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, parent->sphericalHarmonics);
        DCP_AllocatorDeallocate(selected, parent);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    cluster->allocator = selected;
    cluster->parent = parent;
    cluster->childCount = count;
    cluster->children = (const DCP_GaussianSplat **)DCP_AllocatorAllocate(
        selected, count * sizeof(const DCP_GaussianSplat *));
    cluster->residuals = (float *)DCP_AllocatorAllocate(selected, count * 3 * sizeof(float));
    if (cluster->children == DCP_NULL || cluster->residuals == DCP_NULL)
    {
        dcpGslodClusterFree(cluster);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < count; index++)
    {
        splat = sorted[start + index];
        cluster->children[index] = splat;
        for (axis = 0; axis < 3; axis++)
        {
            cluster->residuals[index * 3 + axis] = splat->position[axis] - parentPosition[axis];
        }
    }
    *out = cluster;
    return DCP_OK;
}

DCP_Status DCP_GaussianSplatBuildClusters(const DCP_GaussianSplat *const *splats, dcpSize count,
                                          dcpSize clusterSize, const DCP_Allocator *allocator,
                                          DCP_SplatCluster ***clusters, dcpSize *clusterCount)
{
    const DCP_Allocator *selected;
    const DCP_GaussianSplat **sorted;
    DCP_SplatCluster **list;
    dcpSize totalClusters;
    dcpSize clusterIndex;
    dcpSize start;
    dcpSize remaining;
    dcpSize span;
    dcpSize end;
    dcpSize index;
    DCP_Status status;

    if (clusters == DCP_NULL || clusterCount == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *clusters = DCP_NULL;
    *clusterCount = 0;
    if (splats == DCP_NULL || clusterSize == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count == 0)
    {
        return DCP_OK;
    }
    if (count > ((dcpSize)-1) / sizeof(const DCP_GaussianSplat *) ||
        count > ((dcpSize)-1) / sizeof(DCP_SplatCluster *))
    {
        return DCP_ERROR_OVERFLOW;
    }
    totalClusters = (count - 1) / clusterSize + 1;
    if (totalClusters > ((dcpSize)-1) / sizeof(DCP_SplatCluster *))
    {
        return DCP_ERROR_OVERFLOW;
    }
    selected = allocator != DCP_NULL ? allocator : DCP_DefaultAllocator();
    sorted = (const DCP_GaussianSplat **)DCP_AllocatorAllocate(
        selected, count * sizeof(const DCP_GaussianSplat *));
    if (sorted == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_GaussianSplatSortByMorton(splats, count, sorted, selected);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(selected, sorted);
        return status;
    }
    list = (DCP_SplatCluster **)DCP_AllocatorAllocate(selected,
                                                      totalClusters * sizeof(DCP_SplatCluster *));
    if (list == DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, sorted);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < totalClusters; index++)
    {
        list[index] = DCP_NULL;
    }
    clusterIndex = 0;
    start = 0;
    while (start < count)
    {
        remaining = count - start;
        span = remaining < clusterSize ? remaining : clusterSize;
        end = start + span;
        status = dcpGslodBuildCluster(sorted, start, end, selected, &list[clusterIndex]);
        if (status != DCP_OK)
        {
            for (index = 0; index <= clusterIndex; index++)
            {
                dcpGslodClusterFree(list[index]);
            }
            DCP_AllocatorDeallocate(selected, list);
            DCP_AllocatorDeallocate(selected, sorted);
            return status;
        }
        clusterIndex++;
        start = end;
    }
    DCP_AllocatorDeallocate(selected, sorted);
    *clusters = list;
    *clusterCount = totalClusters;
    return DCP_OK;
}

DCP_Status DCP_SplatClusterListDestroy(DCP_SplatCluster **clusters, dcpSize clusterCount)
{
    const DCP_Allocator *allocator;
    dcpSize index;

    if (clusters == DCP_NULL)
    {
        return clusterCount == 0 ? DCP_OK : DCP_ERROR_INVALID_ARGUMENT;
    }
    if (clusterCount == 0)
    {
        return DCP_OK;
    }
    if (clusters[0] == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    allocator = clusters[0]->allocator;
    for (index = 0; index < clusterCount; index++)
    {
        dcpGslodClusterFree(clusters[index]);
    }
    DCP_AllocatorDeallocate(allocator, clusters);
    return DCP_OK;
}

DCP_Status DCP_SplatClusterGetParent(const DCP_SplatCluster *cluster,
                                     const DCP_GaussianSplat **parent)
{
    if (cluster == DCP_NULL || parent == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *parent = cluster->parent;
    return DCP_OK;
}

dcpSize DCP_SplatClusterChildCount(const DCP_SplatCluster *cluster)
{
    return cluster != DCP_NULL ? cluster->childCount : 0;
}

DCP_Status DCP_SplatClusterGetChild(const DCP_SplatCluster *cluster, dcpSize childIndex,
                                    const DCP_GaussianSplat **child)
{
    if (cluster == DCP_NULL || child == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (childIndex >= cluster->childCount)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *child = cluster->children[childIndex];
    return DCP_OK;
}

DCP_Status DCP_SplatClusterGetResidual(const DCP_SplatCluster *cluster, dcpSize childIndex,
                                       float residual[3])
{
    dcpU32 axis;

    if (cluster == DCP_NULL || residual == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (childIndex >= cluster->childCount)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (axis = 0; axis < 3; axis++)
    {
        residual[axis] = cluster->residuals[childIndex * 3 + axis];
    }
    return DCP_OK;
}

DCP_Status DCP_SplatClusterReconstructChildPositions(const DCP_SplatCluster *cluster,
                                                     float *positions, dcpSize capacity)
{
    dcpSize count;
    dcpSize index;
    dcpU32 axis;

    if (cluster == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    count = cluster->childCount * 3;
    if (capacity < count)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    if (count > 0 && positions == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < cluster->childCount; index++)
    {
        for (axis = 0; axis < 3; axis++)
        {
            positions[index * 3 + axis] =
                cluster->parent->position[axis] + cluster->residuals[index * 3 + axis];
        }
    }
    return DCP_OK;
}
