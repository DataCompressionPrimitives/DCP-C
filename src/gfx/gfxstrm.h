#ifndef DCP_GFX_STRM_H
#define DCP_GFX_STRM_H

#include "dcp/types.h"
#include "dcp/status.h"
#include "dcp/io/bitin.h"
#include "dcp/io/bitout.h"

#include <string.h>

static DCP_Status dcpGfxReadBigEndianInt(DCP_BitInput *input, dcpU32 *value)
{
    dcpU32 result;
    dcpU32 index;
    dcpU8 byte;
    DCP_Status status;

    result = 0;
    for (index = 0; index < 4; index++)
    {
        status = DCP_BitInputReadByte(input, &byte);
        if (status != DCP_OK)
        {
            return status;
        }
        result = (result << 8) | (dcpU32)byte;
    }
    *value = result;
    return DCP_OK;
}

static DCP_Status dcpGfxWriteBigEndianInt(DCP_BitOutput *output, dcpU32 value)
{
    dcpU32 index;
    dcpU32 shift;
    DCP_Status status;

    for (index = 0; index < 4; index++)
    {
        shift = 8U * (3U - index);
        status = DCP_BitOutputWriteByte(output, (dcpU8)((value >> shift) & 0xFFU));
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

static DCP_Status dcpGfxReadFloat(DCP_BitInput *input, float *value)
{
    dcpU32 bits;
    DCP_Status status;

    if (sizeof(float) != 4 || sizeof(dcpU32) != 4)
    {
        return DCP_ERROR_UNSUPPORTED;
    }
    status = dcpGfxReadBigEndianInt(input, &bits);
    if (status != DCP_OK)
    {
        return status;
    }
    memcpy(value, &bits, sizeof(float));
    return DCP_OK;
}

static DCP_Status dcpGfxWriteFloat(DCP_BitOutput *output, float value)
{
    dcpU32 bits;

    if (sizeof(float) != 4 || sizeof(dcpU32) != 4)
    {
        return DCP_ERROR_UNSUPPORTED;
    }
    bits = 0;
    memcpy(&bits, &value, sizeof(float));
    return dcpGfxWriteBigEndianInt(output, bits);
}

#endif
