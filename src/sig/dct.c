#include "dcp/sig/dct.h"

#include "dcp/alloc.h"
#include "../internal/dcpmath.h"

DCP_Status DCP_DiscreteCosineTransformForward(const double *input, double *output, dcpSize length)
{
    const DCP_Allocator *allocator;
    double *temp;
    double zeroScale;
    double scale;
    double sum;
    double argument;
    dcpSize k;
    dcpSize n;

    if (input == DCP_NULL || output == DCP_NULL)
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
    temp = (double *)DCP_AllocatorAllocate(allocator, length * sizeof(double));
    if (temp == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    zeroScale = dcpMathSqrt(1.0 / (double)length);
    scale = dcpMathSqrt(2.0 / (double)length);
    for (k = 0; k < length; k++)
    {
        sum = 0.0;
        for (n = 0; n < length; n++)
        {
            argument = DCP_MATH_PI * ((double)n + 0.5) * (double)k / (double)length;
            sum += input[n] * dcpMathCos(argument);
        }
        temp[k] = sum * (k == 0 ? zeroScale : scale);
    }
    for (k = 0; k < length; k++)
    {
        output[k] = temp[k];
    }
    DCP_AllocatorDeallocate(allocator, temp);
    return DCP_OK;
}

DCP_Status DCP_DiscreteCosineTransformInverse(const double *coefficients, double *output,
                                              dcpSize length)
{
    const DCP_Allocator *allocator;
    double *temp;
    double zeroScale;
    double scale;
    double sum;
    double argument;
    dcpSize k;
    dcpSize n;

    if (coefficients == DCP_NULL || output == DCP_NULL)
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
    temp = (double *)DCP_AllocatorAllocate(allocator, length * sizeof(double));
    if (temp == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    zeroScale = dcpMathSqrt(1.0 / (double)length);
    scale = dcpMathSqrt(2.0 / (double)length);
    for (n = 0; n < length; n++)
    {
        sum = coefficients[0] * zeroScale;
        for (k = 1; k < length; k++)
        {
            argument = DCP_MATH_PI * ((double)n + 0.5) * (double)k / (double)length;
            sum += coefficients[k] * scale * dcpMathCos(argument);
        }
        temp[n] = sum;
    }
    for (n = 0; n < length; n++)
    {
        output[n] = temp[n];
    }
    DCP_AllocatorDeallocate(allocator, temp);
    return DCP_OK;
}

static DCP_Status dcpDctTransform2D(const double *input, double *output, dcpSize size,
                                    dcpBool inverse)
{
    const DCP_Allocator *allocator;
    dcpSize total;
    dcpSize x;
    dcpSize y;
    double *temp;
    double *column;
    double *transformedColumn;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL || size == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (size > ((dcpSize)-1) / size)
    {
        return DCP_ERROR_OVERFLOW;
    }
    total = size * size;
    if (total > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    temp = (double *)DCP_AllocatorAllocate(allocator, total * sizeof(double));
    if (temp == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    column = (double *)DCP_AllocatorAllocate(allocator, size * sizeof(double));
    if (column == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, temp);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    transformedColumn = (double *)DCP_AllocatorAllocate(allocator, size * sizeof(double));
    if (transformedColumn == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, column);
        DCP_AllocatorDeallocate(allocator, temp);
        return DCP_ERROR_OUT_OF_MEMORY;
    }

    for (y = 0; y < size; y++)
    {
        if (inverse)
        {
            status = DCP_DiscreteCosineTransformInverse(&input[y * size], &temp[y * size], size);
        }
        else
        {
            status = DCP_DiscreteCosineTransformForward(&input[y * size], &temp[y * size], size);
        }
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(allocator, transformedColumn);
            DCP_AllocatorDeallocate(allocator, column);
            DCP_AllocatorDeallocate(allocator, temp);
            return status;
        }
    }
    for (x = 0; x < size; x++)
    {
        for (y = 0; y < size; y++)
        {
            column[y] = temp[y * size + x];
        }
        if (inverse)
        {
            status = DCP_DiscreteCosineTransformInverse(column, transformedColumn, size);
        }
        else
        {
            status = DCP_DiscreteCosineTransformForward(column, transformedColumn, size);
        }
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(allocator, transformedColumn);
            DCP_AllocatorDeallocate(allocator, column);
            DCP_AllocatorDeallocate(allocator, temp);
            return status;
        }
        for (y = 0; y < size; y++)
        {
            output[y * size + x] = transformedColumn[y];
        }
    }

    DCP_AllocatorDeallocate(allocator, transformedColumn);
    DCP_AllocatorDeallocate(allocator, column);
    DCP_AllocatorDeallocate(allocator, temp);
    return DCP_OK;
}

DCP_Status DCP_DiscreteCosineTransformForward2D(const double *block, double *output, dcpSize size)
{
    return dcpDctTransform2D(block, output, size, DCP_FALSE);
}

DCP_Status DCP_DiscreteCosineTransformInverse2D(const double *coefficients, double *output,
                                                dcpSize size)
{
    return dcpDctTransform2D(coefficients, output, size, DCP_TRUE);
}
