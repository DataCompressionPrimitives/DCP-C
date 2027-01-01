#include "dcp/spec/intra.h"

#include <string.h>

DCP_Status DCP_IntraPredict(const dcpI32 *frame, dcpI32 width, dcpI32 height, dcpI32 x, dcpI32 y,
                            dcpI32 blockSize, dcpI32 mode, dcpI32 fallback, dcpI32 *prediction)
{
    dcpI32 top[64];
    dcpI32 left[64];
    dcpI32 row;
    dcpI32 column;
    dcpI32 sum;
    dcpI32 count;
    dcpI32 dc;
    dcpI32 hasTop;
    dcpI32 hasLeft;
    dcpI32 value;

    if (frame == DCP_NULL || prediction == DCP_NULL || width <= 0 || height <= 0 || blockSize < 1 ||
        blockSize > 64 || x < 0 || y < 0 || x + blockSize > width || y + blockSize > height ||
        mode < 0 || mode >= DCP_INTRA_MODE_COUNT)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    hasTop = y > 0;
    hasLeft = x > 0;
    sum = 0;
    count = 0;
    if (hasTop)
    {
        for (column = 0; column < blockSize; column++)
        {
            top[column] = frame[(dcpSize)(y - 1) * (dcpSize)width + (dcpSize)x + (dcpSize)column];
            sum += top[column];
            count++;
        }
    }
    if (hasLeft)
    {
        for (row = 0; row < blockSize; row++)
        {
            left[row] = frame[(dcpSize)(y + row) * (dcpSize)width + (dcpSize)x - 1U];
            sum += left[row];
            count++;
        }
    }
    dc = count == 0 ? fallback : (sum + count / 2) / count;
    for (row = 0; row < blockSize; row++)
    {
        for (column = 0; column < blockSize; column++)
        {
            switch (mode)
            {
            case DCP_INTRA_MODE_DC:
                value = dc;
                break;
            case DCP_INTRA_MODE_PLANAR:
                if (hasTop && hasLeft)
                {
                    value = (top[column] + left[row]) / 2;
                }
                else if (hasTop)
                {
                    value = top[column];
                }
                else if (hasLeft)
                {
                    value = left[row];
                }
                else
                {
                    value = fallback;
                }
                break;
            case DCP_INTRA_MODE_VERTICAL:
                value = hasTop ? top[column] : fallback;
                break;
            default:
                value = hasLeft ? left[row] : fallback;
                break;
            }
            if (value < 0)
            {
                value = 0;
            }
            if (value > 255)
            {
                value = 255;
            }
            prediction[(dcpSize)row * (dcpSize)blockSize + (dcpSize)column] = value;
        }
    }
    return DCP_OK;
}
