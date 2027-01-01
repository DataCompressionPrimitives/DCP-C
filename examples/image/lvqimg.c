#include <dcp/dcp.h>

#include "exmetric.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static dcpI32 lvqRound(double value)
{
    if (value != value)
    {
        return 0;
    }
    return (dcpI32)floor(value + 0.5);
}

static dcpI32 lvqClamp(double value)
{
    dcpI32 rounded;

    rounded = lvqRound(value);
    if (rounded < 0)
    {
        return 0;
    }
    if (rounded > 255)
    {
        return 255;
    }
    return rounded;
}

static dcpU32 lvqBitsForIndex(dcpU32 codeCount)
{
    dcpU32 value;
    dcpU32 bits;

    if (codeCount <= 1U)
    {
        return 1U;
    }
    value = codeCount - 1U;
    bits = 0;
    while (value > 0U)
    {
        bits++;
        value >>= 1;
    }
    return bits;
}

static double lvqDistance(const double *first, const double *second, dcpSize dimension)
{
    dcpSize index;
    double difference;
    double sum;

    sum = 0.0;
    for (index = 0; index < dimension; index++)
    {
        difference = first[index] - second[index];
        sum += difference * difference;
    }
    return sqrt(sum);
}

static dcpU32 lvqFindWinner(const double *block, const double *codebook, dcpU32 actualCodes,
                            dcpSize dimension)
{
    dcpU32 winner;
    dcpU32 code;
    double bestDistance;
    double candidate;

    winner = 0U;
    bestDistance = lvqDistance(block, codebook, dimension);
    for (code = 1U; code < actualCodes; code++)
    {
        candidate = lvqDistance(block, codebook + (dcpSize)code * dimension, dimension);
        if (candidate < bestDistance)
        {
            bestDistance = candidate;
            winner = code;
        }
    }
    return winner;
}

static DCP_Status lvqCopyOutput(dcpU8 **outData, dcpSize *outLength, DCP_BitOutput *output,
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

static DCP_Status lvqEncode(dcpU8 **outData, dcpSize *outLength, dcpU32 width, dcpU32 height,
                            const dcpI32 *pixels, dcpU32 blockSize, dcpU32 codeCount, dcpU32 passes,
                            const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpU32 blocksW;
    dcpU32 blocksH;
    dcpSize blockCount;
    dcpSize dimension;
    dcpSize totalValues;
    dcpSize codeValues;
    dcpU32 actualCodes;
    dcpU32 bitsPerIndex;
    double *blocks;
    double *codebook;
    dcpSize blockIndex;
    dcpSize code;
    dcpSize dimensionIndex;
    dcpU32 by;
    dcpU32 bx;
    dcpU32 x;
    dcpU32 y;
    dcpSize sample;
    double *block;
    double *weights;
    double *vector;
    double difference;
    double learningRate;
    dcpU32 pass;
    dcpU32 winner;
    DCP_BitOutput *output;
    DCP_Status status;

    if (outData == DCP_NULL || outLength == DCP_NULL || pixels == DCP_NULL || width == 0U ||
        height == 0U || width > 65535U || height > 65535U || blockSize == 0U || blockSize > 255U ||
        codeCount < 1U || codeCount > 256U)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((width % blockSize) != 0U || (height % blockSize) != 0U)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *outData = DCP_NULL;
    *outLength = 0;
    selected = allocator == DCP_NULL ? DCP_DefaultAllocator() : allocator;
    blocksW = width / blockSize;
    blocksH = height / blockSize;
    if ((dcpSize)blocksW > ((dcpSize)-1) / (dcpSize)blocksH)
    {
        return DCP_ERROR_OVERFLOW;
    }
    blockCount = (dcpSize)blocksW * (dcpSize)blocksH;
    if (blockCount == 0U || blockCount == (dcpSize)-1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpSize)blockSize > ((dcpSize)-1) / (dcpSize)blockSize)
    {
        return DCP_ERROR_OVERFLOW;
    }
    dimension = (dcpSize)blockSize * (dcpSize)blockSize;
    actualCodes = blockCount < (dcpSize)codeCount ? (dcpU32)blockCount : codeCount;
    if (actualCodes > 255U)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (blockCount > ((dcpSize)-1) / dimension)
    {
        return DCP_ERROR_OVERFLOW;
    }
    totalValues = blockCount * dimension;
    codeValues = (dcpSize)actualCodes * dimension;
    if (totalValues > ((dcpSize)-1) / sizeof(double) || codeValues > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    blocks = (double *)DCP_AllocatorAllocate(selected, totalValues * sizeof(double));
    codebook = (double *)DCP_AllocatorAllocate(selected, codeValues * sizeof(double));
    output = DCP_NULL;
    if (blocks == DCP_NULL || codebook == DCP_NULL)
    {
        if (blocks != DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, blocks);
        }
        if (codebook != DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, codebook);
        }
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (by = 0; by < blocksH; by++)
    {
        for (bx = 0; bx < blocksW; bx++)
        {
            blockIndex = (dcpSize)by * (dcpSize)blocksW + bx;
            for (y = 0; y < blockSize; y++)
            {
                for (x = 0; x < blockSize; x++)
                {
                    blocks[blockIndex * dimension + (dcpSize)y * (dcpSize)blockSize + x] =
                        (double)pixels[((dcpSize)by * (dcpSize)blockSize + y) * (dcpSize)width +
                                       ((dcpSize)bx * (dcpSize)blockSize + x)];
                }
            }
        }
    }
    for (code = 0; code < (dcpSize)actualCodes; code++)
    {
        sample = (code * blockCount) / (dcpSize)actualCodes;
        for (dimensionIndex = 0; dimensionIndex < dimension; dimensionIndex++)
        {
            codebook[code * dimension + dimensionIndex] =
                blocks[sample * dimension + dimensionIndex];
        }
    }
    learningRate = 0.15;
    for (pass = 0; pass < passes; pass++)
    {
        for (blockIndex = 0; blockIndex < blockCount; blockIndex++)
        {
            block = blocks + blockIndex * dimension;
            winner = lvqFindWinner(block, codebook, actualCodes, dimension);
            weights = codebook + (dcpSize)winner * dimension;
            for (dimensionIndex = 0; dimensionIndex < dimension; dimensionIndex++)
            {
                difference = block[dimensionIndex] - weights[dimensionIndex];
                weights[dimensionIndex] +=
                    learningRate * difference / (1.0 + 0.5 * fabs(difference) / 255.0);
            }
        }
    }
    bitsPerIndex = lvqBitsForIndex(actualCodes);
    status = DCP_CreateByteArrayBitOutput(&output, selected);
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
        status = DCP_UnsignedIntegerWrite(output, 8U, (dcpU64)blockSize);
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 8U, (dcpU64)actualCodes);
    }
    for (code = 0; status == DCP_OK && code < (dcpSize)actualCodes; code++)
    {
        vector = codebook + code * dimension;
        for (dimensionIndex = 0; status == DCP_OK && dimensionIndex < dimension; dimensionIndex++)
        {
            status = DCP_UnsignedIntegerWrite(output, 8U, (dcpU64)lvqClamp(vector[dimensionIndex]));
        }
    }
    for (blockIndex = 0; status == DCP_OK && blockIndex < blockCount; blockIndex++)
    {
        block = blocks + blockIndex * dimension;
        winner = lvqFindWinner(block, codebook, actualCodes, dimension);
        status = DCP_UnsignedIntegerWrite(output, bitsPerIndex, (dcpU64)winner);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(output);
    }
    if (status == DCP_OK)
    {
        status = lvqCopyOutput(outData, outLength, output, selected);
    }
    if (output != DCP_NULL)
    {
        DCP_DestroyBitOutput(output);
    }
    DCP_AllocatorDeallocate(selected, codebook);
    DCP_AllocatorDeallocate(selected, blocks);
    if (status != DCP_OK)
    {
        *outData = DCP_NULL;
        *outLength = 0;
    }
    return status;
}

static DCP_Status lvqDecode(dcpI32 **outPixels, dcpU32 *outWidth, dcpU32 *outHeight,
                            const dcpU8 *encoded, dcpSize encodedLength,
                            const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_BitInput *input;
    dcpU64 value;
    dcpU32 width;
    dcpU32 height;
    dcpU32 blockSize;
    dcpU32 codeCount;
    dcpSize dimension;
    dcpSize codeValues;
    dcpSize pixelCount;
    double *codebook;
    dcpI32 *pixels;
    dcpU32 bitsPerIndex;
    dcpU32 blocksW;
    dcpU32 blocksH;
    dcpSize code;
    dcpSize dimensionIndex;
    dcpU32 by;
    dcpU32 bx;
    dcpU32 x;
    dcpU32 y;
    double *vector;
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
    codebook = DCP_NULL;
    pixels = DCP_NULL;
    width = 0;
    height = 0;
    blockSize = 0;
    codeCount = 0;
    status = DCP_CreateByteArrayBitInput(&input, encoded, encodedLength);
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
        blockSize = (dcpU32)value;
        status = DCP_UnsignedIntegerRead(input, 8U, &value);
    }
    if (status == DCP_OK)
    {
        codeCount = (dcpU32)value;
    }
    if (status == DCP_OK && (codeCount < 1U || blockSize < 1U || width == 0U || height == 0U ||
                             (width % blockSize) != 0U || (height % blockSize) != 0U))
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status == DCP_OK)
    {
        if ((dcpSize)blockSize > ((dcpSize)-1) / (dcpSize)blockSize)
        {
            status = DCP_ERROR_OVERFLOW;
        }
        else
        {
            dimension = (dcpSize)blockSize * (dcpSize)blockSize;
            if ((dcpSize)codeCount > ((dcpSize)-1) / dimension ||
                (dcpSize)codeCount * dimension > ((dcpSize)-1) / sizeof(double))
            {
                status = DCP_ERROR_OVERFLOW;
            }
            else
            {
                codeValues = (dcpSize)codeCount * dimension;
            }
        }
    }
    if (status == DCP_OK)
    {
        codebook = (double *)DCP_AllocatorAllocate(selected, codeValues * sizeof(double));
        if (codebook == DCP_NULL)
        {
            status = DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    for (code = 0; status == DCP_OK && code < (dcpSize)codeCount; code++)
    {
        for (dimensionIndex = 0; status == DCP_OK && dimensionIndex < dimension; dimensionIndex++)
        {
            status = DCP_UnsignedIntegerRead(input, 8U, &value);
            if (status == DCP_OK)
            {
                codebook[code * dimension + dimensionIndex] = (double)value;
            }
        }
    }
    bitsPerIndex = lvqBitsForIndex(codeCount);
    blocksW = width / blockSize;
    blocksH = height / blockSize;
    if (status == DCP_OK)
    {
        if ((dcpSize)width > ((dcpSize)-1) / (dcpSize)height ||
            (dcpSize)width * (dcpSize)height > ((dcpSize)-1) / sizeof(dcpI32))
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
    for (by = 0; status == DCP_OK && by < blocksH; by++)
    {
        for (bx = 0; status == DCP_OK && bx < blocksW; bx++)
        {
            status = DCP_UnsignedIntegerRead(input, bitsPerIndex, &value);
            if (status == DCP_OK && value >= (dcpU64)codeCount)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
            }
            if (status == DCP_OK)
            {
                vector = codebook + (dcpSize)value * dimension;
                for (y = 0; y < blockSize; y++)
                {
                    for (x = 0; x < blockSize; x++)
                    {
                        pixels[((dcpSize)by * (dcpSize)blockSize + y) * (dcpSize)width +
                               ((dcpSize)bx * (dcpSize)blockSize + x)] =
                            lvqRound(vector[(dcpSize)y * (dcpSize)blockSize + x]);
                    }
                }
            }
        }
    }
    if (status == DCP_OK)
    {
        *outPixels = pixels;
        *outWidth = width;
        *outHeight = height;
        pixels = DCP_NULL;
    }
    if (pixels != DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, pixels);
    }
    if (codebook != DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, codebook);
    }
    if (input != DCP_NULL)
    {
        DCP_DestroyBitInput(input);
    }
    return status;
}

static void lvqSampleImage(dcpI32 *pixels, dcpU32 width, dcpU32 height)
{
    dcpU32 x;
    dcpU32 y;
    dcpI32 dx;
    dcpI32 dy;
    dcpI32 metric;
    dcpI32 ring;
    dcpI32 value;

    for (y = 0; y < height; y++)
    {
        for (x = 0; x < width; x++)
        {
            dx = (dcpI32)x - (dcpI32)(width / 2U);
            dy = (dcpI32)y - (dcpI32)(height / 2U);
            metric = dx * dx + dy * dy - 100;
            if (metric < 0)
            {
                metric = -metric;
            }
            ring = metric < 40 ? 90 : 0;
            value = 30 + (dcpI32)((x * 120U) / width) + (dcpI32)((y * 80U) / height) + ring;
            if (value < 0)
            {
                value = 0;
            }
            if (value > 255)
            {
                value = 255;
            }
            pixels[y * width + x] = value;
        }
    }
}

int main(void)
{
    const dcpU32 width = 64U;
    const dcpU32 height = 48U;
    const dcpSize pixelCount = 64U * 48U;
    dcpI32 *pixels;
    dcpU8 *encoded;
    dcpSize encodedLength;
    dcpI32 *decoded;
    dcpU32 decodedWidth;
    dcpU32 decodedHeight;
    double psnr;
    DCP_Status status;
    int ok;

    pixels = (dcpI32 *)DCP_AllocatorAllocate(DCP_DefaultAllocator(), pixelCount * sizeof(dcpI32));
    if (pixels == DCP_NULL)
    {
        return 1;
    }
    lvqSampleImage(pixels, width, height);
    encoded = DCP_NULL;
    encodedLength = 0;
    status = lvqEncode(&encoded, &encodedLength, width, height, pixels, 4U, 32U, 4U, DCP_NULL);
    decoded = DCP_NULL;
    decodedWidth = 0;
    decodedHeight = 0;
    if (status == DCP_OK)
    {
        status =
            lvqDecode(&decoded, &decodedWidth, &decodedHeight, encoded, encodedLength, DCP_NULL);
    }
    psnr = 0.0;
    if (status == DCP_OK && decodedWidth == width && decodedHeight == height)
    {
        psnr = EX_Psnr(pixels, decoded, pixelCount);
    }
    printf("LVQ image %ux%u -> %lu bytes (raw %lu bytes), PSNR=%.2f dB\n", (unsigned int)width,
           (unsigned int)height, (unsigned long)encodedLength, (unsigned long)pixelCount, psnr);
    ok = status == DCP_OK && decodedWidth == width && decodedHeight == height && psnr > 20.0 &&
         encodedLength < pixelCount / 2U;
    if (!ok)
    {
        printf("LVQ validation failed: %s\n", DCP_StatusString(status));
    }
    if (decoded != DCP_NULL)
    {
        DCP_AllocatorDeallocate(DCP_DefaultAllocator(), decoded);
    }
    if (encoded != DCP_NULL)
    {
        DCP_AllocatorDeallocate(DCP_DefaultAllocator(), encoded);
    }
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), pixels);
    return ok ? 0 : 1;
}
