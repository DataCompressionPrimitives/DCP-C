#include "tpotobj.h"
#include "tpsplats.h"

#include "dcp/gfx/gslod.h"
#include "dcp/media/xorfnt.h"

#include <stdio.h>
#include <string.h>

#define FOUNTAIN_CLUSTER_SIZE 512U
#define FOUNTAIN_SPATIAL_COMPONENTS 3U
#define FOUNTAIN_RESIDUAL_HEADER_BYTES 4U
#define FOUNTAIN_RESIDUAL_SYMBOL_OVERHEAD 3U
#define FOUNTAIN_SYMBOL_SEED (((dcpU64)0x7EUL << 32) | (dcpU64)0x4705BEEFUL)

typedef struct FountainPointSet
{
    int pointCount;
    int refinedClusters;
    double maxAbsError;
} FountainPointSet;

static void fountainPutU32(dcpU8 *destination, dcpU32 value)
{
    destination[0] = (dcpU8)((value >> 24) & 0xFFU);
    destination[1] = (dcpU8)((value >> 16) & 0xFFU);
    destination[2] = (dcpU8)((value >> 8) & 0xFFU);
    destination[3] = (dcpU8)(value & 0xFFU);
}

static void fountainPutFloat(dcpU8 *destination, float value)
{
    dcpU32 bits;

    bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    fountainPutU32(destination, bits);
}

static void fountainPutDouble(dcpU8 *destination, double value)
{
    dcpU64 bits;
    dcpU32 index;

    bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    for (index = 0; index < 8U; index++)
    {
        destination[index] = (dcpU8)((bits >> (56U - 8U * index)) & (dcpU64)0xFFU);
    }
}

static dcpU32 fountainGetU32(const dcpU8 *source)
{
    return ((dcpU32)source[0] << 24) | ((dcpU32)source[1] << 16) | ((dcpU32)source[2] << 8) |
           (dcpU32)source[3];
}

static float fountainGetFloat(const dcpU8 *source)
{
    dcpU32 bits;
    float value;

    bits = fountainGetU32(source);
    value = 0.0f;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static double fountainGetDouble(const dcpU8 *source)
{
    dcpU64 bits;
    double value;
    dcpU32 index;

    bits = 0;
    for (index = 0; index < 8U; index++)
    {
        bits = (bits << 8) | (dcpU64)source[index];
    }
    value = 0.0;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static void fountainSerializeParent(const DCP_SplatCluster *cluster, dcpU8 *block)
{
    const DCP_GaussianSplat *parent;
    float position[3];
    float scale[3];
    float harmonics[8];
    dcpU32 rotation;
    float opacity;
    dcpSize harmonicCount;
    dcpSize childCount;
    dcpSize offset;
    dcpSize index;

    parent = DCP_NULL;
    DCP_SplatClusterGetParent(cluster, &parent);
    DCP_GaussianSplatGetPosition(parent, position);
    DCP_GaussianSplatGetScale(parent, scale);
    DCP_GaussianSplatGetRotation(parent, &rotation);
    DCP_GaussianSplatGetOpacity(parent, &opacity);
    harmonicCount = DCP_GaussianSplatHarmonicCount(parent);
    if (harmonicCount > 8U)
    {
        harmonicCount = 8U;
    }
    if (harmonicCount != 0)
    {
        DCP_GaussianSplatGetSphericalHarmonics(parent, harmonics, harmonicCount);
    }
    childCount = DCP_SplatClusterChildCount(cluster);
    offset = 0;
    for (index = 0; index < FOUNTAIN_SPATIAL_COMPONENTS; index++)
    {
        fountainPutFloat(block + offset, position[index]);
        offset += 4U;
    }
    for (index = 0; index < FOUNTAIN_SPATIAL_COMPONENTS; index++)
    {
        fountainPutFloat(block + offset, scale[index]);
        offset += 4U;
    }
    fountainPutU32(block + offset, rotation);
    offset += 4U;
    fountainPutFloat(block + offset, opacity);
    offset += 4U;
    fountainPutU32(block + offset, (dcpU32)childCount);
    offset += 4U;
    fountainPutU32(block + offset, (dcpU32)harmonicCount);
    offset += 4U;
    for (index = 0; index < harmonicCount; index++)
    {
        fountainPutFloat(block + offset, harmonics[index]);
        offset += 4U;
    }
}

static void fountainSerializeResiduals(const DCP_SplatCluster *cluster, dcpU8 *block)
{
    const DCP_GaussianSplat *parent;
    float parentPosition[3];
    dcpSize childCount;
    dcpSize child;
    dcpSize axis;
    dcpSize offset;
    const DCP_GaussianSplat *childSplat;
    float childPosition[3];

    parent = DCP_NULL;
    DCP_SplatClusterGetParent(cluster, &parent);
    DCP_GaussianSplatGetPosition(parent, parentPosition);
    childCount = DCP_SplatClusterChildCount(cluster);
    fountainPutU32(block, (dcpU32)childCount);
    offset = FOUNTAIN_RESIDUAL_HEADER_BYTES;
    for (child = 0; child < childCount; child++)
    {
        childSplat = DCP_NULL;
        DCP_SplatClusterGetChild(cluster, child, &childSplat);
        DCP_GaussianSplatGetPosition(childSplat, childPosition);
        for (axis = 0; axis < FOUNTAIN_SPATIAL_COMPONENTS; axis++)
        {
            double residual;

            residual = (double)childPosition[axis] - (double)parentPosition[axis];
            fountainPutDouble(block + offset, residual);
            offset += 8U;
        }
    }
}

static int fountainEvaluate(const dcpU8 *blocks, const dcpU8 *present, DCP_SplatCluster **clusters,
                            dcpSize clusterCount, dcpSize blockSize, FountainPointSet *out)
{
    dcpSize cluster;
    dcpSize points;
    dcpSize refined;
    double maxAbsError;
    const dcpU8 *parentBlock;
    double parentPosition[3];
    dcpU32 childCount;
    const dcpU8 *residualBlock;
    dcpU32 residualCount;
    dcpSize expectedCount;
    dcpSize availableCount;
    dcpSize child;
    dcpSize axis;
    const DCP_GaussianSplat *childSplat;
    float expected[3];
    double reconstructed;
    double difference;
    dcpSize offset;

    points = 0;
    refined = 0;
    maxAbsError = 0.0;
    for (cluster = 0; cluster < clusterCount; cluster++)
    {
        if (present[cluster] == 0)
        {
            continue;
        }
        parentBlock = blocks + cluster * blockSize;
        for (axis = 0; axis < FOUNTAIN_SPATIAL_COMPONENTS; axis++)
        {
            parentPosition[axis] = (double)fountainGetFloat(parentBlock + axis * 4U);
        }
        childCount = fountainGetU32(parentBlock + 32U);
        if (present[clusterCount + cluster] == 0)
        {
            points++;
            continue;
        }
        residualBlock = blocks + (clusterCount + cluster) * blockSize;
        residualCount = fountainGetU32(residualBlock);
        expectedCount = DCP_SplatClusterChildCount(clusters[cluster]);
        if (residualCount != childCount || (dcpSize)residualCount != expectedCount)
        {
            return 0;
        }
        availableCount =
            (blockSize - FOUNTAIN_RESIDUAL_HEADER_BYTES) / (FOUNTAIN_SPATIAL_COMPONENTS * 8U);
        if ((dcpSize)residualCount > availableCount)
        {
            return 0;
        }
        for (child = 0; child < (dcpSize)residualCount; child++)
        {
            childSplat = DCP_NULL;
            DCP_SplatClusterGetChild(clusters[cluster], child, &childSplat);
            DCP_GaussianSplatGetPosition(childSplat, expected);
            for (axis = 0; axis < FOUNTAIN_SPATIAL_COMPONENTS; axis++)
            {
                offset = FOUNTAIN_RESIDUAL_HEADER_BYTES +
                         (child * FOUNTAIN_SPATIAL_COMPONENTS + axis) * 8U;
                reconstructed = parentPosition[axis] + fountainGetDouble(residualBlock + offset);
                difference = (double)expected[axis] - reconstructed;
                if (difference < 0.0)
                {
                    difference = -difference;
                }
                if (difference > maxAbsError)
                {
                    maxAbsError = difference;
                }
            }
            points++;
        }
        refined++;
    }
    out->pointCount = (int)points;
    out->refinedClusters = (int)refined;
    out->maxAbsError = maxAbsError;
    return 1;
}

int main(int argc, char **argv)
{
    TeapotMesh mesh;
    DCP_GaussianSplat **splats;
    dcpSize splatCount;
    DCP_SplatCluster **clusters;
    dcpSize clusterCount;
    dcpSize sourceBlockCount;
    dcpSize blockSize;
    dcpSize symbolCount;
    dcpU8 *source;
    DCP_XorFountainSymbols *symbols;
    DCP_XorFountainDecoder *decoder;
    dcpU8 *blocks;
    dcpU8 *present;
    dcpSize index;
    const DCP_XorFountainSymbol *symbol;
    dcpBool added;
    FountainPointSet parentPoints;
    FountainPointSet partialPoints;
    FountainPointSet fullPoints;
    FountainPointSet finalPoints;
    int exact;
    dcpSize block;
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
                                       FOUNTAIN_CLUSTER_SIZE, DCP_NULL, &clusters, &clusterCount);
    if (status != DCP_OK)
    {
        ExampleSplatsDestroy(splats, splatCount);
        TeapotMeshDestroy(&mesh);
        return 1;
    }
    sourceBlockCount = clusterCount * 2U;
    blockSize = FOUNTAIN_RESIDUAL_HEADER_BYTES +
                FOUNTAIN_CLUSTER_SIZE * FOUNTAIN_SPATIAL_COMPONENTS * (dcpSize)sizeof(double);
    symbolCount = sourceBlockCount * FOUNTAIN_RESIDUAL_SYMBOL_OVERHEAD;
    allocator = DCP_DefaultAllocator();
    source = (dcpU8 *)DCP_AllocatorAllocate(allocator, sourceBlockCount * blockSize);
    blocks = (dcpU8 *)DCP_AllocatorAllocate(allocator, sourceBlockCount * blockSize);
    present = (dcpU8 *)DCP_AllocatorAllocate(allocator, sourceBlockCount);
    if (source == DCP_NULL || blocks == DCP_NULL || present == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, source);
        DCP_AllocatorDeallocate(allocator, blocks);
        DCP_AllocatorDeallocate(allocator, present);
        DCP_SplatClusterListDestroy(clusters, clusterCount);
        ExampleSplatsDestroy(splats, splatCount);
        TeapotMeshDestroy(&mesh);
        return 1;
    }
    memset(source, 0, sourceBlockCount * blockSize);
    for (index = 0; index < clusterCount; index++)
    {
        fountainSerializeParent(clusters[index], source + index * blockSize);
        fountainSerializeResiduals(clusters[index], source + (clusterCount + index) * blockSize);
    }
    symbols = DCP_NULL;
    status = DCP_XorFountainEncode(source, sourceBlockCount * blockSize, blockSize, symbolCount,
                                   FOUNTAIN_SYMBOL_SEED, &symbols, DCP_NULL);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, source);
        DCP_AllocatorDeallocate(allocator, blocks);
        DCP_AllocatorDeallocate(allocator, present);
        DCP_SplatClusterListDestroy(clusters, clusterCount);
        ExampleSplatsDestroy(splats, splatCount);
        TeapotMeshDestroy(&mesh);
        return 1;
    }
    decoder = DCP_NULL;
    status = DCP_XorFountainDecoderCreate(&decoder, sourceBlockCount, blockSize, DCP_NULL);
    if (status != DCP_OK)
    {
        DCP_XorFountainSymbolsDestroy(symbols);
        DCP_AllocatorDeallocate(allocator, source);
        DCP_AllocatorDeallocate(allocator, blocks);
        DCP_AllocatorDeallocate(allocator, present);
        DCP_SplatClusterListDestroy(clusters, clusterCount);
        ExampleSplatsDestroy(splats, splatCount);
        TeapotMeshDestroy(&mesh);
        return 1;
    }
    for (index = 0; status == DCP_OK && index < clusterCount; index++)
    {
        symbol = DCP_XorFountainSymbolsGet(symbols, index);
        status = DCP_XorFountainDecoderAddSymbol(decoder, symbol, &added);
    }
    if (status == DCP_OK)
    {
        status = DCP_XorFountainDecoderDecodePartial(decoder, blocks, sourceBlockCount * blockSize,
                                                     present, sourceBlockCount);
    }
    if (status != DCP_OK ||
        !fountainEvaluate(blocks, present, clusters, clusterCount, blockSize, &parentPoints))
    {
        return 1;
    }
    for (index = clusterCount; status == DCP_OK && index < clusterCount + 2U; index++)
    {
        symbol = DCP_XorFountainSymbolsGet(symbols, index);
        status = DCP_XorFountainDecoderAddSymbol(decoder, symbol, &added);
    }
    if (status == DCP_OK)
    {
        status = DCP_XorFountainDecoderDecodePartial(decoder, blocks, sourceBlockCount * blockSize,
                                                     present, sourceBlockCount);
    }
    if (status != DCP_OK ||
        !fountainEvaluate(blocks, present, clusters, clusterCount, blockSize, &partialPoints))
    {
        return 1;
    }
    for (index = clusterCount + 2U; status == DCP_OK && index < sourceBlockCount; index++)
    {
        symbol = DCP_XorFountainSymbolsGet(symbols, index);
        status = DCP_XorFountainDecoderAddSymbol(decoder, symbol, &added);
    }
    if (status == DCP_OK)
    {
        status = DCP_XorFountainDecoderDecodePartial(decoder, blocks, sourceBlockCount * blockSize,
                                                     present, sourceBlockCount);
    }
    if (status != DCP_OK ||
        !fountainEvaluate(blocks, present, clusters, clusterCount, blockSize, &fullPoints))
    {
        return 1;
    }
    for (index = sourceBlockCount; status == DCP_OK && index < symbolCount; index++)
    {
        symbol = DCP_XorFountainSymbolsGet(symbols, index);
        status = DCP_XorFountainDecoderAddSymbol(decoder, symbol, &added);
    }
    if (status == DCP_OK)
    {
        status = DCP_XorFountainDecoderDecodePartial(decoder, blocks, sourceBlockCount * blockSize,
                                                     present, sourceBlockCount);
    }
    if (status != DCP_OK ||
        !fountainEvaluate(blocks, present, clusters, clusterCount, blockSize, &finalPoints))
    {
        return 1;
    }
    exact = finalPoints.pointCount == (int)splatCount && finalPoints.maxAbsError == 0.0;
    for (block = 0; exact != 0 && block < sourceBlockCount; block++)
    {
        if (present[block] == 0 ||
            memcmp(blocks + block * blockSize, source + block * blockSize, blockSize) != 0)
        {
            exact = 0;
        }
    }
    printf("Teapot splat fountain: splats=%lu clusters=%lu blocks=%lu symbols=%lu blockSize=%lu "
           "parents=%d pts, +2 residuals=%d pts/%d refined, full=%d pts maxErr=%.1f exact=%s\n",
           (unsigned long)splatCount, (unsigned long)clusterCount, (unsigned long)sourceBlockCount,
           (unsigned long)symbolCount, (unsigned long)blockSize, parentPoints.pointCount,
           partialPoints.pointCount, partialPoints.refinedClusters, fullPoints.pointCount,
           fullPoints.maxAbsError, exact != 0 ? "true" : "false");
    DCP_XorFountainDecoderDestroy(decoder);
    DCP_XorFountainSymbolsDestroy(symbols);
    DCP_AllocatorDeallocate(allocator, source);
    DCP_AllocatorDeallocate(allocator, blocks);
    DCP_AllocatorDeallocate(allocator, present);
    DCP_SplatClusterListDestroy(clusters, clusterCount);
    ExampleSplatsDestroy(splats, splatCount);
    TeapotMeshDestroy(&mesh);
    return exact != 0 ? 0 : 1;
}
