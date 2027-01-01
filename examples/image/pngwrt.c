#include "pngwrt.h"

#include <string.h>

#define PNG_ADLER_MOD 65521U
#define PNG_STORED_MAX 65535U

typedef struct PNG_Buf
{
    dcpU8 *data;
    dcpSize length;
    dcpSize capacity;
    const DCP_Allocator *allocator;
} PNG_Buf;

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

static DCP_Status pngBufPutByte(PNG_Buf *buffer, dcpU8 value)
{
    DCP_Status status;

    if (buffer->length == (dcpSize)-1)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = pngBufReserve(buffer, buffer->length + 1U);
    if (status != DCP_OK)
    {
        return status;
    }
    buffer->data[buffer->length] = value;
    buffer->length++;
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

static DCP_Status pngBufPutU32BE(PNG_Buf *buffer, dcpU32 value)
{
    dcpU8 bytes[4];
    DCP_Status status;

    bytes[0] = (dcpU8)((value >> 24) & 0xFFU);
    bytes[1] = (dcpU8)((value >> 16) & 0xFFU);
    bytes[2] = (dcpU8)((value >> 8) & 0xFFU);
    bytes[3] = (dcpU8)(value & 0xFFU);
    status = pngBufPutBytes(buffer, bytes, 4U);
    return status;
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

static DCP_Status pngDeflateStored(PNG_Buf *out, const dcpU8 *raw, dcpSize rawLength)
{
    dcpSize offset;
    dcpSize chunkLength;
    dcpU32 lengthField;
    dcpU32 complement;
    dcpU32 checksum;
    dcpU8 header;
    DCP_Status status;

    status = pngBufPutByte(out, 0x78U);
    if (status == DCP_OK)
    {
        status = pngBufPutByte(out, 0x01U);
    }
    offset = 0;
    do
    {
        if (status != DCP_OK)
        {
            break;
        }
        chunkLength = rawLength - offset;
        if (chunkLength > (dcpSize)PNG_STORED_MAX)
        {
            chunkLength = (dcpSize)PNG_STORED_MAX;
        }
        header = (dcpU8)(offset + chunkLength >= rawLength ? 1U : 0U);
        status = pngBufPutByte(out, header);
        lengthField = (dcpU32)chunkLength;
        complement = (~lengthField) & 0xFFFFU;
        if (status == DCP_OK)
        {
            status = pngBufPutByte(out, (dcpU8)(lengthField & 0xFFU));
        }
        if (status == DCP_OK)
        {
            status = pngBufPutByte(out, (dcpU8)((lengthField >> 8) & 0xFFU));
        }
        if (status == DCP_OK)
        {
            status = pngBufPutByte(out, (dcpU8)(complement & 0xFFU));
        }
        if (status == DCP_OK)
        {
            status = pngBufPutByte(out, (dcpU8)((complement >> 8) & 0xFFU));
        }
        if (status == DCP_OK && chunkLength != 0)
        {
            status = pngBufPutBytes(out, raw + offset, chunkLength);
        }
        offset += chunkLength;
    } while (offset < rawLength);
    if (status == DCP_OK)
    {
        checksum = pngAdler32(raw, rawLength);
        status = pngBufPutU32BE(out, checksum);
    }
    return status;
}

static DCP_Status pngWriteChunk(PNG_Buf *png, const char *type, const dcpU8 *data, dcpSize length,
                                DCP_Crc *crc)
{
    dcpSize start;
    dcpU64 crcValue;
    DCP_Status status;

    if (length > (dcpSize)0xFFFFFFFFU)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = pngBufPutU32BE(png, (dcpU32)length);
    if (status != DCP_OK)
    {
        return status;
    }
    start = png->length;
    status = pngBufPutBytes(png, (const dcpU8 *)type, 4U);
    if (status == DCP_OK && length != 0)
    {
        status = pngBufPutBytes(png, data, length);
    }
    if (status != DCP_OK)
    {
        return status;
    }
    crcValue = 0;
    status = DCP_CrcCompute(crc, png->data + start, 4U + length, &crcValue);
    if (status != DCP_OK)
    {
        return status;
    }
    return pngBufPutU32BE(png, (dcpU32)(crcValue & 0xFFFFFFFFU));
}

DCP_Status PngWriteRgb(dcpU8 **outData, dcpSize *outLength, dcpU32 width, dcpU32 height,
                       const dcpU32 *rgb, const dcpI32 *rowFilters, dcpSize rowFilterCount,
                       const DCP_Allocator *allocator)
{
    static const dcpU8 signature[8] = {0x89U, 'P', 'N', 'G', 0x0DU, 0x0AU, 0x1AU, 0x0AU};
    const DCP_Allocator *selected;
    dcpSize scanlineBytes;
    dcpSize rawLength;
    dcpSize position;
    dcpSize y;
    dcpSize x;
    dcpU8 *raw;
    PNG_Buf compressed;
    PNG_Buf png;
    DCP_Crc *crc;
    dcpU8 ihdr[13];
    dcpI32 filter;
    dcpU32 pixel;
    dcpI32 red;
    dcpI32 green;
    dcpI32 blue;
    dcpI32 leftRed;
    dcpI32 leftGreen;
    dcpI32 leftBlue;
    dcpI32 upRed;
    dcpI32 upGreen;
    dcpI32 upBlue;
    dcpI32 upLeftRed;
    dcpI32 upLeftGreen;
    dcpI32 upLeftBlue;
    DCP_Status status;

    if (outData == DCP_NULL || outLength == DCP_NULL || rgb == DCP_NULL || width == 0 ||
        height == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *outData = DCP_NULL;
    *outLength = 0;
    selected = pngSelectAllocator(allocator);
    scanlineBytes = (dcpSize)width * 3U;
    if (scanlineBytes / 3U != (dcpSize)width)
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (scanlineBytes == (dcpSize)-1)
    {
        return DCP_ERROR_OVERFLOW;
    }
    if ((dcpSize)height > ((dcpSize)-1) / (scanlineBytes + 1U))
    {
        return DCP_ERROR_OVERFLOW;
    }
    rawLength = (dcpSize)height * (scanlineBytes + 1U);
    raw = (dcpU8 *)DCP_AllocatorAllocate(selected, rawLength);
    if (raw == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    pngBufInit(&compressed, selected);
    pngBufInit(&png, selected);
    crc = DCP_NULL;
    status = DCP_OK;
    position = 0;
    for (y = 0; status == DCP_OK && y < (dcpSize)height; y++)
    {
        if (rowFilters != DCP_NULL && rowFilterCount != 0)
        {
            filter = rowFilters[y % rowFilterCount];
        }
        else
        {
            filter = 0;
        }
        if (filter < 0 || filter > 4)
        {
            status = DCP_ERROR_INVALID_ARGUMENT;
            break;
        }
        raw[position] = (dcpU8)filter;
        position++;
        for (x = 0; status == DCP_OK && x < (dcpSize)width; x++)
        {
            pixel = rgb[y * (dcpSize)width + x];
            red = (dcpI32)((pixel >> 16) & 0xFFU);
            green = (dcpI32)((pixel >> 8) & 0xFFU);
            blue = (dcpI32)(pixel & 0xFFU);
            if (x > 0)
            {
                pixel = rgb[y * (dcpSize)width + x - 1U];
                leftRed = (dcpI32)((pixel >> 16) & 0xFFU);
                leftGreen = (dcpI32)((pixel >> 8) & 0xFFU);
                leftBlue = (dcpI32)(pixel & 0xFFU);
            }
            else
            {
                leftRed = 0;
                leftGreen = 0;
                leftBlue = 0;
            }
            if (y > 0)
            {
                pixel = rgb[(y - 1U) * (dcpSize)width + x];
                upRed = (dcpI32)((pixel >> 16) & 0xFFU);
                upGreen = (dcpI32)((pixel >> 8) & 0xFFU);
                upBlue = (dcpI32)(pixel & 0xFFU);
            }
            else
            {
                upRed = 0;
                upGreen = 0;
                upBlue = 0;
            }
            if (x > 0 && y > 0)
            {
                pixel = rgb[(y - 1U) * (dcpSize)width + x - 1U];
                upLeftRed = (dcpI32)((pixel >> 16) & 0xFFU);
                upLeftGreen = (dcpI32)((pixel >> 8) & 0xFFU);
                upLeftBlue = (dcpI32)(pixel & 0xFFU);
            }
            else
            {
                upLeftRed = 0;
                upLeftGreen = 0;
                upLeftBlue = 0;
            }
            status =
                DCP_PredictiveFilterEncode(filter, red, leftRed, upRed, upLeftRed, &raw[position]);
            if (status == DCP_OK)
            {
                position++;
                status = DCP_PredictiveFilterEncode(filter, green, leftGreen, upGreen, upLeftGreen,
                                                    &raw[position]);
            }
            if (status == DCP_OK)
            {
                position++;
                status = DCP_PredictiveFilterEncode(filter, blue, leftBlue, upBlue, upLeftBlue,
                                                    &raw[position]);
            }
            if (status == DCP_OK)
            {
                position++;
            }
        }
    }
    if (status == DCP_OK)
    {
        status = pngDeflateStored(&compressed, raw, rawLength);
    }
    if (status == DCP_OK)
    {
        status = pngBufPutBytes(&png, signature, 8U);
    }
    if (status == DCP_OK)
    {
        ihdr[0] = (dcpU8)((width >> 24) & 0xFFU);
        ihdr[1] = (dcpU8)((width >> 16) & 0xFFU);
        ihdr[2] = (dcpU8)((width >> 8) & 0xFFU);
        ihdr[3] = (dcpU8)(width & 0xFFU);
        ihdr[4] = (dcpU8)((height >> 24) & 0xFFU);
        ihdr[5] = (dcpU8)((height >> 16) & 0xFFU);
        ihdr[6] = (dcpU8)((height >> 8) & 0xFFU);
        ihdr[7] = (dcpU8)(height & 0xFFU);
        ihdr[8] = 8U;
        ihdr[9] = 2U;
        ihdr[10] = 0U;
        ihdr[11] = 0U;
        ihdr[12] = 0U;
        status = DCP_CrcCreateCrc32(&crc, selected);
    }
    if (status == DCP_OK)
    {
        status = pngWriteChunk(&png, "IHDR", ihdr, 13U, crc);
    }
    if (status == DCP_OK)
    {
        status = pngWriteChunk(&png, "IDAT", compressed.data, compressed.length, crc);
    }
    if (status == DCP_OK)
    {
        status = pngWriteChunk(&png, "IEND", DCP_NULL, 0U, crc);
    }
    if (status == DCP_OK)
    {
        *outData = png.data;
        *outLength = png.length;
        png.data = DCP_NULL;
        png.length = 0;
        png.capacity = 0;
    }
    else
    {
        *outData = DCP_NULL;
        *outLength = 0;
    }
    if (crc != DCP_NULL)
    {
        DCP_CrcDestroy(crc);
    }
    pngBufFree(&png);
    pngBufFree(&compressed);
    DCP_AllocatorDeallocate(selected, raw);
    return status;
}
