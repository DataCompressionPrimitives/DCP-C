#include "dcp/sig/hadam.h"

#include "../internal/dcpmath.h"

static DCP_Status dcpHadamardTransform(const double *input, double *output, dcpSize length)
{
    dcpSize span;
    dcpSize offset;
    dcpSize index;
    double first;
    double second;
    double normalization;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (length == 0)
    {
        return DCP_OK;
    }
    if ((length & (length - 1)) != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < length; index++)
    {
        output[index] = input[index];
    }
    span = 1;
    while (span < length)
    {
        for (offset = 0; offset < length; offset += span << 1)
        {
            for (index = 0; index < span; index++)
            {
                first = output[offset + index];
                second = output[offset + index + span];
                output[offset + index] = first + second;
                output[offset + index + span] = first - second;
            }
        }
        span <<= 1;
    }
    normalization = dcpMathSqrt(1.0 / (double)length);
    for (index = 0; index < length; index++)
    {
        output[index] *= normalization;
    }
    return DCP_OK;
}

DCP_Status DCP_HadamardTransformForward(const double *input, double *output, dcpSize length)
{
    return dcpHadamardTransform(input, output, length);
}

DCP_Status DCP_HadamardTransformInverse(const double *input, double *output, dcpSize length)
{
    return dcpHadamardTransform(input, output, length);
}
