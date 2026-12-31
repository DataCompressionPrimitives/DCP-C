#include "dcp/spec/wavegen.h"

#include "internal/dcpmath.h"

#include <float.h>

static dcpBool dcpWaveIsFinite(double value)
{
    return value >= -DBL_MAX && value <= DBL_MAX ? DCP_TRUE : DCP_FALSE;
}

static double dcpWaveFloor(double value)
{
    dcpI64 truncated;

    if (value >= 4503599627370496.0 || value <= -4503599627370496.0)
    {
        return value;
    }
    if (value >= 0.0)
    {
        return (double)(dcpI64)value;
    }
    truncated = (dcpI64)value;
    if ((double)truncated == value)
    {
        return (double)truncated;
    }
    return (double)(truncated - 1);
}

static DCP_Status dcpWaveValidate(dcpSize sampleCount, double frequency, double sampleRate,
                                  const double *samples)
{
    if (samples == DCP_NULL && sampleCount != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!(sampleRate > 0.0) || !dcpWaveIsFinite(sampleRate))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpWaveIsFinite(frequency))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_OK;
}

DCP_Status DCP_WaveGeneratorSine(dcpSize sampleCount, double frequency, double sampleRate,
                                 double amplitude, double *samples)
{
    dcpSize index;
    double angle;
    double sine;
    DCP_Status status;

    status = dcpWaveValidate(sampleCount, frequency, sampleRate, samples);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < sampleCount; index++)
    {
        angle = 2.0 * DCP_MATH_PI * frequency * (double)index / sampleRate;
        sine = 0.0;
        dcpMathSinCos(angle, &sine, DCP_NULL);
        samples[index] = amplitude * sine;
    }
    return DCP_OK;
}

DCP_Status DCP_WaveGeneratorSquare(dcpSize sampleCount, double frequency, double sampleRate,
                                   double amplitude, double *samples)
{
    dcpSize index;
    double normalized;
    double phase;
    DCP_Status status;

    status = dcpWaveValidate(sampleCount, frequency, sampleRate, samples);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < sampleCount; index++)
    {
        normalized = frequency * (double)index / sampleRate;
        phase = normalized - dcpWaveFloor(normalized);
        samples[index] = phase < 0.5 ? amplitude : -amplitude;
    }
    return DCP_OK;
}

DCP_Status DCP_WaveGeneratorTriangle(dcpSize sampleCount, double frequency, double sampleRate,
                                     double amplitude, double *samples)
{
    dcpSize index;
    double normalized;
    double phase;
    DCP_Status status;

    status = dcpWaveValidate(sampleCount, frequency, sampleRate, samples);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < sampleCount; index++)
    {
        normalized = frequency * (double)index / sampleRate;
        phase = normalized - dcpWaveFloor(normalized);
        if (phase < 0.5)
        {
            samples[index] = amplitude * (4.0 * phase - 1.0);
        }
        else
        {
            samples[index] = amplitude * (3.0 - 4.0 * phase);
        }
    }
    return DCP_OK;
}
