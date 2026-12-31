#include "dcp/sig/dwt.h"

#include "dcp/alloc.h"

#define DCP_DWT_FILTER_HAAR 0
#define DCP_DWT_FILTER_LIFT53 1
#define DCP_DWT_FILTER_LIFT97 2

static const double dcpDwtCdf97Alpha = -1.586134342059924;
static const double dcpDwtCdf97Beta = -0.052980118572961;
static const double dcpDwtCdf97Gamma = 0.882911075530934;
static const double dcpDwtCdf97Delta = 0.443506852043971;
static const double dcpDwtCdf97K = 1.230174104914001;

static DCP_Status dcpDwtForwardDouble(const double *input, double *output, dcpSize length,
                                      dcpU32 filter)
{
    const DCP_Allocator *allocator;
    double *buffer;
    double *even;
    double *odd;
    dcpSize half;
    dcpSize index;
    dcpSize next;
    dcpSize previous;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((length & 1) != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (length == 0)
    {
        return DCP_OK;
    }
    if (length > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    buffer = (double *)DCP_AllocatorAllocate(allocator, length * sizeof(double));
    if (buffer == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    half = length / 2;
    even = buffer;
    odd = buffer + half;
    for (index = 0; index < half; index++)
    {
        even[index] = input[2 * index];
        odd[index] = input[2 * index + 1];
    }

    if (filter == DCP_DWT_FILTER_HAAR)
    {
        for (index = 0; index < half; index++)
        {
            odd[index] -= even[index];
            even[index] += 0.5 * odd[index];
        }
    }
    else if (filter == DCP_DWT_FILTER_LIFT53)
    {
        for (index = 0; index < half; index++)
        {
            next = (index + 1 == half) ? 0 : index + 1;
            odd[index] -= 0.5 * (even[index] + even[next]);
        }
        for (index = 0; index < half; index++)
        {
            previous = (index == 0) ? half - 1 : index - 1;
            even[index] += 0.25 * (odd[previous] + odd[index]);
        }
    }
    else
    {
        for (index = 0; index < half; index++)
        {
            next = (index + 1 == half) ? 0 : index + 1;
            odd[index] += dcpDwtCdf97Alpha * (even[index] + even[next]);
        }
        for (index = 0; index < half; index++)
        {
            previous = (index == 0) ? half - 1 : index - 1;
            even[index] += dcpDwtCdf97Beta * (odd[index] + odd[previous]);
        }
        for (index = 0; index < half; index++)
        {
            next = (index + 1 == half) ? 0 : index + 1;
            odd[index] += dcpDwtCdf97Gamma * (even[index] + even[next]);
        }
        for (index = 0; index < half; index++)
        {
            previous = (index == 0) ? half - 1 : index - 1;
            even[index] += dcpDwtCdf97Delta * (odd[index] + odd[previous]);
        }
        for (index = 0; index < half; index++)
        {
            even[index] /= dcpDwtCdf97K;
            odd[index] *= dcpDwtCdf97K;
        }
    }

    for (index = 0; index < half; index++)
    {
        output[index] = even[index];
        output[half + index] = odd[index];
    }
    DCP_AllocatorDeallocate(allocator, buffer);
    return DCP_OK;
}

static DCP_Status dcpDwtInverseDouble(const double *input, double *output, dcpSize length,
                                      dcpU32 filter)
{
    const DCP_Allocator *allocator;
    double *buffer;
    double *even;
    double *odd;
    dcpSize half;
    dcpSize index;
    dcpSize next;
    dcpSize previous;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((length & 1) != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (length == 0)
    {
        return DCP_OK;
    }
    if (length > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    buffer = (double *)DCP_AllocatorAllocate(allocator, length * sizeof(double));
    if (buffer == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    half = length / 2;
    even = buffer;
    odd = buffer + half;
    for (index = 0; index < half; index++)
    {
        even[index] = input[index];
        odd[index] = input[half + index];
    }

    if (filter == DCP_DWT_FILTER_HAAR)
    {
        for (index = 0; index < half; index++)
        {
            even[index] -= 0.5 * odd[index];
        }
        for (index = 0; index < half; index++)
        {
            odd[index] += even[index];
        }
    }
    else if (filter == DCP_DWT_FILTER_LIFT53)
    {
        for (index = 0; index < half; index++)
        {
            previous = (index == 0) ? half - 1 : index - 1;
            even[index] -= 0.25 * (odd[previous] + odd[index]);
        }
        for (index = 0; index < half; index++)
        {
            next = (index + 1 == half) ? 0 : index + 1;
            odd[index] += 0.5 * (even[index] + even[next]);
        }
    }
    else
    {
        for (index = 0; index < half; index++)
        {
            even[index] *= dcpDwtCdf97K;
            odd[index] /= dcpDwtCdf97K;
        }
        for (index = 0; index < half; index++)
        {
            previous = (index == 0) ? half - 1 : index - 1;
            even[index] -= dcpDwtCdf97Delta * (odd[index] + odd[previous]);
        }
        for (index = 0; index < half; index++)
        {
            next = (index + 1 == half) ? 0 : index + 1;
            odd[index] -= dcpDwtCdf97Gamma * (even[index] + even[next]);
        }
        for (index = 0; index < half; index++)
        {
            previous = (index == 0) ? half - 1 : index - 1;
            even[index] -= dcpDwtCdf97Beta * (odd[index] + odd[previous]);
        }
        for (index = 0; index < half; index++)
        {
            next = (index + 1 == half) ? 0 : index + 1;
            odd[index] -= dcpDwtCdf97Alpha * (even[index] + even[next]);
        }
    }

    for (index = 0; index < half; index++)
    {
        output[2 * index] = even[index];
        output[2 * index + 1] = odd[index];
    }
    DCP_AllocatorDeallocate(allocator, buffer);
    return DCP_OK;
}

static dcpI32 dcpDwtArithmeticShiftRight(dcpI32 value, dcpU32 shift)
{
    dcpI32 divisor;
    dcpI32 quotient;

    divisor = (dcpI32)1 << shift;
    quotient = value / divisor;
    if (value < 0 && (value % divisor) != 0)
    {
        quotient--;
    }
    return quotient;
}

static DCP_Status dcpDwtForwardInt(const dcpI32 *input, dcpI32 *output, dcpSize length,
                                   dcpU32 filter)
{
    const DCP_Allocator *allocator;
    dcpI32 *buffer;
    dcpI32 *even;
    dcpI32 *odd;
    dcpSize half;
    dcpSize index;
    dcpSize next;
    dcpSize previous;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((length & 1) != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (length == 0)
    {
        return DCP_OK;
    }
    if (length > ((dcpSize)-1) / sizeof(dcpI32))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    buffer = (dcpI32 *)DCP_AllocatorAllocate(allocator, length * sizeof(dcpI32));
    if (buffer == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    half = length / 2;
    even = buffer;
    odd = buffer + half;
    for (index = 0; index < half; index++)
    {
        even[index] = input[2 * index];
        odd[index] = input[2 * index + 1];
    }

    if (filter == DCP_DWT_FILTER_HAAR)
    {
        for (index = 0; index < half; index++)
        {
            odd[index] -= even[index];
            even[index] += dcpDwtArithmeticShiftRight(odd[index], 1);
        }
    }
    else
    {
        for (index = 0; index < half; index++)
        {
            next = (index + 1 == half) ? 0 : index + 1;
            odd[index] -= dcpDwtArithmeticShiftRight(even[index] + even[next], 1);
        }
        for (index = 0; index < half; index++)
        {
            previous = (index == 0) ? half - 1 : index - 1;
            even[index] += dcpDwtArithmeticShiftRight(odd[previous] + odd[index] + 2, 2);
        }
    }

    for (index = 0; index < half; index++)
    {
        output[index] = even[index];
        output[half + index] = odd[index];
    }
    DCP_AllocatorDeallocate(allocator, buffer);
    return DCP_OK;
}

static DCP_Status dcpDwtInverseInt(const dcpI32 *input, dcpI32 *output, dcpSize length,
                                   dcpU32 filter)
{
    const DCP_Allocator *allocator;
    dcpI32 *buffer;
    dcpI32 *even;
    dcpI32 *odd;
    dcpSize half;
    dcpSize index;
    dcpSize next;
    dcpSize previous;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((length & 1) != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (length == 0)
    {
        return DCP_OK;
    }
    if (length > ((dcpSize)-1) / sizeof(dcpI32))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    buffer = (dcpI32 *)DCP_AllocatorAllocate(allocator, length * sizeof(dcpI32));
    if (buffer == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    half = length / 2;
    even = buffer;
    odd = buffer + half;
    for (index = 0; index < half; index++)
    {
        even[index] = input[index];
        odd[index] = input[half + index];
    }

    if (filter == DCP_DWT_FILTER_HAAR)
    {
        for (index = 0; index < half; index++)
        {
            even[index] -= dcpDwtArithmeticShiftRight(odd[index], 1);
        }
        for (index = 0; index < half; index++)
        {
            odd[index] += even[index];
        }
    }
    else
    {
        for (index = 0; index < half; index++)
        {
            previous = (index == 0) ? half - 1 : index - 1;
            even[index] -= dcpDwtArithmeticShiftRight(odd[previous] + odd[index] + 2, 2);
        }
        for (index = 0; index < half; index++)
        {
            next = (index + 1 == half) ? 0 : index + 1;
            odd[index] += dcpDwtArithmeticShiftRight(even[index] + even[next], 1);
        }
    }

    for (index = 0; index < half; index++)
    {
        output[2 * index] = even[index];
        output[2 * index + 1] = odd[index];
    }
    DCP_AllocatorDeallocate(allocator, buffer);
    return DCP_OK;
}

DCP_Status DCP_DiscreteWaveletTransformHaarForward(const double *input, double *output,
                                                   dcpSize length)
{
    return dcpDwtForwardDouble(input, output, length, DCP_DWT_FILTER_HAAR);
}

DCP_Status DCP_DiscreteWaveletTransformHaarInverse(const double *input, double *output,
                                                   dcpSize length)
{
    return dcpDwtInverseDouble(input, output, length, DCP_DWT_FILTER_HAAR);
}

DCP_Status DCP_DiscreteWaveletTransformLift53Forward(const double *input, double *output,
                                                     dcpSize length)
{
    return dcpDwtForwardDouble(input, output, length, DCP_DWT_FILTER_LIFT53);
}

DCP_Status DCP_DiscreteWaveletTransformLift53Inverse(const double *input, double *output,
                                                     dcpSize length)
{
    return dcpDwtInverseDouble(input, output, length, DCP_DWT_FILTER_LIFT53);
}

DCP_Status DCP_DiscreteWaveletTransformLift97Forward(const double *input, double *output,
                                                     dcpSize length)
{
    return dcpDwtForwardDouble(input, output, length, DCP_DWT_FILTER_LIFT97);
}

DCP_Status DCP_DiscreteWaveletTransformLift97Inverse(const double *input, double *output,
                                                     dcpSize length)
{
    return dcpDwtInverseDouble(input, output, length, DCP_DWT_FILTER_LIFT97);
}

DCP_Status DCP_DiscreteWaveletTransformHaarForwardInt(const dcpI32 *input, dcpI32 *output,
                                                      dcpSize length)
{
    return dcpDwtForwardInt(input, output, length, DCP_DWT_FILTER_HAAR);
}

DCP_Status DCP_DiscreteWaveletTransformHaarInverseInt(const dcpI32 *input, dcpI32 *output,
                                                      dcpSize length)
{
    return dcpDwtInverseInt(input, output, length, DCP_DWT_FILTER_HAAR);
}

DCP_Status DCP_DiscreteWaveletTransformLift53ForwardInt(const dcpI32 *input, dcpI32 *output,
                                                        dcpSize length)
{
    return dcpDwtForwardInt(input, output, length, DCP_DWT_FILTER_LIFT53);
}

DCP_Status DCP_DiscreteWaveletTransformLift53InverseInt(const dcpI32 *input, dcpI32 *output,
                                                        dcpSize length)
{
    return dcpDwtInverseInt(input, output, length, DCP_DWT_FILTER_LIFT53);
}
