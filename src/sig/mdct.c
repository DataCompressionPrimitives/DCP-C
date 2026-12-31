#include "dcp/sig/mdct.h"

#include "dcp/sig/fft.h"
#include "dcp/alloc.h"
#include "../internal/dcpmath.h"

static dcpBool dcpMdctIsPowerOfTwo(dcpSize value)
{
    if (value == 0)
    {
        return DCP_FALSE;
    }
    return (value & (value - 1)) == 0 ? DCP_TRUE : DCP_FALSE;
}

DCP_Status DCP_ModifiedDiscreteCosineTransformForward(const double *frame, dcpSize frameLength,
                                                      double *spectrum)
{
    const DCP_Allocator *allocator;
    double *temp;
    dcpSize coefficients;
    dcpSize k;
    dcpSize n;
    double scale;
    double sum;
    double argument;

    if (frame == DCP_NULL || spectrum == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (frameLength == 0 || (frameLength & 1) != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    coefficients = frameLength / 2;
    if (coefficients > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    temp = (double *)DCP_AllocatorAllocate(allocator, coefficients * sizeof(double));
    if (temp == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    scale = DCP_MATH_PI / (double)coefficients;
    for (k = 0; k < coefficients; k++)
    {
        sum = 0.0;
        for (n = 0; n < frameLength; n++)
        {
            argument = scale * ((double)n + 0.5 + (double)coefficients / 2.0) * ((double)k + 0.5);
            sum += frame[n] * dcpMathCos(argument);
        }
        temp[k] = sum;
    }
    for (k = 0; k < coefficients; k++)
    {
        spectrum[k] = temp[k];
    }
    DCP_AllocatorDeallocate(allocator, temp);
    return DCP_OK;
}

DCP_Status DCP_ModifiedDiscreteCosineTransformInverse(const double *spectrum,
                                                      dcpSize spectrumLength, double *frame)
{
    const DCP_Allocator *allocator;
    double *temp;
    dcpSize coefficients;
    dcpSize frameLength;
    dcpSize k;
    dcpSize n;
    double scale;
    double normalization;
    double sum;
    double argument;

    if (spectrum == DCP_NULL || frame == DCP_NULL || spectrumLength == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    coefficients = spectrumLength;
    if (coefficients > ((dcpSize)-1) / 2)
    {
        return DCP_ERROR_OVERFLOW;
    }
    frameLength = coefficients * 2;
    if (frameLength > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    temp = (double *)DCP_AllocatorAllocate(allocator, frameLength * sizeof(double));
    if (temp == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    scale = DCP_MATH_PI / (double)coefficients;
    normalization = 2.0 / (double)coefficients;
    for (n = 0; n < frameLength; n++)
    {
        sum = 0.0;
        for (k = 0; k < coefficients; k++)
        {
            argument = scale * ((double)n + 0.5 + (double)coefficients / 2.0) * ((double)k + 0.5);
            sum += spectrum[k] * dcpMathCos(argument);
        }
        temp[n] = normalization * sum;
    }
    for (n = 0; n < frameLength; n++)
    {
        frame[n] = temp[n];
    }
    DCP_AllocatorDeallocate(allocator, temp);
    return DCP_OK;
}

DCP_Status DCP_ModifiedDiscreteCosineTransformForwardFast(const double *frame, dcpSize frameLength,
                                                          double *spectrum)
{
    const DCP_Allocator *allocator;
    double *real;
    double *imaginary;
    dcpSize coefficients;
    dcpSize transformLength;
    dcpSize index;
    dcpSize k;
    dcpSize bin;
    double phase;
    double cosine;
    double sine;
    DCP_Status status;

    if (frame == DCP_NULL || spectrum == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (frameLength == 0 || (frameLength & 1) != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    coefficients = frameLength / 2;
    if (!dcpMdctIsPowerOfTwo(coefficients))
    {
        return DCP_ModifiedDiscreteCosineTransformForward(frame, frameLength, spectrum);
    }
    if (coefficients > ((dcpSize)-1) / 4)
    {
        return DCP_ERROR_OVERFLOW;
    }
    transformLength = 4 * coefficients;
    if (transformLength > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    real = (double *)DCP_AllocatorAllocate(allocator, transformLength * sizeof(double));
    if (real == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    imaginary = (double *)DCP_AllocatorAllocate(allocator, transformLength * sizeof(double));
    if (imaginary == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, real);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < transformLength; index++)
    {
        real[index] = 0.0;
        imaginary[index] = 0.0;
    }
    for (index = 0; index < frameLength; index++)
    {
        real[index] = frame[index];
    }
    status = DCP_FastFourierTransformForward(real, imaginary, transformLength);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, imaginary);
        DCP_AllocatorDeallocate(allocator, real);
        return status;
    }
    for (k = 0; k < coefficients; k++)
    {
        bin = 2 * k + 1;
        phase =
            DCP_MATH_PI * (double)(coefficients + 1) * (double)bin / (4.0 * (double)coefficients);
        dcpMathSinCos(phase, &sine, &cosine);
        spectrum[k] = real[bin] * cosine + imaginary[bin] * sine;
    }
    DCP_AllocatorDeallocate(allocator, imaginary);
    DCP_AllocatorDeallocate(allocator, real);
    return DCP_OK;
}

DCP_Status DCP_ModifiedDiscreteCosineTransformInverseFast(const double *spectrum,
                                                          dcpSize spectrumLength, double *frame)
{
    const DCP_Allocator *allocator;
    double *real;
    double *imaginary;
    dcpSize coefficients;
    dcpSize transformLength;
    dcpSize index;
    dcpSize k;
    dcpSize bin;
    dcpSize frameLength;
    double phase;
    double cosine;
    double sine;
    double scaled;
    DCP_Status status;

    if (spectrum == DCP_NULL || frame == DCP_NULL || spectrumLength == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    coefficients = spectrumLength;
    if (!dcpMdctIsPowerOfTwo(coefficients))
    {
        return DCP_ModifiedDiscreteCosineTransformInverse(spectrum, spectrumLength, frame);
    }
    if (coefficients > ((dcpSize)-1) / 4)
    {
        return DCP_ERROR_OVERFLOW;
    }
    transformLength = 4 * coefficients;
    frameLength = 2 * coefficients;
    if (transformLength > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    real = (double *)DCP_AllocatorAllocate(allocator, transformLength * sizeof(double));
    if (real == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    imaginary = (double *)DCP_AllocatorAllocate(allocator, transformLength * sizeof(double));
    if (imaginary == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, real);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < transformLength; index++)
    {
        real[index] = 0.0;
        imaginary[index] = 0.0;
    }
    for (k = 0; k < coefficients; k++)
    {
        bin = 2 * k + 1;
        phase =
            DCP_MATH_PI * (double)(coefficients + 1) * (double)bin / (4.0 * (double)coefficients);
        dcpMathSinCos(phase, &sine, &cosine);
        scaled = 4.0 * spectrum[k];
        real[bin] = scaled * cosine;
        imaginary[bin] = scaled * sine;
        real[transformLength - bin] = scaled * cosine;
        imaginary[transformLength - bin] = -scaled * sine;
    }
    status = DCP_FastFourierTransformInverse(real, imaginary, transformLength);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, imaginary);
        DCP_AllocatorDeallocate(allocator, real);
        return status;
    }
    for (index = 0; index < frameLength; index++)
    {
        frame[index] = real[index];
    }
    DCP_AllocatorDeallocate(allocator, imaginary);
    DCP_AllocatorDeallocate(allocator, real);
    return DCP_OK;
}

DCP_Status DCP_ModifiedDiscreteCosineTransformSineWindow(double *window, dcpSize frameLength)
{
    dcpSize index;

    if (window == DCP_NULL || frameLength == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < frameLength; index++)
    {
        window[index] = dcpMathSin(DCP_MATH_PI * ((double)index + 0.5) / (double)frameLength);
    }
    return DCP_OK;
}
