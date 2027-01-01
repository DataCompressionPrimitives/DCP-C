#include "dcp/spec/loopfil.h"

#include <stdlib.h>

DCP_Status DCP_LoopFilterDeblock(dcpI32 *frame, dcpI32 width, dcpI32 height, dcpI32 blockSize,
                                 dcpI32 threshold)
{
    dcpI32 x;
    dcpI32 y;
    dcpI32 first;
    dcpI32 second;
    dcpSize leftIndex;
    dcpSize rightIndex;

    if (frame == DCP_NULL || width <= 0 || height <= 0 || blockSize < 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (threshold <= 0)
    {
        return DCP_OK;
    }
    for (y = 0; y < height; y++)
    {
        for (x = blockSize; x < width; x += blockSize)
        {
            leftIndex = (dcpSize)y * (dcpSize)width + (dcpSize)x - 1U;
            rightIndex = (dcpSize)y * (dcpSize)width + (dcpSize)x;
            first = frame[leftIndex];
            second = frame[rightIndex];
            if (abs(first - second) <= threshold)
            {
                frame[leftIndex] = (3 * first + second + 2) / 4;
                frame[rightIndex] = (3 * second + first + 2) / 4;
            }
        }
    }
    for (y = blockSize; y < height; y += blockSize)
    {
        for (x = 0; x < width; x++)
        {
            leftIndex = (dcpSize)(y - 1) * (dcpSize)width + (dcpSize)x;
            rightIndex = (dcpSize)y * (dcpSize)width + (dcpSize)x;
            first = frame[leftIndex];
            second = frame[rightIndex];
            if (abs(first - second) <= threshold)
            {
                frame[leftIndex] = (3 * first + second + 2) / 4;
                frame[rightIndex] = (3 * second + first + 2) / 4;
            }
        }
    }
    return DCP_OK;
}
