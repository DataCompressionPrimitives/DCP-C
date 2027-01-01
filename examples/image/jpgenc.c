#include "jpgenc.h"

#include <string.h>

static const dcpI32 jpegZigzag[64] = {
    0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,  12, 19, 26, 33, 40, 48,
    41, 34, 27, 20, 13, 6,  7,  14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23,
    30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};

static const dcpI32 jpegQuantization[64] = {
    16, 11, 10, 16, 24,  40,  51,  61,  12, 12, 14, 19, 26,  58,  60,  55,
    14, 13, 16, 24, 40,  57,  69,  56,  14, 17, 22, 29, 51,  87,  80,  62,
    18, 22, 37, 56, 68,  109, 103, 77,  24, 35, 55, 64, 81,  104, 113, 92,
    49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99};

static const dcpI32 jpegDcBits[16] = {0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0};
static const dcpI32 jpegDcValues[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
static const dcpI32 jpegAcBits[16] = {0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 125};
static const dcpI32 jpegAcValues[162] = {
    0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61,
    0x07, 0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xa1, 0x08, 0x23, 0x42, 0xb1, 0xc1, 0x15, 0x52,
    0xd1, 0xf0, 0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0a, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x25,
    0x26, 0x27, 0x28, 0x29, 0x2a, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x43, 0x44, 0x45,
    0x46, 0x47, 0x48, 0x49, 0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x63, 0x64,
    0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x83,
    0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99,
    0x9a, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6,
    0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2, 0xd3,
    0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xe1, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8,
    0xe9, 0xea, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa};

static dcpU32 jpegDcCode[256];
static dcpU32 jpegDcLength[256];
static dcpU32 jpegAcCode[256];
static dcpU32 jpegAcLength[256];
static int jpegTablesReady = 0;

typedef struct JpegBits
{
    DCP_BitOutput *output;
    dcpU32 current;
    dcpU32 bitCount;
    DCP_Status status;
} JpegBits;

static void jpegBuildHuffman(const dcpI32 *bits, const dcpI32 *values, dcpU32 *codes,
                             dcpU32 *lengths)
{
    dcpU32 code;
    dcpU32 valueIndex;
    dcpU32 length;
    dcpU32 count;
    dcpU32 symbol;

    code = 0;
    valueIndex = 0;
    for (length = 1; length <= 16U; length++)
    {
        for (count = 0; count < (dcpU32)bits[length - 1U]; count++)
        {
            symbol = (dcpU32)values[valueIndex] & 0xFFU;
            valueIndex++;
            codes[symbol] = code;
            lengths[symbol] = length;
            code++;
        }
        code <<= 1;
    }
}

static void jpegEnsureTables(void)
{
    if (jpegTablesReady == 0)
    {
        jpegBuildHuffman(jpegDcBits, jpegDcValues, jpegDcCode, jpegDcLength);
        jpegBuildHuffman(jpegAcBits, jpegAcValues, jpegAcCode, jpegAcLength);
        jpegTablesReady = 1;
    }
}

static dcpU32 jpegCategory(dcpI32 value)
{
    dcpU32 magnitude;
    dcpU32 category;

    magnitude = value < 0 ? (dcpU32)(-value) : (dcpU32)value;
    category = 0;
    while (magnitude > 0U)
    {
        category++;
        magnitude >>= 1;
    }
    return category;
}

static void jpegEmitByte(JpegBits *bits, dcpU32 value)
{
    if (bits->status != DCP_OK)
    {
        return;
    }
    bits->status = DCP_BitOutputWriteByte(bits->output, (dcpU8)(value & 0xFFU));
    if (bits->status == DCP_OK && (value & 0xFFU) == 0xFFU)
    {
        bits->status = DCP_BitOutputWriteByte(bits->output, 0x00U);
    }
}

static void jpegBitsWrite(JpegBits *bits, dcpU32 value, dcpU32 length)
{
    dcpU32 bit;

    if (bits->status != DCP_OK)
    {
        return;
    }
    for (bit = length; bit > 0U; bit--)
    {
        bits->current = (bits->current << 1) | ((value >> (bit - 1U)) & 1U);
        bits->bitCount++;
        if (bits->bitCount == 8U)
        {
            jpegEmitByte(bits, bits->current);
            bits->current = 0;
            bits->bitCount = 0;
            if (bits->status != DCP_OK)
            {
                return;
            }
        }
    }
}

static void jpegWriteMagnitude(JpegBits *bits, dcpI32 value, dcpU32 length)
{
    dcpU32 encoded;

    if (length == 0U || bits->status != DCP_OK)
    {
        return;
    }
    if (value >= 0)
    {
        encoded = (dcpU32)value;
    }
    else
    {
        encoded = (dcpU32)(value - 1) & ((((dcpU32)1) << length) - 1U);
    }
    jpegBitsWrite(bits, encoded, length);
}

static void jpegBitsFinish(JpegBits *bits)
{
    dcpU32 padding;

    if (bits->status != DCP_OK || bits->bitCount == 0U)
    {
        return;
    }
    padding = 8U - bits->bitCount;
    jpegBitsWrite(bits, (((dcpU32)1) << padding) - 1U, padding);
}

static void jpegEncodeBlock(JpegBits *bits, dcpI32 dcDifference, const dcpI32 *coefficients)
{
    dcpU32 dcCategory;
    dcpU32 zeroRun;
    dcpU32 zigzagIndex;
    dcpI32 value;
    dcpU32 category;
    dcpU32 symbol;

    if (bits->status != DCP_OK)
    {
        return;
    }
    dcCategory = jpegCategory(dcDifference);
    jpegBitsWrite(bits, jpegDcCode[dcCategory], jpegDcLength[dcCategory]);
    jpegWriteMagnitude(bits, dcDifference, dcCategory);
    zeroRun = 0;
    for (zigzagIndex = 1U; zigzagIndex < 64U; zigzagIndex++)
    {
        value = coefficients[jpegZigzag[zigzagIndex]];
        if (value == 0)
        {
            zeroRun++;
            continue;
        }
        while (zeroRun >= 16U)
        {
            jpegBitsWrite(bits, jpegAcCode[0xF0], jpegAcLength[0xF0]);
            zeroRun -= 16U;
        }
        category = jpegCategory(value);
        symbol = (zeroRun << 4) | category;
        jpegBitsWrite(bits, jpegAcCode[symbol], jpegAcLength[symbol]);
        jpegWriteMagnitude(bits, value, category);
        zeroRun = 0;
    }
    if (zeroRun > 0U)
    {
        jpegBitsWrite(bits, jpegAcCode[0x00], jpegAcLength[0x00]);
    }
}

static DCP_Status jpegWriteMarker(DCP_BitOutput *output, dcpU32 marker)
{
    DCP_Status status;

    status = DCP_BitOutputWriteByte(output, 0xFFU);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)marker);
    }
    return status;
}

static DCP_Status jpegWriteBytes(DCP_BitOutput *output, const dcpU8 *data, dcpSize length)
{
    return DCP_BitOutputWriteBytes(output, data, length);
}

static DCP_Status jpegWriteApp0(DCP_BitOutput *output)
{
    static const dcpU8 body[16] = {0x00U, 0x10U, 'J',   'F',   'I',   'F',   0x00U, 0x01U,
                                   0x01U, 0x00U, 0x00U, 0x01U, 0x00U, 0x01U, 0x00U, 0x00U};
    DCP_Status status;

    status = jpegWriteMarker(output, 0xE0U);
    if (status == DCP_OK)
    {
        status = jpegWriteBytes(output, body, (dcpSize)sizeof(body));
    }
    return status;
}

static DCP_Status jpegWriteDqt(DCP_BitOutput *output)
{
    dcpU32 index;
    DCP_Status status;

    status = jpegWriteMarker(output, 0xDBU);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, 0x00U);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, 67U);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, 0x00U);
    }
    for (index = 0; status == DCP_OK && index < 64U; index++)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)jpegQuantization[jpegZigzag[index]]);
    }
    return status;
}

static DCP_Status jpegWriteSof0(DCP_BitOutput *output, dcpU32 width, dcpU32 height)
{
    DCP_Status status;

    status = jpegWriteMarker(output, 0xC0U);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, 0x00U);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, 11U);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, 8U);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)((height >> 8) & 0xFFU));
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)(height & 0xFFU));
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)((width >> 8) & 0xFFU));
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)(width & 0xFFU));
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, 1U);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, 1U);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, 0x11U);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, 0U);
    }
    return status;
}

static DCP_Status jpegWriteDht(DCP_BitOutput *output, dcpU32 tableInfo, const dcpI32 *bits,
                               const dcpI32 *values, dcpSize valueCount)
{
    dcpSize length;
    dcpSize index;
    DCP_Status status;

    length = 3U + 16U + valueCount;
    status = jpegWriteMarker(output, 0xC4U);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)((length >> 8) & 0xFFU));
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)(length & 0xFFU));
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)tableInfo);
    }
    for (index = 0; status == DCP_OK && index < 16U; index++)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)bits[index]);
    }
    for (index = 0; status == DCP_OK && index < valueCount; index++)
    {
        status = DCP_BitOutputWriteByte(output, (dcpU8)values[index]);
    }
    return status;
}

static DCP_Status jpegWriteSos(DCP_BitOutput *output)
{
    static const dcpU8 body[8] = {0x00U, 0x08U, 0x01U, 0x01U, 0x00U, 0x00U, 0x3FU, 0x00U};
    DCP_Status status;

    status = jpegWriteMarker(output, 0xDAU);
    if (status == DCP_OK)
    {
        status = jpegWriteBytes(output, body, (dcpSize)sizeof(body));
    }
    return status;
}

DCP_Status JpegEncodeGrayscale(dcpU8 **outData, dcpSize *outLength, dcpU32 width, dcpU32 height,
                               const dcpI32 *pixels, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_BitOutput *output;
    JpegBits bits;
    double block[64];
    double transformed[64];
    dcpI32 coefficients[64];
    dcpI32 quantizedValue;
    dcpI32 dc;
    dcpI32 previousDc;
    dcpU32 blockX;
    dcpU32 blockY;
    dcpU32 x;
    dcpU32 y;
    dcpU32 px;
    dcpU32 py;
    dcpU32 natural;
    dcpSize outSize;
    dcpU8 *copy;
    DCP_Status status;

    if (outData == DCP_NULL || outLength == DCP_NULL || pixels == DCP_NULL || width == 0U ||
        height == 0U)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *outData = DCP_NULL;
    *outLength = 0;
    selected = allocator == DCP_NULL ? DCP_DefaultAllocator() : allocator;
    if ((dcpSize)width > ((dcpSize)-1) / (dcpSize)height)
    {
        return DCP_ERROR_OVERFLOW;
    }
    jpegEnsureTables();
    output = DCP_NULL;
    status = DCP_CreateByteArrayBitOutput(&output, selected);
    if (status == DCP_OK)
    {
        status = jpegWriteMarker(output, 0xD8U);
    }
    if (status == DCP_OK)
    {
        status = jpegWriteApp0(output);
    }
    if (status == DCP_OK)
    {
        status = jpegWriteDqt(output);
    }
    if (status == DCP_OK)
    {
        status = jpegWriteSof0(output, width, height);
    }
    if (status == DCP_OK)
    {
        status = jpegWriteDht(output, 0x00U, jpegDcBits, jpegDcValues,
                              (dcpSize)(sizeof(jpegDcValues) / sizeof(jpegDcValues[0])));
    }
    if (status == DCP_OK)
    {
        status = jpegWriteDht(output, 0x10U, jpegAcBits, jpegAcValues,
                              (dcpSize)(sizeof(jpegAcValues) / sizeof(jpegAcValues[0])));
    }
    if (status == DCP_OK)
    {
        status = jpegWriteSos(output);
    }
    bits.output = output;
    bits.current = 0;
    bits.bitCount = 0;
    bits.status = status;
    previousDc = 0;
    for (blockY = 0; bits.status == DCP_OK && blockY < height; blockY += 8U)
    {
        for (blockX = 0; bits.status == DCP_OK && blockX < width; blockX += 8U)
        {
            for (y = 0; y < 8U; y++)
            {
                py = blockY + y < height ? blockY + y : height - 1U;
                for (x = 0; x < 8U; x++)
                {
                    px = blockX + x < width ? blockX + x : width - 1U;
                    block[y * 8U + x] =
                        (double)(dcpI32)(pixels[(dcpSize)py * (dcpSize)width + px] & 0xFF) - 128.0;
                }
            }
            bits.status = DCP_DiscreteCosineTransformForward2D(block, transformed, 8U);
            if (bits.status != DCP_OK)
            {
                break;
            }
            for (natural = 0; natural < 64U; natural++)
            {
                bits.status = DCP_ScalarQuantizeValue(
                    transformed[natural], (double)jpegQuantization[natural], &quantizedValue);
                if (bits.status != DCP_OK)
                {
                    break;
                }
                coefficients[natural] = quantizedValue;
            }
            if (bits.status != DCP_OK)
            {
                break;
            }
            dc = coefficients[0];
            jpegEncodeBlock(&bits, dc - previousDc, coefficients);
            previousDc = dc;
        }
    }
    jpegBitsFinish(&bits);
    status = bits.status;
    if (status == DCP_OK)
    {
        status = jpegWriteMarker(output, 0xD9U);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(output);
    }
    if (status == DCP_OK)
    {
        outSize = DCP_BitOutputSize(output);
        copy = (dcpU8 *)DCP_AllocatorAllocate(selected, outSize);
        if (copy == DCP_NULL)
        {
            status = DCP_ERROR_OUT_OF_MEMORY;
        }
        else
        {
            memcpy(copy, DCP_BitOutputData(output), outSize);
            *outData = copy;
            *outLength = outSize;
        }
    }
    if (output != DCP_NULL)
    {
        DCP_DestroyBitOutput(output);
    }
    if (status != DCP_OK)
    {
        *outData = DCP_NULL;
        *outLength = 0;
    }
    return status;
}
