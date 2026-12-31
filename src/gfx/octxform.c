#include "dcp/gfx/octxform.h"

#include "dcp/gfx/octnorm.h"
#include "gfxstrm.h"

DCP_Status DCP_OctahedralNormalTransformForward(DCP_BitOutput *output, DCP_BitInput *input,
                                                dcpU64 count, dcpU32 bitsPerComponent)
{
    dcpU64 index;
    float x;
    float y;
    float z;
    dcpU32 packed;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (bitsPerComponent < DCP_OCTAHEDRAL_NORMAL_MINIMUM_BITS ||
        bitsPerComponent > DCP_OCTAHEDRAL_NORMAL_MAXIMUM_BITS)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < count; index++)
    {
        status = dcpGfxReadFloat(input, &x);
        if (status != DCP_OK)
        {
            return status;
        }
        status = dcpGfxReadFloat(input, &y);
        if (status != DCP_OK)
        {
            return status;
        }
        status = dcpGfxReadFloat(input, &z);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_OctahedralNormalPack(x, y, z, bitsPerComponent, &packed);
        if (status != DCP_OK)
        {
            return status;
        }
        status = dcpGfxWriteBigEndianInt(output, packed);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_OctahedralNormalTransformInverse(DCP_BitOutput *output, DCP_BitInput *input,
                                                dcpU64 count, dcpU32 bitsPerComponent)
{
    dcpU64 index;
    dcpU32 packed;
    float normal[3];
    dcpU32 axis;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (bitsPerComponent < DCP_OCTAHEDRAL_NORMAL_MINIMUM_BITS ||
        bitsPerComponent > DCP_OCTAHEDRAL_NORMAL_MAXIMUM_BITS)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < count; index++)
    {
        status = dcpGfxReadBigEndianInt(input, &packed);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_OctahedralNormalUnpack(packed, bitsPerComponent, normal);
        if (status != DCP_OK)
        {
            return status;
        }
        for (axis = 0; axis < 3; axis++)
        {
            status = dcpGfxWriteFloat(output, normal[axis]);
            if (status != DCP_OK)
            {
                return status;
            }
        }
    }
    return DCP_OK;
}
