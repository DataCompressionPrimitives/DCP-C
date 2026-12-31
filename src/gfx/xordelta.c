#include "dcp/gfx/xordelta.h"

DCP_Status DCP_XorRollbackDeltaCompute(const dcpU8 *base, const dcpU8 *current, dcpSize length,
                                       dcpU8 *delta)
{
    dcpSize index;

    if (base == DCP_NULL || current == DCP_NULL || delta == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < length; index++)
    {
        delta[index] = (dcpU8)(base[index] ^ current[index]);
    }
    return DCP_OK;
}

DCP_Status DCP_XorRollbackDeltaApply(const dcpU8 *base, const dcpU8 *delta, dcpSize length,
                                     dcpU8 *output)
{
    return DCP_XorRollbackDeltaCompute(base, delta, length, output);
}
