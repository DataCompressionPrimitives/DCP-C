#ifndef DCP_UTIL_MTFWARP_H
#define DCP_UTIL_MTFWARP_H

#if defined(__CUDACC__)

#include "dcp/device.h"
#include "dcp/types.h"

DCP_BEGIN_EXTERN_C

DCP_DEVICE DCP_INLINE void DCP_MtfWarpReset(dcpU8 *list, dcpU8 *positions, dcpU32 lane)
{
    dcpU32 index;

    for (index = lane; index < 256U; index += 32U)
    {
        list[index] = (dcpU8)index;
        positions[index] = (dcpU8)index;
    }
    __syncwarp();
}

DCP_DEVICE DCP_INLINE void DCP_MtfWarpEncodeChunk(dcpU8 *list, dcpU8 *positions, const dcpU8 *input,
                                                  dcpU8 *output, dcpSize chunk, dcpU32 lane)
{
    dcpSize tileStart;
    dcpSize outputIndex;
    dcpU32 symbolIndex;
    dcpU8 tileByte;
    dcpU8 outputByte;
    dcpU8 symbol;
    dcpU8 position;
    dcpU8 oldValue;
    int shiftBase;
    int shiftIndex;

    for (tileStart = 0; tileStart < chunk; tileStart += 32U)
    {
        outputIndex = tileStart + (dcpSize)lane;
        tileByte = input[tileStart + (dcpSize)lane];
        outputByte = 0;
        for (symbolIndex = 0; symbolIndex < 32U; ++symbolIndex)
        {
            symbol = (dcpU8)__shfl_sync(0xFFFFFFFFU, tileByte, (int)symbolIndex);
            position = positions[symbol];
            if (lane == symbolIndex)
            {
                outputByte = position;
            }
            if (position != 0)
            {
                shiftBase = (int)position;
                while (shiftBase >= 1)
                {
                    shiftIndex = shiftBase - (int)lane;
                    oldValue = (shiftIndex >= 1) ? list[shiftIndex - 1] : 0;
                    __syncwarp();
                    if (shiftIndex >= 1)
                    {
                        list[shiftIndex] = oldValue;
                        positions[oldValue] = (dcpU8)shiftIndex;
                    }
                    __syncwarp();
                    shiftBase -= 32;
                }
                if (lane == 0)
                {
                    list[0] = symbol;
                    positions[symbol] = 0;
                }
                __syncwarp();
            }
        }
        output[outputIndex] = outputByte;
    }
}

DCP_END_EXTERN_C

#endif

#endif
