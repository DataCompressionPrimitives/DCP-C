#include "dcp/spec/shpbin.h"

DCP_Status DCP_ShapeBinnerBin(const dcpI32 *values, dcpSize valueCount, dcpI32 minimum,
                              dcpI32 maximum, dcpSize binCount, dcpSize *histogram)
{
    dcpI64 range;
    dcpI64 clamped;
    dcpI64 indexValue;
    dcpSize binIndex;
    dcpSize index;
    dcpI32 value;

    if (histogram == DCP_NULL || (values == DCP_NULL && valueCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (binCount < 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (maximum < minimum)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < binCount; index++)
    {
        histogram[index] = 0;
    }
    range = (dcpI64)maximum - (dcpI64)minimum + 1;
    for (index = 0; index < valueCount; index++)
    {
        value = values[index];
        if (value < minimum)
        {
            clamped = (dcpI64)minimum;
        }
        else if (value > maximum)
        {
            clamped = (dcpI64)maximum;
        }
        else
        {
            clamped = (dcpI64)value;
        }
        indexValue = ((clamped - (dcpI64)minimum) * (dcpI64)binCount) / range;
        binIndex = (dcpSize)indexValue;
        if (binIndex >= binCount)
        {
            binIndex = binCount - 1;
        }
        histogram[binIndex]++;
    }
    return DCP_OK;
}
