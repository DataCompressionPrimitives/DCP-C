#include "exmetric.h"

#include <math.h>

double EX_Psnr(const dcpI32 *original, const dcpI32 *reconstructed, dcpSize count)
{
    dcpSize index;
    double error;
    double difference;
    double meanSquaredError;

    if (original == DCP_NULL || reconstructed == DCP_NULL)
    {
        return 0.0;
    }
    if (count == 0)
    {
        return HUGE_VAL;
    }
    error = 0.0;
    for (index = 0; index < count; index++)
    {
        difference = (double)original[index] - (double)reconstructed[index];
        error += difference * difference;
    }
    meanSquaredError = error / (double)count;
    if (meanSquaredError == 0.0)
    {
        return HUGE_VAL;
    }
    return 10.0 * log10((255.0 * 255.0) / meanSquaredError);
}

double EX_Snr(const dcpI16 *original, const dcpI16 *reconstructed, dcpSize count)
{
    dcpSize index;
    double signal;
    double noise;
    double difference;

    if (original == DCP_NULL || reconstructed == DCP_NULL)
    {
        return 0.0;
    }
    if (count == 0)
    {
        return HUGE_VAL;
    }
    signal = 0.0;
    noise = 0.0;
    for (index = 0; index < count; index++)
    {
        signal += (double)original[index] * (double)original[index];
        difference = (double)original[index] - (double)reconstructed[index];
        noise += difference * difference;
    }
    if (noise == 0.0)
    {
        return HUGE_VAL;
    }
    if (signal == 0.0)
    {
        return -HUGE_VAL;
    }
    return 10.0 * log10(signal / noise);
}

double EX_RelativeError(const float *expected, const float *actual, dcpSize count)
{
    dcpSize index;
    double errorSquared;
    double signalSquared;
    double difference;

    if (expected == DCP_NULL || actual == DCP_NULL)
    {
        return 0.0;
    }
    errorSquared = 0.0;
    signalSquared = 0.0;
    for (index = 0; index < count; index++)
    {
        difference = (double)expected[index] - (double)actual[index];
        errorSquared += difference * difference;
        signalSquared += (double)expected[index] * (double)expected[index];
    }
    if (signalSquared == 0.0)
    {
        return 0.0;
    }
    return sqrt(errorSquared / signalSquared);
}
