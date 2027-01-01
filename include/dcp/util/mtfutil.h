#ifndef DCP_UTIL_MTFUTIL_H
#define DCP_UTIL_MTFUTIL_H

#include "../types.h"

DCP_BEGIN_EXTERN_C

DCP_HOST_DEVICE DCP_INLINE void DCP_MtfReset(dcpU8 *list, dcpU8 *positions)
{
    dcpU32 index;

    for (index = 0; index < 256U; index++)
    {
        list[index] = (dcpU8)index;
        if (positions != DCP_NULL)
        {
            positions[index] = (dcpU8)index;
        }
    }
}

DCP_HOST_DEVICE DCP_INLINE dcpU8 DCP_MtfEncodeSymbol(dcpU8 *list, dcpU8 *positions, dcpU8 symbol)
{
    dcpU8 position;
    dcpU32 index;

    position = positions[symbol];
    if (position == 0)
    {
        return 0;
    }
    for (index = 1; index <= (dcpU32)position; index++)
    {
        positions[list[index - 1U]] = (dcpU8)index;
    }
    for (index = (dcpU32)position; index > 0; index--)
    {
        list[index] = list[index - 1U];
    }
    list[0] = symbol;
    positions[symbol] = 0;
    return position;
}

DCP_HOST_DEVICE DCP_INLINE dcpU8 DCP_MtfDecodeSymbol(dcpU8 *list, dcpU8 position)
{
    dcpU8 symbol;
    dcpU32 index;

    symbol = list[position];
    if (position != 0)
    {
        for (index = (dcpU32)position; index > 0; index--)
        {
            list[index] = list[index - 1U];
        }
        list[0] = symbol;
    }
    return symbol;
}

DCP_END_EXTERN_C

#endif
