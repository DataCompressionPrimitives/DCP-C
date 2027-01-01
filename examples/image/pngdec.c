#include "pngdec.h"

#include <string.h>

#define PNG_ADLER_MOD 65521U

typedef struct PNG_Buf
{
    dcpU8 *data;
    dcpSize length;
    dcpSize capacity;
    const DCP_Allocator *allocator;
} PNG_Buf;

typedef struct PNG_Bits
{
    const dcpU8 *data;
    dcpSize length;
    dcpSize bitPos;
} PNG_Bits;

typedef struct PNG_Huff
{
    dcpU16 counts[16];
    dcpU16 symbols[288];
    dcpU32 firstCode[16];
    dcpU32 firstIndex[16];
} PNG_Huff;

static const DCP_Allocator *pngSelectAllocator(const DCP_Allocator *requested)
{
    if (requested == DCP_NULL)
    {
        return DCP_DefaultAllocator();
    }
    return requested;
}

static void pngBufInit(PNG_Buf *buffer, const DCP_Allocator *allocator)
{
    buffer->data = DCP_NULL;
    buffer->length = 0;
    buffer->capacity = 0;
    buffer->allocator = allocator;
}

static void pngBufFree(PNG_Buf *buffer)
{
    if (buffer->data != DCP_NULL)
    {
        DCP_AllocatorDeallocate(buffer->allocator, buffer->data);
    }
    buffer->data = DCP_NULL;
    buffer->length = 0;
    buffer->capacity = 0;
}

static DCP_Status pngBufReserve(PNG_Buf *buffer, dcpSize required)
{
    dcpSize newCapacity;
    dcpU8 *next;
    dcpSize index;

    if (required <= buffer->capacity)
    {
        return DCP_OK;
    }
    newCapacity = buffer->capacity == 0 ? (dcpSize)256 : buffer->capacity;
    while (newCapacity < required)
    {
        if (newCapacity > ((dcpSize)-1) / 2U)
        {
            newCapacity = required;
            break;
        }
        newCapacity *= 2U;
    }
    next = (dcpU8 *)DCP_AllocatorAllocate(buffer->allocator, newCapacity);
    if (next == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < buffer->length; index++)
    {
        next[index] = buffer->data[index];
    }
    if (buffer->data != DCP_NULL)
    {
        DCP_AllocatorDeallocate(buffer->allocator, buffer->data);
    }
    buffer->data = next;
    buffer->capacity = newCapacity;
    return DCP_OK;
}

static DCP_Status pngBufPutBytes(PNG_Buf *buffer, const dcpU8 *data, dcpSize length)
{
    DCP_Status status;
    dcpSize index;

    if (length == 0)
    {
        return DCP_OK;
    }
    if (length > (dcpSize)-1 - buffer->length)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = pngBufReserve(buffer, buffer->length + length);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < length; index++)
    {
        buffer->data[buffer->length + index] = data[index];
    }
    buffer->length += length;
    return DCP_OK;
}

static dcpU32 pngReadU32BE(const dcpU8 *data)
{
    return ((dcpU32)data[0] << 24) | ((dcpU32)data[1] << 16) | ((dcpU32)data[2] << 8) |
           (dcpU32)data[3];
}

static dcpBool pngTypeIs(const dcpU8 *type, const char *name)
{
    return type[0] == (dcpU8)name[0] && type[1] == (dcpU8)name[1] && type[2] == (dcpU8)name[2] &&
                   type[3] == (dcpU8)name[3]
               ? DCP_TRUE
               : DCP_FALSE;
}

static dcpU32 pngAdler32(const dcpU8 *data, dcpSize length)
{
    dcpU32 a;
    dcpU32 b;
    dcpSize index;

    a = 1U;
    b = 0U;
    for (index = 0; index < length; index++)
    {
        a += (dcpU32)data[index];
        if (a >= PNG_ADLER_MOD)
        {
            a -= PNG_ADLER_MOD;
        }
        b += a;
        b %= PNG_ADLER_MOD;
    }
    return (b << 16) | a;
}

static DCP_Status pngBitsRead(PNG_Bits *bits, dcpU32 count, dcpU32 *value)
{
    dcpSize totalBits;
    dcpSize index;
    dcpSize bit;
    dcpU32 result;

    if (value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (bits->length > ((dcpSize)-1) / 8U)
    {
        return DCP_ERROR_OVERFLOW;
    }
    totalBits = bits->length * 8U;
    if (bits->bitPos > totalBits || (dcpSize)count > totalBits - bits->bitPos)
    {
        return DCP_ERROR_TRUNCATED_INPUT;
    }
    result = 0;
    for (index = 0; index < (dcpSize)count; index++)
    {
        bit = (dcpSize)((bits->data[bits->bitPos >> 3] >> (bits->bitPos & 7U)) & 1U);
        result |= (dcpU32)bit << index;
        bits->bitPos++;
    }
    *value = result;
    return DCP_OK;
}

static DCP_Status pngBuildHuffman(PNG_Huff *table, const dcpU32 *lengths, dcpU32 count)
{
    dcpU32 length;
    dcpU32 symbol;
    dcpU32 countValue;
    dcpU32 offset;
    dcpU32 code;
    dcpU32 nextIndex[16];
    dcpU32 lengthCount;
    dcpU32 total;

    if (table == DCP_NULL || lengths == DCP_NULL || count > 288U)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (length = 0; length <= 15U; length++)
    {
        table->counts[length] = 0;
        table->firstCode[length] = 0;
        table->firstIndex[length] = 0;
    }
    for (symbol = 0; symbol < count; symbol++)
    {
        length = lengths[symbol];
        if (length > 15U)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        if (length != 0)
        {
            if (table->counts[length] == 65535U)
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
            table->counts[length]++;
        }
    }
    offset = 0;
    code = 0;
    for (length = 1; length <= 15U; length++)
    {
        countValue = (dcpU32)table->counts[length];
        table->firstIndex[length] = offset;
        table->firstCode[length] = code;
        if (code + countValue > ((dcpU32)1 << length))
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        offset += countValue;
        code = (code + countValue) << 1;
    }
    total = offset;
    if (total > 288U)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    for (length = 1; length <= 15U; length++)
    {
        nextIndex[length] = table->firstIndex[length];
    }
    for (symbol = 0; symbol < count; symbol++)
    {
        lengthCount = lengths[symbol];
        if (lengthCount != 0)
        {
            table->symbols[nextIndex[lengthCount]] = (dcpU16)symbol;
            nextIndex[lengthCount]++;
        }
    }
    return DCP_OK;
}

static DCP_Status pngHuffmanDecode(PNG_Huff *table, PNG_Bits *bits, dcpU32 *symbol)
{
    dcpU32 code;
    dcpU32 length;
    dcpU32 bit;
    dcpU32 countValue;
    dcpU32 firstCode;
    dcpU32 index;
    DCP_Status status;

    code = 0;
    for (length = 1; length <= 15U; length++)
    {
        status = pngBitsRead(bits, 1U, &bit);
        if (status != DCP_OK)
        {
            return status;
        }
        code = (code << 1) | bit;
        countValue = (dcpU32)table->counts[length];
        if (countValue != 0)
        {
            firstCode = table->firstCode[length];
            if (code >= firstCode && code - firstCode < countValue)
            {
                index = table->firstIndex[length] + (code - firstCode);
                *symbol = (dcpU32)table->symbols[index];
                return DCP_OK;
            }
        }
    }
    return DCP_ERROR_MALFORMED_INPUT;
}

static DCP_Status pngInflateBody(PNG_Huff *lit, PNG_Huff *dist, PNG_Bits *bits, dcpU8 *out,
                                 dcpSize expected, dcpSize *outPos)
{
    static const dcpU32 lengthBase[29] = {3U,  4U,  5U,  6U,   7U,   8U,   9U,   10U,  11U, 13U,
                                          15U, 17U, 19U, 23U,  27U,  31U,  35U,  43U,  51U, 59U,
                                          67U, 83U, 99U, 115U, 131U, 163U, 195U, 227U, 258U};
    static const dcpU32 lengthExtra[29] = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 1U, 1U,
                                           1U, 1U, 2U, 2U, 2U, 2U, 3U, 3U, 3U, 3U,
                                           4U, 4U, 4U, 4U, 5U, 5U, 5U, 5U, 0U};
    static const dcpU32 distBase[30] = {1U,    2U,    3U,    4U,     5U,     7U,    9U,    13U,
                                        17U,   25U,   33U,   49U,    65U,    97U,   129U,  193U,
                                        257U,  385U,  513U,  769U,   1025U,  1537U, 2049U, 3073U,
                                        4097U, 6145U, 8193U, 12289U, 16385U, 24577U};
    static const dcpU32 distExtra[30] = {0U, 0U, 0U,  0U,  1U,  1U,  2U,  2U,  3U,  3U,
                                         4U, 4U, 5U,  5U,  6U,  6U,  7U,  7U,  8U,  8U,
                                         9U, 9U, 10U, 10U, 11U, 11U, 12U, 12U, 13U, 13U};
    dcpU32 symbol;
    dcpU32 lengthCode;
    dcpU32 extra;
    dcpU32 length;
    dcpU32 distSymbol;
    dcpU32 distance;
    dcpSize index;
    DCP_Status status;

    for (;;)
    {
        status = pngHuffmanDecode(lit, bits, &symbol);
        if (status != DCP_OK)
        {
            return status;
        }
        if (symbol < 256U)
        {
            if (*outPos >= expected)
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
            out[*outPos] = (dcpU8)symbol;
            (*outPos)++;
            continue;
        }
        if (symbol == 256U)
        {
            return DCP_OK;
        }
        if (symbol > 285U)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        lengthCode = symbol - 257U;
        extra = 0;
        status = pngBitsRead(bits, lengthExtra[lengthCode], &extra);
        if (status != DCP_OK)
        {
            return status;
        }
        length = lengthBase[lengthCode] + extra;
        status = pngHuffmanDecode(dist, bits, &distSymbol);
        if (status != DCP_OK)
        {
            return status;
        }
        if (distSymbol > 29U)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        extra = 0;
        status = pngBitsRead(bits, distExtra[distSymbol], &extra);
        if (status != DCP_OK)
        {
            return status;
        }
        distance = distBase[distSymbol] + extra;
        if ((dcpSize)distance > *outPos)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        if ((dcpSize)length > expected - *outPos)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        for (index = 0; index < (dcpSize)length; index++)
        {
            out[*outPos] = out[*outPos - (dcpSize)distance];
            (*outPos)++;
        }
    }
}

static DCP_Status pngInflate(const dcpU8 *compressed, dcpSize compressedLength, dcpU8 *out,
                             dcpSize expected)
{
    static const dcpU32 codeOrder[19] = {16U, 17U, 18U, 0U, 8U,  7U, 9U,  6U, 10U, 5U,
                                         11U, 4U,  12U, 3U, 13U, 2U, 14U, 1U, 15U};
    PNG_Bits bits;
    PNG_Huff lit;
    PNG_Huff dist;
    PNG_Huff codeLen;
    dcpU32 fixedLitLengths[288];
    dcpU32 fixedDistLengths[32];
    dcpU32 lengths[320];
    dcpU32 codeLengthLengths[19];
    dcpU32 cmf;
    dcpU32 flg;
    dcpU32 finalBlock;
    dcpU32 blockType;
    dcpU32 value;
    dcpU32 litCount;
    dcpU32 distCount;
    dcpU32 codeCount;
    dcpU32 index;
    dcpU32 total;
    dcpU32 symbol;
    dcpU32 repeat;
    dcpU32 previousLength;
    dcpU32 storedLength;
    dcpU32 storedComplement;
    dcpU32 storedAdler;
    dcpU32 computedAdler;
    dcpSize deflateLength;
    dcpSize outPos;
    dcpSize startByte;
    DCP_Status status;

    if (compressed == DCP_NULL || out == DCP_NULL || compressedLength < 6U)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    cmf = (dcpU32)compressed[0];
    flg = (dcpU32)compressed[1];
    if ((cmf & 0x0FU) != 8U || (cmf >> 4) > 7U)
    {
        return DCP_ERROR_UNSUPPORTED;
    }
    if ((((cmf << 8) | flg) % 31U) != 0U)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    if ((flg & 0x20U) != 0U)
    {
        return DCP_ERROR_UNSUPPORTED;
    }
    deflateLength = compressedLength - 6U;
    bits.data = compressed + 2;
    bits.length = deflateLength;
    bits.bitPos = 0;
    outPos = 0;
    finalBlock = 0;
    status = DCP_OK;
    while (status == DCP_OK && finalBlock == 0U)
    {
        status = pngBitsRead(&bits, 1U, &finalBlock);
        if (status == DCP_OK)
        {
            status = pngBitsRead(&bits, 2U, &blockType);
        }
        if (status != DCP_OK)
        {
            break;
        }
        if (blockType == 0U)
        {
            if ((bits.bitPos & 7U) != 0U)
            {
                bits.bitPos = (bits.bitPos + 7U) & ~((dcpSize)7U);
            }
            status = pngBitsRead(&bits, 16U, &storedLength);
            if (status == DCP_OK)
            {
                status = pngBitsRead(&bits, 16U, &storedComplement);
            }
            if (status == DCP_OK &&
                (((storedLength ^ 0xFFFFU) & 0xFFFFU) != (storedComplement & 0xFFFFU)))
            {
                status = DCP_ERROR_MALFORMED_INPUT;
            }
            if (status == DCP_OK && (dcpSize)storedLength > expected - outPos)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
            }
            if (status == DCP_OK)
            {
                startByte = bits.bitPos >> 3;
                if (startByte > bits.length || (dcpSize)storedLength > bits.length - startByte)
                {
                    status = DCP_ERROR_TRUNCATED_INPUT;
                }
            }
            if (status == DCP_OK)
            {
                if (storedLength != 0U)
                {
                    memcpy(out + outPos, bits.data + startByte, (dcpSize)storedLength);
                    outPos += (dcpSize)storedLength;
                    bits.bitPos += (dcpSize)storedLength * 8U;
                }
            }
        }
        else if (blockType == 1U)
        {
            for (index = 0; index < 288U; index++)
            {
                if (index <= 143U)
                {
                    fixedLitLengths[index] = 8U;
                }
                else if (index <= 255U)
                {
                    fixedLitLengths[index] = 9U;
                }
                else if (index <= 279U)
                {
                    fixedLitLengths[index] = 7U;
                }
                else
                {
                    fixedLitLengths[index] = 8U;
                }
            }
            for (index = 0; index < 32U; index++)
            {
                fixedDistLengths[index] = 5U;
            }
            status = pngBuildHuffman(&lit, fixedLitLengths, 288U);
            if (status == DCP_OK)
            {
                status = pngBuildHuffman(&dist, fixedDistLengths, 32U);
            }
            if (status == DCP_OK)
            {
                status = pngInflateBody(&lit, &dist, &bits, out, expected, &outPos);
            }
        }
        else if (blockType == 2U)
        {
            status = pngBitsRead(&bits, 5U, &value);
            if (status == DCP_OK)
            {
                litCount = value + 257U;
                status = pngBitsRead(&bits, 5U, &value);
            }
            if (status == DCP_OK)
            {
                distCount = value + 1U;
                status = pngBitsRead(&bits, 4U, &value);
            }
            if (status == DCP_OK)
            {
                codeCount = value + 4U;
                if (litCount > 286U || distCount > 32U || codeCount > 19U)
                {
                    status = DCP_ERROR_MALFORMED_INPUT;
                }
            }
            if (status == DCP_OK)
            {
                for (index = 0; index < 19U; index++)
                {
                    codeLengthLengths[index] = 0U;
                }
                for (index = 0; index < codeCount; index++)
                {
                    status = pngBitsRead(&bits, 3U, &value);
                    if (status != DCP_OK)
                    {
                        break;
                    }
                    codeLengthLengths[codeOrder[index]] = value;
                }
            }
            if (status == DCP_OK)
            {
                status = pngBuildHuffman(&codeLen, codeLengthLengths, 19U);
            }
            if (status == DCP_OK)
            {
                total = litCount + distCount;
                index = 0;
                while (status == DCP_OK && index < total)
                {
                    status = pngHuffmanDecode(&codeLen, &bits, &symbol);
                    if (status != DCP_OK)
                    {
                        break;
                    }
                    if (symbol <= 15U)
                    {
                        lengths[index] = symbol;
                        index++;
                    }
                    else if (symbol == 16U)
                    {
                        if (index == 0U)
                        {
                            status = DCP_ERROR_MALFORMED_INPUT;
                            break;
                        }
                        status = pngBitsRead(&bits, 2U, &repeat);
                        if (status != DCP_OK)
                        {
                            break;
                        }
                        repeat += 3U;
                        if (repeat > total - index)
                        {
                            status = DCP_ERROR_MALFORMED_INPUT;
                            break;
                        }
                        previousLength = lengths[index - 1U];
                        while (repeat > 0U)
                        {
                            lengths[index] = previousLength;
                            index++;
                            repeat--;
                        }
                    }
                    else if (symbol == 17U)
                    {
                        status = pngBitsRead(&bits, 3U, &repeat);
                        if (status != DCP_OK)
                        {
                            break;
                        }
                        repeat += 3U;
                        if (repeat > total - index)
                        {
                            status = DCP_ERROR_MALFORMED_INPUT;
                            break;
                        }
                        while (repeat > 0U)
                        {
                            lengths[index] = 0U;
                            index++;
                            repeat--;
                        }
                    }
                    else if (symbol == 18U)
                    {
                        status = pngBitsRead(&bits, 7U, &repeat);
                        if (status != DCP_OK)
                        {
                            break;
                        }
                        repeat += 11U;
                        if (repeat > total - index)
                        {
                            status = DCP_ERROR_MALFORMED_INPUT;
                            break;
                        }
                        while (repeat > 0U)
                        {
                            lengths[index] = 0U;
                            index++;
                            repeat--;
                        }
                    }
                    else
                    {
                        status = DCP_ERROR_MALFORMED_INPUT;
                    }
                }
            }
            if (status == DCP_OK)
            {
                status = pngBuildHuffman(&lit, lengths, litCount);
            }
            if (status == DCP_OK)
            {
                status = pngBuildHuffman(&dist, lengths + litCount, distCount);
            }
            if (status == DCP_OK)
            {
                status = pngInflateBody(&lit, &dist, &bits, out, expected, &outPos);
            }
        }
        else
        {
            status = DCP_ERROR_MALFORMED_INPUT;
        }
    }
    if (status != DCP_OK)
    {
        return status;
    }
    if (outPos != expected)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    storedAdler = pngReadU32BE(compressed + compressedLength - 4U);
    computedAdler = pngAdler32(out, outPos);
    if (storedAdler != computedAdler)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    return DCP_OK;
}

DCP_Status PngDecode(PngImage *image, const dcpU8 *png, dcpSize length,
                     const DCP_Allocator *allocator)
{
    static const dcpU8 signature[8] = {0x89U, 'P', 'N', 'G', 0x0DU, 0x0AU, 0x1AU, 0x0AU};
    const DCP_Allocator *selected;
    PNG_Buf idat;
    DCP_Crc *crc;
    dcpU32 width;
    dcpU32 height;
    dcpI32 colorType;
    dcpSize position;
    dcpSize chunkLength;
    dcpSize dataStart;
    dcpSize channels;
    dcpSize scanlineBytes;
    dcpSize pixelCount;
    dcpSize pixelBytes;
    dcpSize expectedSize;
    dcpSize source;
    dcpSize rowStart;
    dcpSize x;
    dcpSize y;
    dcpSize index;
    dcpSize p;
    dcpU8 *inflated;
    dcpU8 *pixels;
    dcpU32 *argb;
    dcpU32 chunkCrc;
    dcpU64 computedCrc;
    dcpI32 filter;
    dcpU32 value;
    dcpI32 left;
    dcpI32 up;
    dcpI32 upLeft;
    dcpU8 decoded;
    dcpU32 gray;
    DCP_Status status;

    if (image == DCP_NULL || png == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    image->width = 0;
    image->height = 0;
    image->argb = DCP_NULL;
    if (length < 8U)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    for (index = 0; index < 8U; index++)
    {
        if (png[index] != signature[index])
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
    }
    selected = pngSelectAllocator(allocator);
    pngBufInit(&idat, selected);
    crc = DCP_NULL;
    inflated = DCP_NULL;
    pixels = DCP_NULL;
    argb = DCP_NULL;
    width = 0;
    height = 0;
    colorType = -1;
    channels = 0;
    scanlineBytes = 0;
    pixelCount = 0;
    pixelBytes = 0;
    expectedSize = 0;
    status = DCP_CrcCreateCrc32(&crc, selected);
    position = 8;
    while (status == DCP_OK && position <= length && length - position >= 12U)
    {
        chunkLength = (dcpSize)pngReadU32BE(png + position);
        dataStart = position + 8U;
        if (chunkLength > length - position - 12U)
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            break;
        }
        computedCrc = 0;
        status = DCP_CrcCompute(crc, png + position + 4U, 4U + chunkLength, &computedCrc);
        if (status != DCP_OK)
        {
            break;
        }
        chunkCrc = pngReadU32BE(png + dataStart + chunkLength);
        if ((dcpU32)(computedCrc & 0xFFFFFFFFU) != chunkCrc)
        {
            status = DCP_ERROR_MALFORMED_INPUT;
            break;
        }
        if (pngTypeIs(png + position + 4U, "IHDR") != 0)
        {
            if (chunkLength != 13U)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            width = pngReadU32BE(png + dataStart);
            height = pngReadU32BE(png + dataStart + 4U);
            if (width == 0U || height == 0U || png[dataStart + 8U] != 8U ||
                png[dataStart + 10U] != 0U || png[dataStart + 11U] != 0U ||
                png[dataStart + 12U] != 0U)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            colorType = (dcpI32)png[dataStart + 9U];
            if (colorType != 0 && colorType != 2 && colorType != 6)
            {
                status = DCP_ERROR_UNSUPPORTED;
                break;
            }
        }
        else if (pngTypeIs(png + position + 4U, "IDAT") != 0)
        {
            status = pngBufPutBytes(&idat, png + dataStart, chunkLength);
        }
        position += 12U + chunkLength;
        if (status == DCP_OK && pngTypeIs(png + position - chunkLength - 8U, "IEND") != 0)
        {
            break;
        }
    }
    if (status == DCP_OK && (width == 0U || height == 0U || colorType < 0))
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status == DCP_OK)
    {
        channels = colorType == 0 ? 1U : (colorType == 2 ? 3U : 4U);
        if ((dcpSize)width > ((dcpSize)-1) / channels)
        {
            status = DCP_ERROR_OVERFLOW;
        }
        else
        {
            scanlineBytes = (dcpSize)width * channels;
            if (scanlineBytes == (dcpSize)-1)
            {
                status = DCP_ERROR_OVERFLOW;
            }
            else if ((dcpSize)height > ((dcpSize)-1) / (scanlineBytes + 1U))
            {
                status = DCP_ERROR_OVERFLOW;
            }
            else
            {
                expectedSize = (dcpSize)height * (scanlineBytes + 1U);
                if ((dcpSize)width > ((dcpSize)-1) / (dcpSize)height)
                {
                    status = DCP_ERROR_OVERFLOW;
                }
                else
                {
                    pixelCount = (dcpSize)width * (dcpSize)height;
                    pixelBytes = (dcpSize)height * scanlineBytes;
                }
            }
        }
    }
    if (status == DCP_OK)
    {
        inflated = (dcpU8 *)DCP_AllocatorAllocate(selected, expectedSize);
        pixels = (dcpU8 *)DCP_AllocatorAllocate(selected, pixelBytes);
        if (inflated == DCP_NULL || pixels == DCP_NULL)
        {
            status = DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    if (status == DCP_OK)
    {
        status = pngInflate(idat.data, idat.length, inflated, expectedSize);
    }
    if (status == DCP_OK)
    {
        for (y = 0; y < (dcpSize)height; y++)
        {
            source = y * (scanlineBytes + 1U);
            filter = (dcpI32)inflated[source];
            rowStart = y * scanlineBytes;
            for (x = 0; x < scanlineBytes; x++)
            {
                value = (dcpU32)inflated[source + 1U + x];
                left = x >= channels ? (dcpI32)pixels[rowStart + x - channels] : 0;
                up = y > 0 ? (dcpI32)pixels[rowStart - scanlineBytes + x] : 0;
                upLeft = x >= channels && y > 0
                             ? (dcpI32)pixels[rowStart - scanlineBytes + x - channels]
                             : 0;
                status =
                    DCP_PredictiveFilterDecode(filter, (dcpU8)value, left, up, upLeft, &decoded);
                if (status != DCP_OK)
                {
                    status = DCP_ERROR_MALFORMED_INPUT;
                    break;
                }
                pixels[rowStart + x] = decoded;
            }
            if (status != DCP_OK)
            {
                break;
            }
        }
    }
    if (status == DCP_OK)
    {
        argb = (dcpU32 *)DCP_AllocatorAllocate(selected, pixelCount * sizeof(dcpU32));
        if (argb == DCP_NULL)
        {
            status = DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    if (status == DCP_OK)
    {
        for (index = 0; index < pixelCount; index++)
        {
            if (channels == 1U)
            {
                gray = (dcpU32)pixels[index];
                argb[index] = 0xFF000000U | (gray << 16) | (gray << 8) | gray;
            }
            else if (channels == 3U)
            {
                p = index * 3U;
                argb[index] = 0xFF000000U | ((dcpU32)pixels[p] << 16) |
                              ((dcpU32)pixels[p + 1U] << 8) | (dcpU32)pixels[p + 2U];
            }
            else
            {
                p = index * 4U;
                argb[index] = ((dcpU32)pixels[p + 3U] << 24) | ((dcpU32)pixels[p] << 16) |
                              ((dcpU32)pixels[p + 1U] << 8) | (dcpU32)pixels[p + 2U];
            }
        }
        image->width = width;
        image->height = height;
        image->argb = argb;
        argb = DCP_NULL;
    }
    if (argb != DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, argb);
    }
    if (pixels != DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, pixels);
    }
    if (inflated != DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, inflated);
    }
    if (crc != DCP_NULL)
    {
        DCP_CrcDestroy(crc);
    }
    pngBufFree(&idat);
    return status;
}

void PngImageDestroy(PngImage *image, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;

    if (image == DCP_NULL)
    {
        return;
    }
    selected = pngSelectAllocator(allocator);
    if (image->argb != DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, image->argb);
    }
    image->width = 0;
    image->height = 0;
    image->argb = DCP_NULL;
}
