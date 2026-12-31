#include "dcp/sig/fft.h"

#include "dcp/alloc.h"
#include "../internal/dcpmath.h"

static dcpBool dcpFftIsPowerOfTwo(dcpSize length)
{
    if (length == 0)
    {
        return DCP_FALSE;
    }
    return (length & (length - 1)) == 0 ? DCP_TRUE : DCP_FALSE;
}

static DCP_Status dcpFftTransform(double *real, double *imaginary, dcpSize length, dcpBool inverse)
{
    const DCP_Allocator *allocator;
    dcpSize reversed;
    dcpSize index;
    dcpSize bit;
    dcpSize span;
    dcpSize half;
    dcpSize halfLength;
    dcpSize twiddleStep;
    dcpSize offset;
    dcpSize butterfly;
    dcpSize even;
    dcpSize odd;
    dcpSize tableIndex;
    double tempReal;
    double tempImaginary;
    double angle;
    double direction;
    double twiddleReal;
    double twiddleImaginary;
    double oddReal;
    double oddImaginary;
    double *cosine;
    double *sine;

    if (real == DCP_NULL || imaginary == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (length == 0)
    {
        return DCP_OK;
    }
    if (!dcpFftIsPowerOfTwo(length))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }

    reversed = 0;
    for (index = 0; index < length; index++)
    {
        if (index < reversed)
        {
            tempReal = real[index];
            real[index] = real[reversed];
            real[reversed] = tempReal;
            tempImaginary = imaginary[index];
            imaginary[index] = imaginary[reversed];
            imaginary[reversed] = tempImaginary;
        }
        bit = length >> 1;
        while (bit > 0 && (reversed & bit) != 0)
        {
            reversed ^= bit;
            bit >>= 1;
        }
        reversed ^= bit;
    }

    allocator = DCP_DefaultAllocator();
    halfLength = length >> 1;
    cosine = DCP_NULL;
    sine = DCP_NULL;
    if (halfLength > 0)
    {
        if (halfLength > ((dcpSize)-1) / sizeof(double))
        {
            return DCP_ERROR_OVERFLOW;
        }
        cosine = (double *)DCP_AllocatorAllocate(allocator, halfLength * sizeof(double));
        if (cosine == DCP_NULL)
        {
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        sine = (double *)DCP_AllocatorAllocate(allocator, halfLength * sizeof(double));
        if (sine == DCP_NULL)
        {
            DCP_AllocatorDeallocate(allocator, cosine);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
    }

    direction = inverse ? 2.0 : -2.0;
    for (index = 0; index < halfLength; index++)
    {
        angle = direction * DCP_MATH_PI * (double)index / (double)length;
        dcpMathSinCos(angle, &sine[index], &cosine[index]);
    }

    span = 2;
    while (span <= length)
    {
        half = span >> 1;
        twiddleStep = length / span;
        for (offset = 0; offset < length; offset += span)
        {
            for (butterfly = 0; butterfly < half; butterfly++)
            {
                even = offset + butterfly;
                odd = even + half;
                tableIndex = butterfly * twiddleStep;
                twiddleReal = cosine[tableIndex];
                twiddleImaginary = sine[tableIndex];
                oddReal = real[odd] * twiddleReal - imaginary[odd] * twiddleImaginary;
                oddImaginary = real[odd] * twiddleImaginary + imaginary[odd] * twiddleReal;
                real[odd] = real[even] - oddReal;
                imaginary[odd] = imaginary[even] - oddImaginary;
                real[even] += oddReal;
                imaginary[even] += oddImaginary;
            }
        }
        if (span == length)
        {
            break;
        }
        span <<= 1;
    }

    if (inverse)
    {
        double divisor;
        divisor = (double)length;
        for (index = 0; index < length; index++)
        {
            real[index] /= divisor;
            imaginary[index] /= divisor;
        }
    }

    if (cosine != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, cosine);
    }
    if (sine != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, sine);
    }
    return DCP_OK;
}

DCP_Status DCP_FastFourierTransformForward(double *real, double *imaginary, dcpSize length)
{
    return dcpFftTransform(real, imaginary, length, DCP_FALSE);
}

DCP_Status DCP_FastFourierTransformInverse(double *real, double *imaginary, dcpSize length)
{
    return dcpFftTransform(real, imaginary, length, DCP_TRUE);
}
