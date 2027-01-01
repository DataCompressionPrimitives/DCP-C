#include "tpotobj.h"

#include "dcp/codes/for.h"
#include "dcp/gfx/morton3d.h"

#include <stdio.h>
#include <string.h>

#define TEAPOT_SCALE 1000000.0

static dcpI64 teapotRoundI64(double value)
{
    double shifted;
    dcpI64 truncated;

    if (!(value == value))
    {
        return 0;
    }
    shifted = value + 0.5;
    if (shifted >= 9223372036854775808.0)
    {
        return DCP_I64_MAX;
    }
    if (shifted <= -9223372036854775808.0)
    {
        return DCP_I64_MIN;
    }
    truncated = (dcpI64)shifted;
    if (shifted >= 0.0)
    {
        return truncated;
    }
    if ((double)truncated == shifted)
    {
        return truncated;
    }
    return truncated - 1;
}

static dcpI32 teapotQuantize(double value, double minimum, double maximum)
{
    double span;
    double normalized;
    dcpI64 rounded;
    dcpI32 maximumCoordinate;

    span = maximum - minimum;
    if (span == 0.0)
    {
        return 0;
    }
    maximumCoordinate = (1 << DCP_MORTON3D_BITS_PER_COORDINATE) - 1;
    normalized = (value - minimum) / span * (double)maximumCoordinate;
    rounded = teapotRoundI64(normalized);
    if (rounded < 0)
    {
        return 0;
    }
    if (rounded > (dcpI64)maximumCoordinate)
    {
        return maximumCoordinate;
    }
    return (dcpI32)rounded;
}

int main(int argc, char **argv)
{
    TeapotMesh mesh;
    const DCP_Allocator *allocator;
    dcpSize count;
    dcpI32 *mx;
    dcpI32 *my;
    dcpI32 *mz;
    dcpI32 *xs;
    dcpI32 *ys;
    dcpI32 *zs;
    dcpSize *order;
    double minimum[3];
    double maximum[3];
    dcpSize index;
    dcpI32 axis;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize compressedBytes;
    dcpSize rawBytes;
    dcpSize readCount;
    int exact;
    double saved;
    DCP_Status status;

    status = TeapotObjLoadDefault(&mesh, argc > 1 ? argv[1] : DCP_NULL);
    if (status != DCP_OK)
    {
        printf("Failed to load teapot.obj: %s\n", DCP_StatusString(status));
        return 1;
    }
    count = mesh.vertexCount;
    if (count == 0 || mesh.faces == DCP_NULL)
    {
        TeapotMeshDestroy(&mesh);
        return 1;
    }
    allocator = DCP_DefaultAllocator();
    mx = (dcpI32 *)DCP_AllocatorAllocate(allocator, count * sizeof(dcpI32));
    my = (dcpI32 *)DCP_AllocatorAllocate(allocator, count * sizeof(dcpI32));
    mz = (dcpI32 *)DCP_AllocatorAllocate(allocator, count * sizeof(dcpI32));
    xs = (dcpI32 *)DCP_AllocatorAllocate(allocator, count * sizeof(dcpI32));
    ys = (dcpI32 *)DCP_AllocatorAllocate(allocator, count * sizeof(dcpI32));
    zs = (dcpI32 *)DCP_AllocatorAllocate(allocator, count * sizeof(dcpI32));
    order = (dcpSize *)DCP_AllocatorAllocate(allocator, count * sizeof(dcpSize));
    output = DCP_NULL;
    input = DCP_NULL;
    exact = 0;
    if (mx == DCP_NULL || my == DCP_NULL || mz == DCP_NULL || xs == DCP_NULL || ys == DCP_NULL ||
        zs == DCP_NULL || order == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, mx);
        DCP_AllocatorDeallocate(allocator, my);
        DCP_AllocatorDeallocate(allocator, mz);
        DCP_AllocatorDeallocate(allocator, xs);
        DCP_AllocatorDeallocate(allocator, ys);
        DCP_AllocatorDeallocate(allocator, zs);
        DCP_AllocatorDeallocate(allocator, order);
        TeapotMeshDestroy(&mesh);
        return 1;
    }
    for (axis = 0; axis < 3; axis++)
    {
        minimum[axis] = mesh.vertices[axis];
        maximum[axis] = mesh.vertices[axis];
    }
    for (index = 0; index < count; index++)
    {
        for (axis = 0; axis < 3; axis++)
        {
            double value;

            value = mesh.vertices[index * 3U + (dcpSize)axis];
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
    for (index = 0; index < count; index++)
    {
        mx[index] = teapotQuantize(mesh.vertices[index * 3U], minimum[0], maximum[0]);
        my[index] = teapotQuantize(mesh.vertices[index * 3U + 1U], minimum[1], maximum[1]);
        mz[index] = teapotQuantize(mesh.vertices[index * 3U + 2U], minimum[2], maximum[2]);
    }
    status = DCP_Morton3DSortOrder(mx, my, mz, count, order, DCP_NULL);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    for (index = 0; index < count; index++)
    {
        dcpSize vertexIndex;

        vertexIndex = order[index] * 3U;
        xs[index] = (dcpI32)teapotRoundI64(mesh.vertices[vertexIndex] * TEAPOT_SCALE);
        ys[index] = (dcpI32)teapotRoundI64(mesh.vertices[vertexIndex + 1U] * TEAPOT_SCALE);
        zs[index] = (dcpI32)teapotRoundI64(mesh.vertices[vertexIndex + 2U] * TEAPOT_SCALE);
    }
    status = DCP_CreateByteArrayBitOutput(&output, allocator);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    status = DCP_ForWriteInts(output, xs, count, 256);
    if (status == DCP_OK)
    {
        status = DCP_ForWriteInts(output, ys, count, 256);
    }
    if (status == DCP_OK)
    {
        status = DCP_ForWriteInts(output, zs, count, 256);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(output);
    }
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    compressedBytes = DCP_BitOutputSize(output);
    status = DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output), compressedBytes);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    readCount = 0;
    status = DCP_ForReadInts(input, mx, count, &readCount);
    if (status == DCP_OK && readCount != count)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status == DCP_OK)
    {
        status = DCP_ForReadInts(input, my, count, &readCount);
    }
    if (status == DCP_OK && readCount != count)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status == DCP_OK)
    {
        status = DCP_ForReadInts(input, mz, count, &readCount);
    }
    if (status == DCP_OK && readCount != count)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    exact = 1;
    for (index = 0; index < count; index++)
    {
        if (mx[index] != xs[index] || my[index] != ys[index] || mz[index] != zs[index])
        {
            exact = 0;
            break;
        }
    }
    rawBytes = count * 3U * (dcpSize)sizeof(dcpI32);
    saved = 100.0 * (double)((dcpI64)rawBytes - (dcpI64)compressedBytes) / (double)rawBytes;
    printf("Utah teapot: vertices=%lu faces=%lu raw=%lu bytes FOR=%lu bytes saved=%.1f%% "
           "exact=%s\n",
           (unsigned long)count, (unsigned long)mesh.faceCount, (unsigned long)rawBytes,
           (unsigned long)compressedBytes, saved, exact != 0 ? "true" : "false");

cleanup:
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    DCP_AllocatorDeallocate(allocator, mx);
    DCP_AllocatorDeallocate(allocator, my);
    DCP_AllocatorDeallocate(allocator, mz);
    DCP_AllocatorDeallocate(allocator, xs);
    DCP_AllocatorDeallocate(allocator, ys);
    DCP_AllocatorDeallocate(allocator, zs);
    DCP_AllocatorDeallocate(allocator, order);
    TeapotMeshDestroy(&mesh);
    return status == DCP_OK && exact != 0 ? 0 : 1;
}
