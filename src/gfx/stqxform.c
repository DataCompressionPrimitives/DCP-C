#include "dcp/gfx/stqxform.h"

#include "dcp/gfx/stquat.h"
#include "gfxstrm.h"

DCP_Status DCP_SmallestThreeQuaternionTransformForward(DCP_BitOutput *output, DCP_BitInput *input,
                                                       dcpU64 count)
{
    dcpU64 index;
    float x;
    float y;
    float z;
    float w;
    dcpU32 packed;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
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
        status = dcpGfxReadFloat(input, &w);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_SmallestThreeQuaternionPack(x, y, z, w, &packed);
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

DCP_Status DCP_SmallestThreeQuaternionTransformInverse(DCP_BitOutput *output, DCP_BitInput *input,
                                                       dcpU64 count)
{
    dcpU64 index;
    dcpU32 packed;
    float quaternion[4];
    dcpU32 component;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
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
        status = DCP_SmallestThreeQuaternionUnpack(packed, quaternion);
        if (status != DCP_OK)
        {
            return status;
        }
        for (component = 0; component < 4; component++)
        {
            status = dcpGfxWriteFloat(output, quaternion[component]);
            if (status != DCP_OK)
            {
                return status;
            }
        }
    }
    return DCP_OK;
}
