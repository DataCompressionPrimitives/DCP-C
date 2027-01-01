#include "vvccodec.h"

#include <float.h>
#include <string.h>

#define EXAMPLE_VVC_MINIMUM_BLOCK 4
#define EXAMPLE_VVC_MAXIMUM_BLOCK 16
#define EXAMPLE_VVC_LOOP_FILTER_THRESHOLD 8

static const dcpU8 exampleVvcMagic[7] = {'D', 'C', 'P', 'V', 'V', 'C', 1};

typedef struct ExampleVvcSplitContext
{
    const dcpI32 *original;
    dcpI32 paddedWidth;
} ExampleVvcSplitContext;

static dcpI64 exampleVvcRoundI64(double value)
{
    double shifted;
    dcpI64 truncated;

    if (!(value == value))
    {
        return 0;
    }
    shifted = value + 0.5;
    if (shifted >= 9223372036854775808.0)
    {
        return DCP_I64_MAX;
    }
    if (shifted <= -9223372036854775808.0)
    {
        return DCP_I64_MIN;
    }
    truncated = (dcpI64)shifted;
    if (shifted >= 0.0)
    {
        return truncated;
    }
    if ((double)truncated == shifted)
    {
        return truncated;
    }
    return truncated - 1;
}

static dcpI32 exampleVvcPad(dcpI32 size)
{
    return ((size + EXAMPLE_VVC_MAXIMUM_BLOCK - 1) / EXAMPLE_VVC_MAXIMUM_BLOCK) *
           EXAMPLE_VVC_MAXIMUM_BLOCK;
}

static double exampleVvcBlockVariance(const dcpI32 *frame, dcpI32 width, const DCP_QuadBlock *block)
{
    double sum;
    double sumSquares;
    double count;
    double value;
    dcpI32 row;
    dcpI32 column;

    sum = 0.0;
    sumSquares = 0.0;
    count = (double)(block->size * block->size);
    for (row = 0; row < block->size; row++)
    {
        for (column = 0; column < block->size; column++)
        {
            value = (double)frame[(dcpSize)(block->y + row) * (dcpSize)width + (dcpSize)block->x +
                                  (dcpSize)column];
            sum += value;
            sumSquares += value * value;
        }
    }
    return sumSquares / count - (sum / count) * (sum / count);
}

static dcpBool exampleVvcShouldSplit(void *userData, const DCP_QuadBlock *block)
{
    ExampleVvcSplitContext *context;

    context = (ExampleVvcSplitContext *)userData;
    return exampleVvcBlockVariance(context->original, context->paddedWidth, block) > 120.0
               ? DCP_TRUE
               : DCP_FALSE;
}

static DCP_Status exampleVvcReconstructBlock(dcpI32 *reconstructed, dcpI32 width, dcpI32 height,
                                             const DCP_QuadBlock *block, dcpI32 mode,
                                             const dcpI32 *quantized, double quantizationStep)
{
    dcpI32 prediction[256];
    double coefficients[256];
    double residual[256];
    dcpSize cells;
    dcpI32 row;
    dcpI32 column;
    dcpI32 index;
    dcpI32 value;
    DCP_Status status;

    cells = (dcpSize)block->size * (dcpSize)block->size;
    status = DCP_IntraPredict(reconstructed, width, height, block->x, block->y, block->size, mode,
                              128, prediction);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_ScalarDequantize(quantized, cells, quantizationStep, coefficients);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_DiscreteCosineTransformInverse2D(coefficients, residual, (dcpSize)block->size);
    if (status != DCP_OK)
    {
        return status;
    }
    for (row = 0; row < block->size; row++)
    {
        for (column = 0; column < block->size; column++)
        {
            index = row * block->size + column;
            value = (dcpI32)exampleVvcRoundI64((double)prediction[index] + residual[index]);
            if (value < 0)
            {
                value = 0;
            }
            if (value > 255)
            {
                value = 255;
            }
            reconstructed[(dcpSize)(block->y + row) * (dcpSize)width + (dcpSize)block->x +
                          (dcpSize)column] = value;
        }
    }
    return DCP_OK;
}

DCP_Status ExampleVvcEncode(dcpI32 width, dcpI32 height, const dcpI32 *pixels,
                            double quantizationStep, DCP_BitOutput **encodedOut)
{
    const DCP_Allocator *allocator;
    dcpI32 paddedWidth;
    dcpI32 paddedHeight;
    dcpI32 *original;
    dcpI32 *reconstructed;
    ExampleVvcSplitContext context;
    DCP_QuadBlock *blocks;
    dcpSize blockCount;
    DCP_BitOutput *varints;
    DCP_BitOutput *compressed;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    DCP_Status status;
    dcpSize blockIndex;
    dcpSize cells;
    dcpI32 prediction[256];
    double residual[256];
    double transformed[256];
    dcpI32 quantized[256];
    dcpI32 bestMode;
    dcpI64 bestSad;
    dcpI64 sad;
    dcpI32 mode;
    dcpI32 row;
    dcpI32 column;
    dcpI32 index;
    dcpI32 target;
    dcpI32 predicted;
    dcpI32 x;
    dcpI32 y;
    const dcpU8 *varintData;
    dcpSize varintLength;
    const dcpU8 *compressedData;
    dcpSize compressedLength;
    DCP_Decimal decimal;

    if (encodedOut == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *encodedOut = DCP_NULL;
    if (pixels == DCP_NULL || width <= 0 || height <= 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!(quantizationStep > 0.0) || quantizationStep > DBL_MAX)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    allocator = DCP_DefaultAllocator();
    paddedWidth = exampleVvcPad(width);
    paddedHeight = exampleVvcPad(height);
    original = DCP_NULL;
    reconstructed = DCP_NULL;
    blocks = DCP_NULL;
    blockCount = 0;
    varints = DCP_NULL;
    compressed = DCP_NULL;
    output = DCP_NULL;
    input = DCP_NULL;
    status = DCP_OK;
    if ((dcpSize)paddedWidth > ((dcpSize)-1) / (dcpSize)paddedHeight)
    {
        return DCP_ERROR_OVERFLOW;
    }
    original = (dcpI32 *)DCP_AllocatorAllocate(
        allocator, (dcpSize)paddedWidth * (dcpSize)paddedHeight * sizeof(dcpI32));
    reconstructed = (dcpI32 *)DCP_AllocatorAllocate(
        allocator, (dcpSize)paddedWidth * (dcpSize)paddedHeight * sizeof(dcpI32));
    if (original == DCP_NULL || reconstructed == DCP_NULL)
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    for (y = 0; y < paddedHeight; y++)
    {
        for (x = 0; x < paddedWidth; x++)
        {
            dcpI32 sourceY;
            dcpI32 sourceX;

            sourceY = y < height - 1 ? y : height - 1;
            sourceX = x < width - 1 ? x : width - 1;
            original[(dcpSize)y * (dcpSize)paddedWidth + (dcpSize)x] =
                pixels[(dcpSize)sourceY * (dcpSize)width + (dcpSize)sourceX];
            reconstructed[(dcpSize)y * (dcpSize)paddedWidth + (dcpSize)x] = 128;
        }
    }
    context.original = original;
    context.paddedWidth = paddedWidth;
    status = DCP_QuadtreePartition(paddedWidth, paddedHeight, EXAMPLE_VVC_MINIMUM_BLOCK,
                                   EXAMPLE_VVC_MAXIMUM_BLOCK, exampleVvcShouldSplit, &context,
                                   allocator, &blocks, &blockCount);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    status = DCP_CreateByteArrayBitOutput(&varints, allocator);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    status = DCP_Base128VarintWriteSigned(varints, (dcpI64)blockCount);
    for (blockIndex = 0; status == DCP_OK && blockIndex < blockCount; blockIndex++)
    {
        const DCP_QuadBlock *block;

        block = &blocks[blockIndex];
        cells = (dcpSize)block->size * (dcpSize)block->size;
        bestMode = DCP_INTRA_MODE_DC;
        bestSad = DCP_I64_MAX;
        for (mode = 0; mode < DCP_INTRA_MODE_COUNT; mode++)
        {
            status = DCP_IntraPredict(reconstructed, paddedWidth, paddedHeight, block->x, block->y,
                                      block->size, mode, 128, prediction);
            if (status != DCP_OK)
            {
                break;
            }
            sad = 0;
            for (row = 0; row < block->size; row++)
            {
                for (column = 0; column < block->size; column++)
                {
                    target = original[(dcpSize)(block->y + row) * (dcpSize)paddedWidth +
                                      (dcpSize)block->x + (dcpSize)column];
                    predicted = prediction[row * block->size + column];
                    sad +=
                        (dcpI64)(target - predicted < 0 ? predicted - target : target - predicted);
                }
            }
            if (sad < bestSad)
            {
                bestSad = sad;
                bestMode = mode;
            }
        }
        if (status != DCP_OK)
        {
            break;
        }
        status = DCP_IntraPredict(reconstructed, paddedWidth, paddedHeight, block->x, block->y,
                                  block->size, bestMode, 128, prediction);
        if (status != DCP_OK)
        {
            break;
        }
        for (row = 0; row < block->size; row++)
        {
            for (column = 0; column < block->size; column++)
            {
                index = row * block->size + column;
                target = original[(dcpSize)(block->y + row) * (dcpSize)paddedWidth +
                                  (dcpSize)block->x + (dcpSize)column];
                predicted = prediction[index];
                residual[index] = (double)target - (double)predicted;
            }
        }
        status = DCP_DiscreteCosineTransformForward2D(residual, transformed, (dcpSize)block->size);
        if (status == DCP_OK)
        {
            status = DCP_ScalarQuantize(transformed, cells, quantizationStep, quantized);
        }
        if (status != DCP_OK)
        {
            break;
        }
        status = DCP_Base128VarintWriteSigned(varints, (dcpI64)block->x);
        if (status == DCP_OK)
        {
            status = DCP_Base128VarintWriteSigned(varints, (dcpI64)block->y);
        }
        if (status == DCP_OK)
        {
            status = DCP_Base128VarintWriteSigned(varints, (dcpI64)block->size);
        }
        if (status == DCP_OK)
        {
            status = DCP_Base128VarintWriteSigned(varints, (dcpI64)bestMode);
        }
        for (index = 0; status == DCP_OK && (dcpSize)index < cells; index++)
        {
            status = DCP_Base128VarintWriteSigned(varints, (dcpI64)quantized[index]);
        }
        if (status == DCP_OK)
        {
            status = exampleVvcReconstructBlock(reconstructed, paddedWidth, paddedHeight, block,
                                                bestMode, quantized, quantizationStep);
        }
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(varints);
    }
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    varintData = DCP_BitOutputData(varints);
    varintLength = DCP_BitOutputSize(varints);
    status = DCP_CreateByteArrayBitOutput(&compressed, allocator);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    status = DCP_CreateByteArrayBitInput(&input, varintData, varintLength);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    status = DCP_RangeEncode(compressed, input, varintLength);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(compressed);
    }
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    compressedData = DCP_BitOutputData(compressed);
    compressedLength = DCP_BitOutputSize(compressed);
    status = DCP_CreateByteArrayBitOutput(&output, allocator);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    status = DCP_BitOutputWriteBytes(output, exampleVvcMagic, sizeof(exampleVvcMagic));
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 16U, (dcpU64)(dcpU32)width);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 16U, (dcpU64)(dcpU32)height);
    }
    if (status == DCP_OK)
    {
        status = DCP_DecimalInitFromDouble(&decimal, quantizationStep);
    }
    if (status == DCP_OK)
    {
        status = DCP_DecimalWrite(output, &decimal);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 32U, (dcpU64)varintLength);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 32U, (dcpU64)compressedLength);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBytes(output, compressedData, compressedLength);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(output);
    }
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    *encodedOut = output;
    output = DCP_NULL;

cleanup:
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(compressed);
    DCP_DestroyBitOutput(varints);
    DCP_DestroyBitOutput(output);
    if (blocks != DCP_NULL)
    {
        DCP_QuadtreeBlocksDestroy(blocks, blockCount, allocator);
    }
    DCP_AllocatorDeallocate(allocator, original);
    DCP_AllocatorDeallocate(allocator, reconstructed);
    return status;
}

static DCP_Status exampleVvcReadSignedInt(DCP_BitInput *input, dcpI32 *value)
{
    dcpI64 decoded;
    DCP_Status status;

    status = DCP_Base128VarintReadSigned(input, &decoded);
    if (status != DCP_OK)
    {
        return status;
    }
    if (decoded < ((dcpI64)(-2147483647) - 1) || decoded > (dcpI64)2147483647)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    *value = (dcpI32)decoded;
    return DCP_OK;
}

DCP_Status ExampleVvcDecode(const dcpU8 *encoded, dcpSize encodedLength, dcpI32 *widthOut,
                            dcpI32 *heightOut, dcpI32 **pixelsOut, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_BitInput *input;
    DCP_BitInput *compressedInput;
    DCP_BitInput *varintInput;
    DCP_BitOutput *varintOut;
    DCP_Status status;
    dcpU8 magic[7];
    dcpU64 widthValue;
    dcpU64 heightValue;
    dcpU64 varintLengthValue;
    dcpU64 compressedLengthValue;
    DCP_Decimal decimal;
    double quantizationStep;
    dcpU8 *compressed;
    dcpSize varintLength;
    dcpSize compressedLength;
    dcpI32 width;
    dcpI32 height;
    dcpI32 paddedWidth;
    dcpI32 paddedHeight;
    dcpI32 *reconstructed;
    dcpI32 *pixels;
    const dcpU8 *varintData;
    dcpSize varintDataLength;
    dcpI64 blockCountValue;
    dcpI32 blockCount;
    dcpI32 blockIndex;
    dcpI32 x;
    dcpI32 y;
    dcpI32 size;
    dcpI32 mode;
    dcpI32 quantized[256];
    dcpSize cells;
    dcpSize index;
    dcpI32 row;
    dcpI32 column;
    DCP_QuadBlock block;

    if (widthOut == DCP_NULL || heightOut == DCP_NULL || pixelsOut == DCP_NULL ||
        encoded == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *widthOut = 0;
    *heightOut = 0;
    *pixelsOut = DCP_NULL;
    selected = allocator == DCP_NULL ? DCP_DefaultAllocator() : allocator;
    if (selected == DCP_NULL || selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    input = DCP_NULL;
    compressedInput = DCP_NULL;
    varintInput = DCP_NULL;
    varintOut = DCP_NULL;
    compressed = DCP_NULL;
    reconstructed = DCP_NULL;
    pixels = DCP_NULL;
    status = DCP_CreateByteArrayBitInput(&input, encoded, encodedLength);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBytes(input, magic, sizeof(magic));
    if (status == DCP_OK && memcmp(magic, exampleVvcMagic, sizeof(magic)) != 0)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerRead(input, 16U, &widthValue);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerRead(input, 16U, &heightValue);
    }
    if (status == DCP_OK)
    {
        status = DCP_DecimalRead(input, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64, &decimal);
    }
    if (status == DCP_OK)
    {
        status = DCP_DecimalToDouble(&decimal, &quantizationStep);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerRead(input, 32U, &varintLengthValue);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerRead(input, 32U, &compressedLengthValue);
    }
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    if (widthValue == 0 || heightValue == 0 || widthValue > 32768U || heightValue > 32768U ||
        varintLengthValue == 0 || compressedLengthValue == 0 ||
        varintLengthValue > (dcpU64)0x7FFFFFFFU ||
        compressedLengthValue > (dcpU64)encodedLength + 65536U)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
        goto cleanup;
    }
    width = (dcpI32)widthValue;
    height = (dcpI32)heightValue;
    varintLength = (dcpSize)varintLengthValue;
    compressedLength = (dcpSize)compressedLengthValue;
    compressed = (dcpU8 *)DCP_AllocatorAllocate(selected, compressedLength);
    if (compressed == DCP_NULL)
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    status = DCP_BitInputReadBytes(input, compressed, compressedLength);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    status = DCP_CreateByteArrayBitInput(&compressedInput, compressed, compressedLength);
    if (status == DCP_OK)
    {
        status = DCP_CreateByteArrayBitOutput(&varintOut, selected);
    }
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    status = DCP_RangeDecode(compressedInput, varintOut, varintLength);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(varintOut);
    }
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    varintData = DCP_BitOutputData(varintOut);
    varintDataLength = DCP_BitOutputSize(varintOut);
    if (varintDataLength != varintLength)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
        goto cleanup;
    }
    status = DCP_CreateByteArrayBitInput(&varintInput, varintData, varintDataLength);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    status = DCP_Base128VarintReadSigned(varintInput, &blockCountValue);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    if (blockCountValue < 0 || blockCountValue > 65536 || blockCountValue > (dcpI64)0x7FFFFFFF)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
        goto cleanup;
    }
    blockCount = (dcpI32)blockCountValue;
    paddedWidth = exampleVvcPad(width);
    paddedHeight = exampleVvcPad(height);
    reconstructed = (dcpI32 *)DCP_AllocatorAllocate(
        selected, (dcpSize)paddedWidth * (dcpSize)paddedHeight * sizeof(dcpI32));
    if (reconstructed == DCP_NULL)
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    for (index = 0; index < (dcpSize)paddedWidth * (dcpSize)paddedHeight; index++)
    {
        reconstructed[index] = 128;
    }
    for (blockIndex = 0; status == DCP_OK && blockIndex < blockCount; blockIndex++)
    {
        status = exampleVvcReadSignedInt(varintInput, &x);
        if (status == DCP_OK)
        {
            status = exampleVvcReadSignedInt(varintInput, &y);
        }
        if (status == DCP_OK)
        {
            status = exampleVvcReadSignedInt(varintInput, &size);
        }
        if (status == DCP_OK)
        {
            status = exampleVvcReadSignedInt(varintInput, &mode);
        }
        if (status != DCP_OK)
        {
            break;
        }
        if (x < 0 || y < 0 || size < 1 || size > 64 || x + size > paddedWidth ||
            y + size > paddedHeight || mode < 0 || mode >= DCP_INTRA_MODE_COUNT)
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            break;
        }
        cells = (dcpSize)size * (dcpSize)size;
        for (index = 0; index < cells; index++)
        {
            status = exampleVvcReadSignedInt(varintInput, &quantized[index]);
            if (status != DCP_OK)
            {
                break;
            }
        }
        if (status != DCP_OK)
        {
            break;
        }
        block.x = x;
        block.y = y;
        block.size = size;
        status = exampleVvcReconstructBlock(reconstructed, paddedWidth, paddedHeight, &block, mode,
                                            quantized, quantizationStep);
    }
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    status = DCP_LoopFilterDeblock(reconstructed, paddedWidth, paddedHeight,
                                   EXAMPLE_VVC_MINIMUM_BLOCK, EXAMPLE_VVC_LOOP_FILTER_THRESHOLD);
    if (status != DCP_OK)
    {
        goto cleanup;
    }
    pixels = (dcpI32 *)DCP_AllocatorAllocate(selected,
                                             (dcpSize)width * (dcpSize)height * sizeof(dcpI32));
    if (pixels == DCP_NULL)
    {
        status = DCP_ERROR_OUT_OF_MEMORY;
        goto cleanup;
    }
    for (row = 0; row < height; row++)
    {
        for (column = 0; column < width; column++)
        {
            pixels[(dcpSize)row * (dcpSize)width + (dcpSize)column] =
                reconstructed[(dcpSize)row * (dcpSize)paddedWidth + (dcpSize)column];
        }
    }
    *widthOut = width;
    *heightOut = height;
    *pixelsOut = pixels;
    pixels = DCP_NULL;

cleanup:
    DCP_DestroyBitInput(varintInput);
    DCP_DestroyBitInput(compressedInput);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(varintOut);
    DCP_AllocatorDeallocate(selected, compressed);
    DCP_AllocatorDeallocate(selected, reconstructed);
    DCP_AllocatorDeallocate(selected, pixels);
    return status;
}
