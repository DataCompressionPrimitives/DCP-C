#include "dcp/gfx/morton3d.h"

static dcpBool dcpMortonIsValidCoordinate(dcpI32 coordinate)
{
    return (coordinate >= 0 && coordinate <= DCP_MORTON3D_MAXIMUM_COORDINATE) ? DCP_TRUE
                                                                              : DCP_FALSE;
}

static dcpU64 dcpMortonEncodeValid(dcpI32 x, dcpI32 y, dcpI32 z)
{
    dcpU64 code;
    dcpU32 bit;
    dcpU32 shift;
    dcpU32 ux;
    dcpU32 uy;
    dcpU32 uz;

    code = 0;
    ux = (dcpU32)x;
    uy = (dcpU32)y;
    uz = (dcpU32)z;
    for (bit = 0; bit < DCP_MORTON3D_BITS_PER_COORDINATE; bit++)
    {
        shift = bit * 3U;
        code |= (dcpU64)((ux >> bit) & 1U) << shift;
        code |= (dcpU64)((uy >> bit) & 1U) << (shift + 1U);
        code |= (dcpU64)((uz >> bit) & 1U) << (shift + 2U);
    }
    return code;
}

DCP_Status DCP_Morton3DEncode(dcpI32 x, dcpI32 y, dcpI32 z, dcpU64 *code)
{
    if (code == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpMortonIsValidCoordinate(x) || !dcpMortonIsValidCoordinate(y) ||
        !dcpMortonIsValidCoordinate(z))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *code = dcpMortonEncodeValid(x, y, z);
    return DCP_OK;
}

DCP_Status DCP_Morton3DDecode(dcpU64 code, dcpI32 coordinates[3])
{
    dcpU32 bit;
    dcpU32 shift;
    dcpU32 x;
    dcpU32 y;
    dcpU32 z;

    if (coordinates == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((code & ((dcpU64)1 << 63)) != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    x = 0;
    y = 0;
    z = 0;
    for (bit = 0; bit < DCP_MORTON3D_BITS_PER_COORDINATE; bit++)
    {
        shift = bit * 3U;
        x |= (dcpU32)((code >> shift) & 1) << bit;
        y |= (dcpU32)((code >> (shift + 1U)) & 1) << bit;
        z |= (dcpU32)((code >> (shift + 2U)) & 1) << bit;
    }
    coordinates[0] = (dcpI32)x;
    coordinates[1] = (dcpI32)y;
    coordinates[2] = (dcpI32)z;
    return DCP_OK;
}

static void dcpMortonMergeSort(dcpSize *order, dcpU64 *keys, dcpSize *tempOrder, dcpU64 *tempKeys,
                               dcpSize start, dcpSize end)
{
    dcpSize middle;
    dcpSize left;
    dcpSize right;
    dcpSize write;

    if (end - start < 2)
    {
        return;
    }
    middle = start + (end - start) / 2;
    dcpMortonMergeSort(order, keys, tempOrder, tempKeys, start, middle);
    dcpMortonMergeSort(order, keys, tempOrder, tempKeys, middle, end);
    left = start;
    right = middle;
    write = start;
    while (left < middle && right < end)
    {
        if (keys[left] <= keys[right])
        {
            tempOrder[write] = order[left];
            tempKeys[write] = keys[left];
            write++;
            left++;
        }
        else
        {
            tempOrder[write] = order[right];
            tempKeys[write] = keys[right];
            write++;
            right++;
        }
    }
    while (left < middle)
    {
        tempOrder[write] = order[left];
        tempKeys[write] = keys[left];
        write++;
        left++;
    }
    while (right < end)
    {
        tempOrder[write] = order[right];
        tempKeys[write] = keys[right];
        write++;
        right++;
    }
    for (write = start; write < end; write++)
    {
        order[write] = tempOrder[write];
        keys[write] = tempKeys[write];
    }
}

DCP_Status DCP_Morton3DSortOrder(const dcpI32 *x, const dcpI32 *y, const dcpI32 *z, dcpSize count,
                                 dcpSize *order, const DCP_Allocator *allocator)
{
    const DCP_Allocator *usedAllocator;
    dcpU64 *keys;
    dcpSize *tempOrder;
    dcpU64 *tempKeys;
    dcpSize index;
    DCP_Status status;

    if (x == DCP_NULL || y == DCP_NULL || z == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count == 0)
    {
        return DCP_OK;
    }
    if (order == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count > ((dcpSize)-1) / sizeof(dcpU64) || count > ((dcpSize)-1) / sizeof(dcpSize))
    {
        return DCP_ERROR_OVERFLOW;
    }
    for (index = 0; index < count; index++)
    {
        if (!dcpMortonIsValidCoordinate(x[index]) || !dcpMortonIsValidCoordinate(y[index]) ||
            !dcpMortonIsValidCoordinate(z[index]))
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    usedAllocator = allocator != DCP_NULL ? allocator : DCP_DefaultAllocator();
    keys = (dcpU64 *)DCP_AllocatorAllocate(usedAllocator, count * sizeof(dcpU64));
    tempOrder = (dcpSize *)DCP_AllocatorAllocate(usedAllocator, count * sizeof(dcpSize));
    tempKeys = (dcpU64 *)DCP_AllocatorAllocate(usedAllocator, count * sizeof(dcpU64));
    if (keys == DCP_NULL || tempOrder == DCP_NULL || tempKeys == DCP_NULL)
    {
        DCP_AllocatorDeallocate(usedAllocator, keys);
        DCP_AllocatorDeallocate(usedAllocator, tempOrder);
        DCP_AllocatorDeallocate(usedAllocator, tempKeys);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < count; index++)
    {
        order[index] = index;
        keys[index] = dcpMortonEncodeValid(x[index], y[index], z[index]);
    }
    dcpMortonMergeSort(order, keys, tempOrder, tempKeys, 0, count);
    DCP_AllocatorDeallocate(usedAllocator, keys);
    DCP_AllocatorDeallocate(usedAllocator, tempOrder);
    DCP_AllocatorDeallocate(usedAllocator, tempKeys);
    status = DCP_OK;
    return status;
}
