#include "dcp/gfx/vtexmip.h"

DCP_Status DCP_VirtualTextureMipDeltaCompute(const dcpU8 *parentMip, const dcpU8 *childMip,
                                             dcpSize length, dcpU8 *delta)
{
    dcpSize index;

    if (parentMip == DCP_NULL || childMip == DCP_NULL || delta == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < length; index++)
    {
        delta[index] = (dcpU8)(parentMip[index] ^ childMip[index]);
    }
    return DCP_OK;
}

DCP_Status DCP_VirtualTextureMipDeltaApply(const dcpU8 *parentMip, const dcpU8 *delta,
                                           dcpSize length, dcpU8 *output)
{
    return DCP_VirtualTextureMipDeltaCompute(parentMip, delta, length, output);
}
