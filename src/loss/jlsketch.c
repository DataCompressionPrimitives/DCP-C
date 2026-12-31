#include "dcp/loss/jlsketch.h"

#include "lossutil.h"

static dcpU64 dcpJlGamma(void)
{
    return (((dcpU64)0x9E3779B9U) << 32) | (dcpU64)0x7F4A7C15U;
}

static dcpU64 dcpJlMix(dcpU64 value)
{
    value += dcpJlGamma();
    value = (value ^ (value >> 30)) * ((((dcpU64)0xBF58476DU) << 32) | (dcpU64)0x1CE4E5B9U);
    value = (value ^ (value >> 27)) * ((((dcpU64)0x94D049BBU) << 32) | (dcpU64)0x133111EBU);
    return value ^ (value >> 31);
}

static DCP_Status dcpJlValidate(dcpSize dimensions, dcpSize nonzerosPerCoordinate)
{
    if (dimensions == 0 || dimensions > (dcpSize)0x7FFFFFFFU)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (nonzerosPerCoordinate == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_OK;
}

DCP_Status DCP_JlSketchDouble(const double *vector, dcpSize count, dcpSize dimensions,
                              dcpSize nonzerosPerCoordinate, dcpU64 seed, double *outSketch)
{
    dcpSize index;
    dcpSize nonzero;
    dcpSize dimensionIndex;
    double scale;
    double value;
    dcpU64 bits;
    dcpU64 state;
    dcpSize bucket;
    double sign;
    DCP_Status status;

    if ((vector == DCP_NULL && count != 0) || outSketch == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpJlValidate(dimensions, nonzerosPerCoordinate);
    if (status != DCP_OK)
    {
        return status;
    }
    for (dimensionIndex = 0; dimensionIndex < dimensions; dimensionIndex++)
    {
        outSketch[dimensionIndex] = 0.0;
    }
    scale = 1.0 / dcpLossSqrt((double)nonzerosPerCoordinate);
    for (index = 0; index < count; index++)
    {
        value = vector[index];
        bits = value == 0.0 ? 0 : dcpLossDoubleBits(value);
        state = dcpJlMix(seed ^ dcpJlMix(((dcpU64)index << 32) ^ bits));
        for (nonzero = 0; nonzero < nonzerosPerCoordinate; nonzero++)
        {
            state = dcpJlMix(state + dcpJlGamma() + (dcpU64)nonzero);
            bucket = (dcpSize)(state % (dcpU64)dimensions);
            sign = ((state >> 63) & (dcpU64)1) == 0 ? 1.0 : -1.0;
            outSketch[bucket] += value * sign * scale;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_JlSketchDoubleNonzeros(const double *vector, dcpSize count, dcpSize dimensions,
                                      dcpSize nonzerosPerCoordinate, double *outSketch)
{
    return DCP_JlSketchDouble(vector, count, dimensions, nonzerosPerCoordinate, dcpJlGamma(),
                              outSketch);
}

DCP_Status DCP_JlSketchDoubleDefault(const double *vector, dcpSize count, dcpSize dimensions,
                                     double *outSketch)
{
    return DCP_JlSketchDouble(vector, count, dimensions, 2, dcpJlGamma(), outSketch);
}

DCP_Status DCP_JlSketchFloat(const float *vector, dcpSize count, dcpSize dimensions,
                             dcpSize nonzerosPerCoordinate, dcpU64 seed, float *outSketch)
{
    dcpSize index;
    dcpSize nonzero;
    dcpSize dimensionIndex;
    float scale;
    float value;
    dcpU32 bits32;
    dcpI32 signedBits;
    dcpU64 bits;
    dcpU64 state;
    dcpSize bucket;
    float sign;
    DCP_Status status;

    if ((vector == DCP_NULL && count != 0) || outSketch == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpJlValidate(dimensions, nonzerosPerCoordinate);
    if (status != DCP_OK)
    {
        return status;
    }
    for (dimensionIndex = 0; dimensionIndex < dimensions; dimensionIndex++)
    {
        outSketch[dimensionIndex] = 0.0f;
    }
    scale = (float)(1.0 / dcpLossSqrt((double)nonzerosPerCoordinate));
    for (index = 0; index < count; index++)
    {
        value = vector[index];
        if (value == 0.0f)
        {
            bits = 0;
        }
        else
        {
            bits32 = dcpLossFloatBits(value);
            signedBits = (dcpI32)bits32;
            bits = (dcpU64)(dcpI64)signedBits;
        }
        state = dcpJlMix(seed ^ dcpJlMix(((dcpU64)index << 32) ^ bits));
        for (nonzero = 0; nonzero < nonzerosPerCoordinate; nonzero++)
        {
            state = dcpJlMix(state + dcpJlGamma() + (dcpU64)nonzero);
            bucket = (dcpSize)(state % (dcpU64)dimensions);
            sign = ((state >> 63) & (dcpU64)1) == 0 ? 1.0f : -1.0f;
            outSketch[bucket] += value * sign * scale;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_JlSketchFloatNonzeros(const float *vector, dcpSize count, dcpSize dimensions,
                                     dcpSize nonzerosPerCoordinate, float *outSketch)
{
    return DCP_JlSketchFloat(vector, count, dimensions, nonzerosPerCoordinate, dcpJlGamma(),
                             outSketch);
}

DCP_Status DCP_JlSketchFloatDefault(const float *vector, dcpSize count, dcpSize dimensions,
                                    float *outSketch)
{
    return DCP_JlSketchFloat(vector, count, dimensions, 2, dcpJlGamma(), outSketch);
}
