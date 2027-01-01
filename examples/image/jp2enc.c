#include "jp2enc.h"

#include "exstream.h"

#include <math.h>
#include <string.h>

static const dcpU8 jp2kMagic[7] = {'D', 'C', 'P', 'J', '2', 'K', 1};

static DCP_Status jp2kRangeEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                                  void *userData)
{
    (void)userData;
    return DCP_RangeEncode(output, input, length);
}

static DCP_Status jp2kRangeDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                                  void *userData)
{
    (void)userData;
    return DCP_RangeDecode(input, output, length);
}

static dcpU32 jp2kPad(dcpU32 size, dcpU32 levels)
{
    dcpU32 multiple;

    multiple = ((dcpU32)1) << levels;
    return ((size + multiple - 1U) / multiple) * multiple;
}

static DCP_Status jp2kForward2D(double *data, dcpU32 width, dcpU32 height,
                                const DCP_Allocator *allocator)
{
    double *row;
    double *transformed;
    dcpU32 maxSize;
    dcpU32 x;
    dcpU32 y;
    DCP_Status status;

    maxSize = width > height ? width : height;
    row = (double *)DCP_AllocatorAllocate(allocator, (dcpSize)maxSize * sizeof(double));
    transformed = (double *)DCP_AllocatorAllocate(allocator, (dcpSize)maxSize * sizeof(double));
    if (row == DCP_NULL || transformed == DCP_NULL)
    {
        if (row != DCP_NULL)
        {
            DCP_AllocatorDeallocate(allocator, row);
        }
        if (transformed != DCP_NULL)
        {
            DCP_AllocatorDeallocate(allocator, transformed);
        }
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_OK;
    for (y = 0; status == DCP_OK && y < height; y++)
    {
        for (x = 0; x < width; x++)
        {
            row[x] = data[(dcpSize)y * (dcpSize)width + x];
        }
        status = DCP_DiscreteWaveletTransformLift97Forward(row, transformed, (dcpSize)width);
        if (status == DCP_OK)
        {
            for (x = 0; x < width; x++)
            {
                data[(dcpSize)y * (dcpSize)width + x] = transformed[x];
            }
        }
    }
    for (x = 0; status == DCP_OK && x < width; x++)
    {
        for (y = 0; y < height; y++)
        {
            row[y] = data[(dcpSize)y * (dcpSize)width + x];
        }
        status = DCP_DiscreteWaveletTransformLift97Forward(row, transformed, (dcpSize)height);
        if (status == DCP_OK)
        {
            for (y = 0; y < height; y++)
            {
                data[(dcpSize)y * (dcpSize)width + x] = transformed[y];
            }
        }
    }
    DCP_AllocatorDeallocate(allocator, row);
    DCP_AllocatorDeallocate(allocator, transformed);
    return status;
}

static DCP_Status jp2kInverse2D(double *data, dcpU32 width, dcpU32 height,
                                const DCP_Allocator *allocator)
{
    double *row;
    double *transformed;
    dcpU32 maxSize;
    dcpU32 x;
    dcpU32 y;
    DCP_Status status;

    maxSize = width > height ? width : height;
    row = (double *)DCP_AllocatorAllocate(allocator, (dcpSize)maxSize * sizeof(double));
    transformed = (double *)DCP_AllocatorAllocate(allocator, (dcpSize)maxSize * sizeof(double));
    if (row == DCP_NULL || transformed == DCP_NULL)
    {
        if (row != DCP_NULL)
        {
            DCP_AllocatorDeallocate(allocator, row);
        }
        if (transformed != DCP_NULL)
        {
            DCP_AllocatorDeallocate(allocator, transformed);
        }
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_OK;
    for (x = 0; status == DCP_OK && x < width; x++)
    {
        for (y = 0; y < height; y++)
        {
            row[y] = data[(dcpSize)y * (dcpSize)width + x];
        }
        status = DCP_DiscreteWaveletTransformLift97Inverse(row, transformed, (dcpSize)height);
        if (status == DCP_OK)
        {
            for (y = 0; y < height; y++)
            {
                data[(dcpSize)y * (dcpSize)width + x] = transformed[y];
            }
        }
    }
    for (y = 0; status == DCP_OK && y < height; y++)
    {
        for (x = 0; x < width; x++)
        {
            row[x] = data[(dcpSize)y * (dcpSize)width + x];
        }
        status = DCP_DiscreteWaveletTransformLift97Inverse(row, transformed, (dcpSize)width);
        if (status == DCP_OK)
        {
            for (x = 0; x < width; x++)
            {
                data[(dcpSize)y * (dcpSize)width + x] = transformed[x];
            }
        }
    }
    DCP_AllocatorDeallocate(allocator, row);
    DCP_AllocatorDeallocate(allocator, transformed);
    return status;
}

static DCP_Status jp2kForwardLevels(double *data, dcpU32 width, dcpU32 height, dcpU32 levels,
                                    const DCP_Allocator *allocator)
{
    double *approximation;
    dcpU32 halfWidth;
    dcpU32 halfHeight;
    dcpU32 x;
    dcpU32 y;
    DCP_Status status;

    if (levels == 0U)
    {
        return DCP_OK;
    }
    status = jp2kForward2D(data, width, height, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    halfWidth = width / 2U;
    halfHeight = height / 2U;
    approximation = (double *)DCP_AllocatorAllocate(
        allocator, (dcpSize)halfWidth * (dcpSize)halfHeight * sizeof(double));
    if (approximation == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (y = 0; y < halfHeight; y++)
    {
        for (x = 0; x < halfWidth; x++)
        {
            approximation[(dcpSize)y * (dcpSize)halfWidth + x] =
                data[(dcpSize)y * (dcpSize)width + x];
        }
    }
    status = jp2kForwardLevels(approximation, halfWidth, halfHeight, levels - 1U, allocator);
    if (status == DCP_OK)
    {
        for (y = 0; y < halfHeight; y++)
        {
            for (x = 0; x < halfWidth; x++)
            {
                data[(dcpSize)y * (dcpSize)width + x] =
                    approximation[(dcpSize)y * (dcpSize)halfWidth + x];
            }
        }
    }
    DCP_AllocatorDeallocate(allocator, approximation);
    return status;
}

static DCP_Status jp2kInverseLevels(double *data, dcpU32 width, dcpU32 height, dcpU32 levels,
                                    const DCP_Allocator *allocator)
{
    double *approximation;
    dcpU32 halfWidth;
    dcpU32 halfHeight;
    dcpU32 x;
    dcpU32 y;
    DCP_Status status;

    if (levels == 0U)
    {
        return DCP_OK;
    }
    halfWidth = width / 2U;
    halfHeight = height / 2U;
    approximation = (double *)DCP_AllocatorAllocate(
        allocator, (dcpSize)halfWidth * (dcpSize)halfHeight * sizeof(double));
    if (approximation == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (y = 0; y < halfHeight; y++)
    {
        for (x = 0; x < halfWidth; x++)
        {
            approximation[(dcpSize)y * (dcpSize)halfWidth + x] =
                data[(dcpSize)y * (dcpSize)width + x];
        }
    }
    status = jp2kInverseLevels(approximation, halfWidth, halfHeight, levels - 1U, allocator);
    if (status == DCP_OK)
    {
        for (y = 0; y < halfHeight; y++)
        {
            for (x = 0; x < halfWidth; x++)
            {
                data[(dcpSize)y * (dcpSize)width + x] =
                    approximation[(dcpSize)y * (dcpSize)halfWidth + x];
            }
        }
        status = jp2kInverse2D(data, width, height, allocator);
    }
    DCP_AllocatorDeallocate(allocator, approximation);
    return status;
}

static DCP_Status jp2kCopyOutput(dcpU8 **outData, dcpSize *outLength, DCP_BitOutput *output,
                                 const DCP_Allocator *allocator)
{
    dcpSize length;
    dcpU8 *copy;

    length = DCP_BitOutputSize(output);
    copy = (dcpU8 *)DCP_AllocatorAllocate(allocator, length);
    if (copy == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    memcpy(copy, DCP_BitOutputData(output), length);
    *outData = copy;
    *outLength = length;
    return DCP_OK;
}

DCP_Status Jp2kEncode(dcpU8 **outData, dcpSize *outLength, dcpU32 width, dcpU32 height,
                      const dcpI32 *pixels, dcpU32 levels, double step,
                      const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpU32 paddedWidth;
    dcpU32 paddedHeight;
    dcpSize count;
    dcpU32 x;
    dcpU32 y;
    dcpU32 px;
    dcpU32 py;
    double *coefficients;
    dcpI32 *quantized;
    EX_Buffer varints;
    EX_Buffer compressed;
    DCP_BitOutput *output;
    DCP_Decimal decimal;
    DCP_Status status;

    if (outData == DCP_NULL || outLength == DCP_NULL || pixels == DCP_NULL || width == 0U ||
        height == 0U || width > 65535U || height > 65535U || levels < 1U || levels > 4U)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *outData = DCP_NULL;
    *outLength = 0;
    selected = allocator == DCP_NULL ? DCP_DefaultAllocator() : allocator;
    paddedWidth = jp2kPad(width, levels);
    paddedHeight = jp2kPad(height, levels);
    if ((dcpSize)paddedWidth > ((dcpSize)-1) / (dcpSize)paddedHeight)
    {
        return DCP_ERROR_OVERFLOW;
    }
    count = (dcpSize)paddedWidth * (dcpSize)paddedHeight;
    if (count > ((dcpSize)-1) / sizeof(double) || count > ((dcpSize)-1) / sizeof(dcpI32))
    {
        return DCP_ERROR_OVERFLOW;
    }
    coefficients = (double *)DCP_AllocatorAllocate(selected, count * sizeof(double));
    quantized = (dcpI32 *)DCP_AllocatorAllocate(selected, count * sizeof(dcpI32));
    output = DCP_NULL;
    varints.data = DCP_NULL;
    varints.length = 0;
    compressed.data = DCP_NULL;
    compressed.length = 0;
    if (coefficients == DCP_NULL || quantized == DCP_NULL)
    {
        if (coefficients != DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, coefficients);
        }
        if (quantized != DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, quantized);
        }
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (y = 0; y < paddedHeight; y++)
    {
        py = y < height ? y : height - 1U;
        for (x = 0; x < paddedWidth; x++)
        {
            px = x < width ? x : width - 1U;
            coefficients[(dcpSize)y * (dcpSize)paddedWidth + x] =
                (double)(dcpI32)(pixels[(dcpSize)py * (dcpSize)width + px] & 0xFF);
        }
    }
    status = jp2kForwardLevels(coefficients, paddedWidth, paddedHeight, levels, selected);
    if (status == DCP_OK)
    {
        status = DCP_ScalarQuantize(coefficients, count, step, quantized);
    }
    if (status == DCP_OK)
    {
        status = EX_ToVarints(&varints, quantized, count);
    }
    if (status == DCP_OK)
    {
        status =
            EX_StreamEncode(&compressed, jp2kRangeEncode, DCP_NULL, varints.data, varints.length);
    }
    if (status == DCP_OK)
    {
        status = DCP_CreateByteArrayBitOutput(&output, selected);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBytes(output, jp2kMagic, (dcpSize)sizeof(jp2kMagic));
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 16U, (dcpU64)width);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 16U, (dcpU64)height);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 8U, (dcpU64)levels);
    }
    if (status == DCP_OK)
    {
        status = DCP_DecimalInitFromDouble(&decimal, step);
    }
    if (status == DCP_OK)
    {
        status = DCP_DecimalWrite(output, &decimal);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 32U, (dcpU64)varints.length);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 32U, (dcpU64)compressed.length);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBytes(output, compressed.data, compressed.length);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(output);
    }
    if (status == DCP_OK)
    {
        status = jp2kCopyOutput(outData, outLength, output, selected);
    }
    if (output != DCP_NULL)
    {
        DCP_DestroyBitOutput(output);
    }
    EX_BufferFree(&compressed);
    EX_BufferFree(&varints);
    DCP_AllocatorDeallocate(selected, quantized);
    DCP_AllocatorDeallocate(selected, coefficients);
    if (status != DCP_OK)
    {
        *outData = DCP_NULL;
        *outLength = 0;
    }
    return status;
}

DCP_Status Jp2kDecode(const dcpU8 *encoded, dcpSize encodedLength, dcpI32 **outPixels,
                      dcpU32 *outWidth, dcpU32 *outHeight, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_BitInput *input;
    dcpU8 magic[7];
    dcpU64 value;
    dcpU32 width;
    dcpU32 height;
    dcpU32 levels;
    dcpU64 varintLengthValue;
    dcpU64 compressedLengthValue;
    dcpSize varintLength;
    dcpSize compressedLength;
    dcpU32 paddedWidth;
    dcpU32 paddedHeight;
    dcpSize count;
    dcpSize pixelCount;
    dcpU8 *compressed;
    EX_Buffer varints;
    dcpI32 *quantized;
    double *coefficients;
    dcpI32 *pixels;
    DCP_Decimal decimal;
    double step;
    dcpSize x;
    dcpSize y;
    dcpSize index;
    double rounded;
    DCP_Status status;

    if (outPixels == DCP_NULL || outWidth == DCP_NULL || outHeight == DCP_NULL ||
        encoded == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *outPixels = DCP_NULL;
    *outWidth = 0;
    *outHeight = 0;
    selected = allocator == DCP_NULL ? DCP_DefaultAllocator() : allocator;
    input = DCP_NULL;
    compressed = DCP_NULL;
    varints.data = DCP_NULL;
    varints.length = 0;
    quantized = DCP_NULL;
    coefficients = DCP_NULL;
    pixels = DCP_NULL;
    width = 0;
    height = 0;
    levels = 0;
    varintLength = 0;
    compressedLength = 0;
    paddedWidth = 0;
    paddedHeight = 0;
    count = 0;
    pixelCount = 0;
    step = 0.0;
    status = DCP_CreateByteArrayBitInput(&input, encoded, encodedLength);
    if (status == DCP_OK)
    {
        status = DCP_BitInputReadBytes(input, magic, (dcpSize)sizeof(magic));
    }
    if (status == DCP_OK && memcmp(magic, jp2kMagic, sizeof(magic)) != 0)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerRead(input, 16U, &value);
    }
    if (status == DCP_OK)
    {
        width = (dcpU32)value;
        status = DCP_UnsignedIntegerRead(input, 16U, &value);
    }
    if (status == DCP_OK)
    {
        height = (dcpU32)value;
        status = DCP_UnsignedIntegerRead(input, 8U, &value);
    }
    if (status == DCP_OK)
    {
        levels = (dcpU32)value;
        DCP_DecimalInit(&decimal);
        status = DCP_DecimalRead(input, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64, &decimal);
    }
    if (status == DCP_OK)
    {
        status = DCP_DecimalToDouble(&decimal, &step);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerRead(input, 32U, &varintLengthValue);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerRead(input, 32U, &compressedLengthValue);
    }
    if (status == DCP_OK && (width < 1U || height < 1U || levels < 1U || levels > 4U))
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status == DCP_OK && compressedLengthValue > (dcpU64)encodedLength)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status == DCP_OK)
    {
        paddedWidth = jp2kPad(width, levels);
        paddedHeight = jp2kPad(height, levels);
        if ((dcpSize)paddedWidth > ((dcpSize)-1) / (dcpSize)paddedHeight)
        {
            status = DCP_ERROR_OVERFLOW;
        }
        else
        {
            count = (dcpSize)paddedWidth * (dcpSize)paddedHeight;
            if (count > ((dcpSize)-1) / 5U || varintLengthValue > (dcpU64)count * 5U)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
            }
            else
            {
                varintLength = (dcpSize)varintLengthValue;
                compressedLength = (dcpSize)compressedLengthValue;
            }
        }
    }
    if (status == DCP_OK && compressedLength != 0)
    {
        compressed = (dcpU8 *)DCP_AllocatorAllocate(selected, compressedLength);
        if (compressed == DCP_NULL)
        {
            status = DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    if (status == DCP_OK)
    {
        status = DCP_BitInputReadBytes(input, compressed, compressedLength);
    }
    if (status == DCP_OK)
    {
        status = EX_StreamDecode(&varints, jp2kRangeDecode, DCP_NULL, compressed, compressedLength,
                                 varintLength);
    }
    if (status == DCP_OK && varints.length != varintLength)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status == DCP_OK)
    {
        quantized = (dcpI32 *)DCP_AllocatorAllocate(selected, count * sizeof(dcpI32));
        if (quantized == DCP_NULL)
        {
            status = DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    if (status == DCP_OK)
    {
        status = EX_FromVarints(varints.data, varints.length, quantized, count);
    }
    if (status == DCP_OK)
    {
        coefficients = (double *)DCP_AllocatorAllocate(selected, count * sizeof(double));
        if (coefficients == DCP_NULL)
        {
            status = DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    if (status == DCP_OK)
    {
        status = DCP_ScalarDequantize(quantized, count, step, coefficients);
    }
    if (status == DCP_OK)
    {
        status = jp2kInverseLevels(coefficients, paddedWidth, paddedHeight, levels, selected);
    }
    if (status == DCP_OK)
    {
        if ((dcpSize)width > ((dcpSize)-1) / (dcpSize)height)
        {
            status = DCP_ERROR_OVERFLOW;
        }
        else
        {
            pixelCount = (dcpSize)width * (dcpSize)height;
            pixels = (dcpI32 *)DCP_AllocatorAllocate(selected, pixelCount * sizeof(dcpI32));
            if (pixels == DCP_NULL)
            {
                status = DCP_ERROR_OUT_OF_MEMORY;
            }
        }
    }
    if (status == DCP_OK)
    {
        for (y = 0; y < (dcpSize)height; y++)
        {
            for (x = 0; x < (dcpSize)width; x++)
            {
                index = y * (dcpSize)paddedWidth + x;
                if (coefficients[index] != coefficients[index])
                {
                    rounded = 0.0;
                }
                else
                {
                    rounded = floor(coefficients[index] + 0.5);
                }
                if (rounded < 0.0)
                {
                    rounded = 0.0;
                }
                if (rounded > 255.0)
                {
                    rounded = 255.0;
                }
                pixels[y * (dcpSize)width + x] = (dcpI32)rounded;
            }
        }
        *outPixels = pixels;
        *outWidth = width;
        *outHeight = height;
        pixels = DCP_NULL;
    }
    if (pixels != DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, pixels);
    }
    if (coefficients != DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, coefficients);
    }
    if (quantized != DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, quantized);
    }
    EX_BufferFree(&varints);
    if (compressed != DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, compressed);
    }
    if (input != DCP_NULL)
    {
        DCP_DestroyBitInput(input);
    }
    return status;
}
