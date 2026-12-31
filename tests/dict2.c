#include "dcp/dcp.h"
#include "dcp/codes/snappy.h"
#include "dcp/codes/zstd.h"
#include "dcp/codes/brotli.h"
#include "dcp/codes/dcb.h"
#include "dcp/codes/dcz.h"
#include "dcp/codes/dict.h"

#include <stdio.h>
#include <string.h>

static int gFailures = 0;

#define CHECK(condition)                                                                           \
    do                                                                                             \
    {                                                                                              \
        if (!(condition))                                                                          \
        {                                                                                          \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);                            \
            gFailures++;                                                                           \
        }                                                                                          \
    } while (0)

typedef DCP_Status (*DcpEncodeFn)(DCP_BitOutput *, DCP_BitInput *, dcpSize);
typedef DCP_Status (*DcpDecodeFn)(DCP_BitInput *, DCP_BitOutput *, dcpSize);

static dcpSize appendBytes(dcpU8 *destination, dcpSize position, const dcpU8 *source,
                           dcpSize length)
{
    dcpSize index;

    for (index = 0; index < length; index++)
    {
        destination[position] = source[index];
        position++;
    }
    return position;
}

static dcpSize appendText(dcpU8 *destination, dcpSize position, const char *text)
{
    dcpSize index;

    index = 0;
    while (text[index] != '\0')
    {
        destination[position] = (dcpU8)text[index];
        position++;
        index++;
    }
    return position;
}

static dcpSize appendLittleEndian(dcpU8 *destination, dcpSize position, dcpU64 value,
                                  dcpU32 byteCount)
{
    dcpU32 index;

    for (index = 0; index < byteCount; index++)
    {
        destination[position] = (dcpU8)((value >> (8u * index)) & 0xFFu);
        position++;
    }
    return position;
}

static void checkEncoded(const char *name, DcpEncodeFn encode, const dcpU8 *input,
                         dcpSize inputLength, const dcpU8 *expected, dcpSize expectedLength)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *stream;
    DCP_Status status;

    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, input, inputLength) == DCP_OK);
    if (encoded == DCP_NULL || stream == DCP_NULL)
    {
        DCP_DestroyBitInput(stream);
        DCP_DestroyBitOutput(encoded);
        return;
    }
    status = encode(encoded, stream, inputLength);
    if (status != DCP_OK)
    {
        printf("FAIL %s: encode returned %s\n", name, DCP_StatusString(status));
        gFailures++;
    }
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    if (DCP_BitOutputSize(encoded) != expectedLength)
    {
        printf("FAIL %s: encoded size %u expected %u\n", name,
               (unsigned int)DCP_BitOutputSize(encoded), (unsigned int)expectedLength);
        gFailures++;
    }
    else if (expectedLength != 0)
    {
        if (memcmp(DCP_BitOutputData(encoded), expected, expectedLength) != 0)
        {
            printf("FAIL %s: encoded bytes differ\n", name);
            gFailures++;
        }
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(encoded);
}

static dcpSize measureEncoded(const char *name, DcpEncodeFn encode, const dcpU8 *input,
                              dcpSize inputLength)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *stream;
    dcpSize encodedLength;

    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, input, inputLength) == DCP_OK);
    if (encoded == DCP_NULL || stream == DCP_NULL)
    {
        DCP_DestroyBitInput(stream);
        DCP_DestroyBitOutput(encoded);
        return 0;
    }
    if (encode(encoded, stream, inputLength) != DCP_OK)
    {
        printf("FAIL %s: encode failed\n", name);
        gFailures++;
    }
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    encodedLength = DCP_BitOutputSize(encoded);
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(encoded);
    return encodedLength;
}

static void checkRoundTrip(const char *name, DcpEncodeFn encode, DcpDecodeFn decode,
                           const dcpU8 *input, dcpSize length)
{
    DCP_BitOutput *encoded;
    DCP_BitOutput *decoded;
    DCP_BitInput *stream;
    DCP_Status status;

    encoded = DCP_NULL;
    decoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, input, length) == DCP_OK);
    if (encoded == DCP_NULL || stream == DCP_NULL)
    {
        DCP_DestroyBitInput(stream);
        DCP_DestroyBitOutput(encoded);
        return;
    }
    status = encode(encoded, stream, length);
    if (status != DCP_OK)
    {
        printf("FAIL %s: encode returned %s\n", name, DCP_StatusString(status));
        gFailures++;
    }
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    DCP_DestroyBitInput(stream);
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(encoded);
        return;
    }
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitInput(&stream, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    if (stream == DCP_NULL || decoded == DCP_NULL)
    {
        DCP_DestroyBitInput(stream);
        DCP_DestroyBitOutput(decoded);
        DCP_DestroyBitOutput(encoded);
        return;
    }
    status = decode(stream, decoded, length);
    if (status != DCP_OK)
    {
        printf("FAIL %s: decode returned %s\n", name, DCP_StatusString(status));
        gFailures++;
    }
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    if (DCP_BitOutputSize(decoded) != length)
    {
        printf("FAIL %s: decoded size %u expected %u\n", name,
               (unsigned int)DCP_BitOutputSize(decoded), (unsigned int)length);
        gFailures++;
    }
    else if (length != 0)
    {
        CHECK(memcmp(DCP_BitOutputData(decoded), input, length) == 0);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
}

static void checkDecodeStatus(const char *name, DcpDecodeFn decode, const dcpU8 *data,
                              dcpSize dataLength, dcpSize outputLength, DCP_Status expected)
{
    DCP_BitInput *stream;
    DCP_BitOutput *output;
    DCP_Status status;

    stream = DCP_NULL;
    output = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitInput(&stream, data, dataLength) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    if (stream == DCP_NULL || output == DCP_NULL)
    {
        DCP_DestroyBitInput(stream);
        DCP_DestroyBitOutput(output);
        return;
    }
    status = decode(stream, output, outputLength);
    if (status != expected)
    {
        printf("FAIL %s: decode returned %s expected %s\n", name, DCP_StatusString(status),
               DCP_StatusString(expected));
        gFailures++;
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(output);
}

static void checkDecodeOutput(const char *name, DcpDecodeFn decode, const dcpU8 *data,
                              dcpSize dataLength, dcpSize outputLength, const dcpU8 *expected,
                              dcpSize expectedLength)
{
    DCP_BitInput *stream;
    DCP_BitOutput *output;
    DCP_Status status;

    stream = DCP_NULL;
    output = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitInput(&stream, data, dataLength) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    if (stream == DCP_NULL || output == DCP_NULL)
    {
        DCP_DestroyBitInput(stream);
        DCP_DestroyBitOutput(output);
        return;
    }
    status = decode(stream, output, outputLength);
    if (status != DCP_OK)
    {
        printf("FAIL %s: decode returned %s\n", name, DCP_StatusString(status));
        gFailures++;
    }
    if (DCP_BitOutputSize(output) != expectedLength)
    {
        printf("FAIL %s: decoded size %u expected %u\n", name,
               (unsigned int)DCP_BitOutputSize(output), (unsigned int)expectedLength);
        gFailures++;
    }
    else if (expectedLength != 0)
    {
        CHECK(memcmp(DCP_BitOutputData(output), expected, expectedLength) == 0);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(output);
}

static void testSnappy(void)
{
    static const dcpU8 single[] = {7};
    static const dcpU8 singleEncoded[] = {0x01, 0x00, 0x07};
    static const dcpU8 emptyEncoded[] = {0x00};
    static const dcpU8 abcd[] = {"abcdabcd"};
    static const dcpU8 abcdEncoded[] = {0x08, 0x0C, 'a', 'b', 'c', 'd', 0x0E, 0x04, 0x00};
    static const dcpU8 badVarintTrunc[] = {0x80};
    static const dcpU8 badVarintLong[] = {0x80, 0x80, 0x80, 0x80, 0x80, 0x80};
    static const dcpU8 badVarintRange[] = {0xFF, 0xFF, 0xFF, 0xFF, 0x0F};
    static const dcpU8 badLiteralLen[] = {1, 0x04};
    static const dcpU8 badLiteralLenTrunc[] = {1, 0xF0};
    static const dcpU8 badLiteralLenRange[] = {1, 0xF4, 0xFF, 0xFF, 0xFF, 0xFF};
    static const dcpU8 badLiteralDataTrunc[] = {1, 0x00};
    static const dcpU8 badCopy1Trunc[] = {8, 0x01};
    static const dcpU8 badCopy2Trunc[] = {8, 0x0C, 'a', 'b', 'c', 'd', 0x05};
    static const dcpU8 badCopy4Trunc[] = {8, 0x0C, 'a', 'b', 'c', 'd', 0x07, 4, 0};
    static const dcpU8 badCopyZeroOffset[] = {8, 0x0C, 'a', 'b', 'c', 'd', 0x01, 0};
    static const dcpU8 badCopyOffsetTooFar[] = {8, 0x0C, 'a', 'b', 'c', 'd', 0x01, 5};
    static const dcpU8 badCopyLengthOverrun[] = {8, 0x0C, 'a', 'b', 'c', 'd', 0x11, 4};
    static const dcpU8 badCopySecondTrunc[] = {9, 0x0C, 'a', 'b', 'c', 'd', 0x02, 4, 0};
    static const dcpU8 validCopy1[] = {8, 0x0C, 'a', 'b', 'c', 'd', 0x01, 4};
    static const dcpU8 validCopy4[] = {8, 0x0C, 'a', 'b', 'c', 'd', 0x0F, 4, 0, 0, 0};
    static const dcpU8 text[] = "Dictionary encoding: BPE, n-gram, LZ, Snappy, Zstandard, Brotli.";
    static const dcpU8 abracadabra[] = "abracadabra abracadabra abracadabra";
    dcpU8 allBytes[256];
    dcpU8 pattern[2048];
    dcpU8 repeated[10000];
    DCP_BitOutput *output;
    dcpSize index;

    for (index = 0; index < 256; index++)
    {
        allBytes[index] = (dcpU8)index;
    }
    for (index = 0; index < 2048; index++)
    {
        pattern[index] = (dcpU8)("abcde"[index % 5u]);
    }
    for (index = 0; index < 10000; index++)
    {
        repeated[index] = 's';
    }

    checkEncoded("snappy empty", DCP_SnappyEncode, single, 0, emptyEncoded, sizeof(emptyEncoded));
    checkEncoded("snappy single", DCP_SnappyEncode, single, sizeof(single), singleEncoded,
                 sizeof(singleEncoded));
    checkEncoded("snappy abcd", DCP_SnappyEncode, abcd, 8, abcdEncoded, sizeof(abcdEncoded));
    checkRoundTrip("snappy empty", DCP_SnappyEncode, DCP_SnappyDecode, single, 0);
    checkRoundTrip("snappy single", DCP_SnappyEncode, DCP_SnappyDecode, single, sizeof(single));
    checkRoundTrip("snappy text", DCP_SnappyEncode, DCP_SnappyDecode, text, sizeof(text) - 1);
    checkRoundTrip("snappy abracadabra", DCP_SnappyEncode, DCP_SnappyDecode, abracadabra,
                   sizeof(abracadabra) - 1);
    checkRoundTrip("snappy all bytes", DCP_SnappyEncode, DCP_SnappyDecode, allBytes,
                   sizeof(allBytes));
    checkRoundTrip("snappy pattern", DCP_SnappyEncode, DCP_SnappyDecode, pattern, sizeof(pattern));
    checkRoundTrip("snappy repeated", DCP_SnappyEncode, DCP_SnappyDecode, repeated,
                   sizeof(repeated));
    CHECK(measureEncoded("snappy compressed repeated", DCP_SnappyEncode, repeated,
                         sizeof(repeated)) < sizeof(repeated) / 10);

    checkDecodeOutput("snappy copy1", DCP_SnappyDecode, validCopy1, sizeof(validCopy1), 8, abcd, 8);
    checkDecodeOutput("snappy copy4", DCP_SnappyDecode, validCopy4, sizeof(validCopy4), 8, abcd, 8);
    checkDecodeStatus("snappy truncated varint", DCP_SnappyDecode, badVarintTrunc,
                      sizeof(badVarintTrunc), 0, DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("snappy long varint", DCP_SnappyDecode, badVarintLong, sizeof(badVarintLong),
                      0, DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("snappy range varint", DCP_SnappyDecode, badVarintRange,
                      sizeof(badVarintRange), 0, DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("snappy literal length", DCP_SnappyDecode, badLiteralLen,
                      sizeof(badLiteralLen), 1, DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("snappy literal length truncated", DCP_SnappyDecode, badLiteralLenTrunc,
                      sizeof(badLiteralLenTrunc), 1, DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("snappy literal length range", DCP_SnappyDecode, badLiteralLenRange,
                      sizeof(badLiteralLenRange), 1, DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("snappy literal data truncated", DCP_SnappyDecode, badLiteralDataTrunc,
                      sizeof(badLiteralDataTrunc), 1, DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("snappy copy1 truncated", DCP_SnappyDecode, badCopy1Trunc,
                      sizeof(badCopy1Trunc), 8, DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("snappy copy2 truncated", DCP_SnappyDecode, badCopy2Trunc,
                      sizeof(badCopy2Trunc), 8, DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("snappy copy4 truncated", DCP_SnappyDecode, badCopy4Trunc,
                      sizeof(badCopy4Trunc), 8, DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("snappy copy zero offset", DCP_SnappyDecode, badCopyZeroOffset,
                      sizeof(badCopyZeroOffset), 8, DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("snappy copy offset too far", DCP_SnappyDecode, badCopyOffsetTooFar,
                      sizeof(badCopyOffsetTooFar), 8, DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("snappy copy length overrun", DCP_SnappyDecode, badCopyLengthOverrun,
                      sizeof(badCopyLengthOverrun), 8, DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("snappy copy second tag truncated", DCP_SnappyDecode, badCopySecondTrunc,
                      sizeof(badCopySecondTrunc), 9, DCP_ERROR_TRUNCATED_INPUT);

    output = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_SnappyEncode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SnappyEncode(output, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SnappyDecode(DCP_NULL, output, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SnappyDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(output);
}

static void testZstd(void)
{
    static const dcpU8 magic[4] = {0x28, 0xB5, 0x2F, 0xFD};
    static const dcpU8 emptyEncoded[] = {0x28, 0xB5, 0x2F, 0xFD, 0xA0, 0, 0, 0, 0, 0x01, 0, 0};
    static const dcpU8 single[] = {7};
    static const dcpU8 singleEncoded[] = {0x28, 0xB5, 0x2F, 0xFD, 0xA0, 0x01, 0,
                                          0,    0,    0x0B, 0,    0,    0x07};
    static const dcpU8 text[] = "Dictionary encoding: BPE, n-gram, LZ, Snappy, Zstandard, Brotli.";
    static const dcpU8 abracadabra[] = "abracadabra abracadabra abracadabra";
    static const dcpU8 emptyFrame[] = {0x28, 0xB5, 0x2F, 0xFD, 0x00, 0x00, 0x01, 0x00, 0x00};
    static const dcpU8 fcs8[] = {0x28, 0xB5, 0x2F, 0xFD, 0xE0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0};
    static const dcpU8 badMagic[] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    static const dcpU8 reservedHeader[] = {0x28, 0xB5, 0x2F, 0xFD, 0xA8, 0, 0, 0, 0};
    static const dcpU8 checksumHeader[] = {0x28, 0xB5, 0x2F, 0xFD, 0xA4, 0, 0, 0, 0};
    static const dcpU8 truncatedFcs[] = {0x28, 0xB5, 0x2F, 0xFD, 0xA0};
    static const dcpU8 windowTruncated[] = {0x28, 0xB5, 0x2F, 0xFD, 0x00};
    static const dcpU8 dictionaryTruncated[] = {0x28, 0xB5, 0x2F, 0xFD, 0x21, 0x00};
    static const dcpU8 compressedBlock[] = {0x28, 0xB5, 0x2F, 0xFD, 0xA0, 0, 0, 0, 0, 5, 0, 0};
    static const dcpU8 reservedBlock[] = {0x28, 0xB5, 0x2F, 0xFD, 0xA0, 0, 0, 0, 0, 7, 0, 0};
    static const dcpU8 rawTruncated[] = {0x28, 0xB5, 0x2F, 0xFD, 0xA0, 5, 0, 0, 0, 0x29, 0, 0, 1};
    static const dcpU8 rleTruncated[] = {0x28, 0xB5, 0x2F, 0xFD, 0xA0, 5, 0, 0, 0, 0x2B, 0, 0};
    static const dcpU8 blockHeaderTruncated[] = {0x28, 0xB5, 0x2F, 0xFD, 0xA0, 0, 0, 0, 0, 1};
    static const dcpU8 sizeMismatch[] = {0x28, 0xB5, 0x2F, 0xFD, 0xA0, 2, 0, 0, 0, 0x01, 0, 0, 7};
    static const dcpU8 shortFrame[] = {0, 0};
    dcpU8 allBytes[256];
    dcpU8 pattern[2048];
    dcpU8 repeated[20000];
    dcpU8 big[70000];
    dcpU8 data300[300];
    dcpU8 fcs2[310];
    dcpSize position;
    dcpSize index;
    DCP_BitOutput *output;

    for (index = 0; index < 256; index++)
    {
        allBytes[index] = (dcpU8)index;
    }
    for (index = 0; index < 2048; index++)
    {
        pattern[index] = (dcpU8)("abcde"[index % 5u]);
    }
    for (index = 0; index < 20000; index++)
    {
        repeated[index] = 'w';
    }
    for (index = 0; index < 70000; index++)
    {
        if (index < 65536)
        {
            big[index] = 'a';
        }
        else
        {
            big[index] = (dcpU8)(index % 7u);
        }
    }
    for (index = 0; index < 300; index++)
    {
        data300[index] = (dcpU8)(index + 1u);
    }
    position = 0;
    position = appendBytes(fcs2, position, magic, 4);
    fcs2[position] = 0x60;
    position++;
    position = appendLittleEndian(fcs2, position, 300u - 256u, 2);
    position = appendLittleEndian(fcs2, position, 1u | (300u << 3), 3);
    position = appendBytes(fcs2, position, data300, 300);

    checkEncoded("zstd empty", DCP_ZstdEncode, single, 0, emptyEncoded, sizeof(emptyEncoded));
    checkEncoded("zstd single", DCP_ZstdEncode, single, sizeof(single), singleEncoded,
                 sizeof(singleEncoded));
    checkRoundTrip("zstd empty", DCP_ZstdEncode, DCP_ZstdDecode, single, 0);
    checkRoundTrip("zstd single", DCP_ZstdEncode, DCP_ZstdDecode, single, sizeof(single));
    checkRoundTrip("zstd text", DCP_ZstdEncode, DCP_ZstdDecode, text, sizeof(text) - 1);
    checkRoundTrip("zstd abracadabra", DCP_ZstdEncode, DCP_ZstdDecode, abracadabra,
                   sizeof(abracadabra) - 1);
    checkRoundTrip("zstd all bytes", DCP_ZstdEncode, DCP_ZstdDecode, allBytes, sizeof(allBytes));
    checkRoundTrip("zstd pattern", DCP_ZstdEncode, DCP_ZstdDecode, pattern, sizeof(pattern));
    checkRoundTrip("zstd repeated", DCP_ZstdEncode, DCP_ZstdDecode, repeated, sizeof(repeated));
    checkRoundTrip("zstd big mixed", DCP_ZstdEncode, DCP_ZstdDecode, big, sizeof(big));
    CHECK(measureEncoded("zstd compressed repeated", DCP_ZstdEncode, repeated, sizeof(repeated)) <
          sizeof(repeated) / 100);

    checkDecodeOutput("zstd fcs2", DCP_ZstdDecode, fcs2, sizeof(fcs2), 300, data300, 300);
    checkDecodeOutput("zstd fcs8", DCP_ZstdDecode, fcs8, sizeof(fcs8), 0, single, 0);
    checkDecodeOutput("zstd empty frame", DCP_ZstdDecode, emptyFrame, sizeof(emptyFrame), 0, single,
                      0);

    checkDecodeStatus("zstd short frame", DCP_ZstdDecode, shortFrame, sizeof(shortFrame), 0,
                      DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("zstd bad magic", DCP_ZstdDecode, badMagic, sizeof(badMagic), 0,
                      DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("zstd reserved header", DCP_ZstdDecode, reservedHeader,
                      sizeof(reservedHeader), 0, DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("zstd checksum header", DCP_ZstdDecode, checksumHeader,
                      sizeof(checksumHeader), 0, DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("zstd truncated fcs", DCP_ZstdDecode, truncatedFcs, sizeof(truncatedFcs), 0,
                      DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("zstd window truncated", DCP_ZstdDecode, windowTruncated,
                      sizeof(windowTruncated), 0, DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("zstd dictionary truncated", DCP_ZstdDecode, dictionaryTruncated,
                      sizeof(dictionaryTruncated), 0, DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("zstd compressed block", DCP_ZstdDecode, compressedBlock,
                      sizeof(compressedBlock), 0, DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("zstd reserved block", DCP_ZstdDecode, reservedBlock, sizeof(reservedBlock),
                      0, DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("zstd raw truncated", DCP_ZstdDecode, rawTruncated, sizeof(rawTruncated), 5,
                      DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("zstd rle truncated", DCP_ZstdDecode, rleTruncated, sizeof(rleTruncated), 5,
                      DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("zstd block header truncated", DCP_ZstdDecode, blockHeaderTruncated,
                      sizeof(blockHeaderTruncated), 0, DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("zstd size mismatch", DCP_ZstdDecode, sizeMismatch, sizeof(sizeMismatch), 2,
                      DCP_ERROR_MALFORMED_INPUT);

    output = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ZstdEncode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ZstdDecode(DCP_NULL, output, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ZstdDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(output);
}

static void testBrotli(void)
{
    static const dcpU8 single[] = {7};
    static const dcpU8 singleEncoded[] = {0x03, 0x80};
    static const dcpU8 text[] = "Dictionary encoding: BPE, n-gram, LZ, Snappy, Zstandard, Brotli.";
    static const dcpU8 abracadabra[] = "abracadabra abracadabra abracadabra";
    static const dcpU8 zeroByte[] = {0x00};
    dcpU8 allBytes[256];
    dcpU8 pattern[2048];
    dcpU8 repeated[10000];
    dcpSize index;
    DCP_BitOutput *bits;
    DCP_BitInput *stream;
    DCP_BitOutput *output;
    DCP_Status status;

    for (index = 0; index < 256; index++)
    {
        allBytes[index] = (dcpU8)index;
    }
    for (index = 0; index < 2048; index++)
    {
        pattern[index] = (dcpU8)("abcde"[index % 5u]);
    }
    for (index = 0; index < 10000; index++)
    {
        repeated[index] = 'b';
    }

    checkEncoded("brotli empty", DCP_BrotliEncode, single, 0, single, 0);
    checkEncoded("brotli single", DCP_BrotliEncode, single, sizeof(single), singleEncoded,
                 sizeof(singleEncoded));
    checkRoundTrip("brotli empty", DCP_BrotliEncode, DCP_BrotliDecode, single, 0);
    checkRoundTrip("brotli single", DCP_BrotliEncode, DCP_BrotliDecode, single, sizeof(single));
    checkRoundTrip("brotli text", DCP_BrotliEncode, DCP_BrotliDecode, text, sizeof(text) - 1);
    checkRoundTrip("brotli abracadabra", DCP_BrotliEncode, DCP_BrotliDecode, abracadabra,
                   sizeof(abracadabra) - 1);
    checkRoundTrip("brotli all bytes", DCP_BrotliEncode, DCP_BrotliDecode, allBytes,
                   sizeof(allBytes));
    checkRoundTrip("brotli pattern", DCP_BrotliEncode, DCP_BrotliDecode, pattern, sizeof(pattern));
    checkRoundTrip("brotli repeated", DCP_BrotliEncode, DCP_BrotliDecode, repeated,
                   sizeof(repeated));
    CHECK(measureEncoded("brotli compressed repeated", DCP_BrotliEncode, repeated,
                         sizeof(repeated)) < sizeof(repeated) / 10);

    checkDecodeStatus("brotli empty input", DCP_BrotliDecode, single, 0, 1,
                      DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("brotli truncated literal", DCP_BrotliDecode, zeroByte, 1, 1,
                      DCP_ERROR_TRUNCATED_INPUT);

    bits = DCP_NULL;
    stream = DCP_NULL;
    output = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&bits, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBit(bits, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(bits, 16, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(bits, 8, 0) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(bits) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, DCP_BitOutputData(bits), DCP_BitOutputSize(bits)) ==
          DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BrotliDecode(stream, output, 4) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitOutput(output);
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(bits);

    bits = DCP_NULL;
    stream = DCP_NULL;
    output = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&bits, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBit(bits, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(bits, 8, 'A') == DCP_OK);
    CHECK(DCP_BitOutputWriteBit(bits, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(bits, 16, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(bits, 8, 3) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(bits) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, DCP_BitOutputData(bits), DCP_BitOutputSize(bits)) ==
          DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BrotliDecode(stream, output, 4) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitOutput(output);
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(bits);

    bits = DCP_NULL;
    stream = DCP_NULL;
    output = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&bits, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBit(bits, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(bits, 8, 'A') == DCP_OK);
    CHECK(DCP_BitOutputWriteBit(bits, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(bits, 16, 2) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(bits, 8, 0) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(bits) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, DCP_BitOutputData(bits), DCP_BitOutputSize(bits)) ==
          DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    status = DCP_BrotliDecode(stream, output, 5);
    CHECK(status == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitOutput(output);
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(bits);

    output = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BrotliEncode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BrotliDecode(DCP_NULL, output, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BrotliDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(output);
}

static DCP_BitOutput *dictionaryEncode(const char *name, dcpBool useDcz, const dcpU8 *content,
                                       dcpSize contentLength, const DCP_SharedDictionaryHint *hint)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *stream;
    DCP_Status status;

    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, content, contentLength) == DCP_OK);
    if (encoded == DCP_NULL || stream == DCP_NULL)
    {
        DCP_DestroyBitInput(stream);
        DCP_DestroyBitOutput(encoded);
        return DCP_NULL;
    }
    if (useDcz)
    {
        status = DCP_DczEncode(encoded, stream, hint);
    }
    else
    {
        status = DCP_DcbEncode(encoded, stream, hint);
    }
    if (status != DCP_OK)
    {
        printf("FAIL %s: dictionary encode returned %s\n", name, DCP_StatusString(status));
        gFailures++;
    }
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    DCP_DestroyBitInput(stream);
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(encoded);
        return DCP_NULL;
    }
    return encoded;
}

static void checkDictionaryDecode(const char *name, dcpBool useDcz, const dcpU8 *encodedData,
                                  dcpSize encodedLength, const DCP_SharedDictionaryHint *hint,
                                  DCP_Status expectedStatus, const dcpU8 *expectedContent,
                                  dcpSize expectedLength)
{
    DCP_BitInput *stream;
    DCP_BitOutput *decoded;
    DCP_Status status;

    stream = DCP_NULL;
    decoded = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitInput(&stream, encodedData, encodedLength) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    if (stream == DCP_NULL || decoded == DCP_NULL)
    {
        DCP_DestroyBitInput(stream);
        DCP_DestroyBitOutput(decoded);
        return;
    }
    if (useDcz)
    {
        status = DCP_DczDecode(stream, decoded, hint);
    }
    else
    {
        status = DCP_DcbDecode(stream, decoded, hint);
    }
    if (status != expectedStatus)
    {
        printf("FAIL %s: dictionary decode returned %s expected %s\n", name,
               DCP_StatusString(status), DCP_StatusString(expectedStatus));
        gFailures++;
    }
    if (expectedStatus == DCP_OK && status == DCP_OK)
    {
        CHECK(DCP_BitOutputSize(decoded) == expectedLength);
        if (expectedLength != 0)
        {
            CHECK(memcmp(DCP_BitOutputData(decoded), expectedContent, expectedLength) == 0);
        }
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(decoded);
}

static void testDcbDcz(void)
{
    static const char dictLine[] =
        "dictionary shared web assets with rolling matches and stable digests. ";
    static const dcpU8 emptyDictionary[] = {0};
    static const dcpU8 smallDictionary[] = {1, 2};
    dcpU8 dictionary[2560];
    dcpU8 wrongDictionary[2560];
    dcpU8 content[4096];
    dcpU8 emptyContent[] = {0};
    dcpU8 digest[DCP_SHA256_DIGEST_SIZE];
    dcpU8 alternateDigest[DCP_SHA256_DIGEST_SIZE];
    dcpU8 mutated[8192];
    dcpU8 savedFirst;
    DCP_SharedDictionaryHint hint;
    DCP_SharedDictionaryHint hintEmpty;
    DCP_SharedDictionaryHint hintEmptyDict;
    DCP_SharedDictionaryHint hintCopy;
    DCP_SharedDictionaryHint wrongHint;
    DCP_SharedDictionaryHint tempHint;
    DCP_BitOutput *dcbEncoded;
    DCP_BitOutput *dczEncoded;
    DCP_BitInput *stream;
    DCP_BitOutput *output;
    dcpSize dictionaryLength;
    dcpSize contentLength;
    dcpSize repeat;
    dcpSize index;
    char header[128];
    char useHeader[128];
    dcpBool matches;
    double ratio;

    dictionaryLength = 0;
    for (repeat = 0; repeat < 32; repeat++)
    {
        dictionaryLength = appendText(dictionary, dictionaryLength, dictLine);
    }
    contentLength = 0;
    contentLength = appendText(content, contentLength, "HTTP shared dictionary content: ");
    contentLength = appendBytes(content, contentLength, dictionary, dictionaryLength);
    contentLength = appendText(content, contentLength, " with change.");

    CHECK(DCP_SharedDictionaryHintInit(&hint, dictionary, dictionaryLength, contentLength) ==
          DCP_OK);
    CHECK(hint.dictionary == dictionary);
    CHECK(hint.dictionaryLength == dictionaryLength);
    CHECK(hint.contentLength == contentLength);
    CHECK(DCP_Sha256Digest(dictionary, dictionaryLength, digest) == DCP_OK);
    CHECK(memcmp(hint.digest, digest, DCP_SHA256_DIGEST_SIZE) == 0);

    dcbEncoded = dictionaryEncode("dcb roundtrip", DCP_FALSE, content, contentLength, &hint);
    dczEncoded = dictionaryEncode("dcz roundtrip", DCP_TRUE, content, contentLength, &hint);
    if (dcbEncoded != DCP_NULL && dczEncoded != DCP_NULL)
    {
        CHECK(DCP_BitOutputSize(dcbEncoded) > 36);
        CHECK(DCP_BitOutputSize(dczEncoded) > 40);
        CHECK(DCP_BitOutputData(dcbEncoded)[0] == 0xFF);
        CHECK(DCP_BitOutputData(dcbEncoded)[1] == 0x44);
        CHECK(DCP_BitOutputData(dcbEncoded)[2] == 0x43);
        CHECK(DCP_BitOutputData(dcbEncoded)[3] == 0x42);
        CHECK(memcmp(DCP_BitOutputData(dcbEncoded) + 4, digest, DCP_SHA256_DIGEST_SIZE) == 0);
        CHECK(DCP_BitOutputData(dczEncoded)[0] == 0x5E);
        CHECK(DCP_BitOutputData(dczEncoded)[1] == 0x2A);
        CHECK(DCP_BitOutputData(dczEncoded)[2] == 0x4D);
        CHECK(DCP_BitOutputData(dczEncoded)[3] == 0x18);
        CHECK(DCP_BitOutputData(dczEncoded)[4] == 0x20);
        CHECK(DCP_BitOutputData(dczEncoded)[5] == 0x00);
        CHECK(DCP_BitOutputData(dczEncoded)[6] == 0x00);
        CHECK(DCP_BitOutputData(dczEncoded)[7] == 0x00);
        CHECK(memcmp(DCP_BitOutputData(dczEncoded) + 8, digest, DCP_SHA256_DIGEST_SIZE) == 0);
        checkDictionaryDecode("dcb roundtrip", DCP_FALSE, DCP_BitOutputData(dcbEncoded),
                              DCP_BitOutputSize(dcbEncoded), &hint, DCP_OK, content, contentLength);
        checkDictionaryDecode("dcz roundtrip", DCP_TRUE, DCP_BitOutputData(dczEncoded),
                              DCP_BitOutputSize(dczEncoded), &hint, DCP_OK, content, contentLength);
    }
    DCP_DestroyBitOutput(dcbEncoded);
    DCP_DestroyBitOutput(dczEncoded);

    CHECK(DCP_SharedDictionaryHintInit(&hintEmpty, dictionary, dictionaryLength, 0) == DCP_OK);
    dcbEncoded = dictionaryEncode("dcb empty content", DCP_FALSE, emptyContent, 0, &hintEmpty);
    dczEncoded = dictionaryEncode("dcz empty content", DCP_TRUE, emptyContent, 0, &hintEmpty);
    if (dcbEncoded != DCP_NULL && dczEncoded != DCP_NULL)
    {
        checkDictionaryDecode("dcb empty content", DCP_FALSE, DCP_BitOutputData(dcbEncoded),
                              DCP_BitOutputSize(dcbEncoded), &hintEmpty, DCP_OK, emptyContent, 0);
        checkDictionaryDecode("dcz empty content", DCP_TRUE, DCP_BitOutputData(dczEncoded),
                              DCP_BitOutputSize(dczEncoded), &hintEmpty, DCP_OK, emptyContent, 0);
    }
    DCP_DestroyBitOutput(dcbEncoded);
    DCP_DestroyBitOutput(dczEncoded);

    CHECK(DCP_SharedDictionaryHintInit(&hintEmptyDict, emptyDictionary, 0, 3) == DCP_OK);
    dcbEncoded = dictionaryEncode("dcb empty dictionary", DCP_FALSE, (const dcpU8 *)"abc", 3,
                                  &hintEmptyDict);
    dczEncoded =
        dictionaryEncode("dcz empty dictionary", DCP_TRUE, (const dcpU8 *)"abc", 3, &hintEmptyDict);
    if (dcbEncoded != DCP_NULL && dczEncoded != DCP_NULL)
    {
        checkDictionaryDecode("dcb empty dictionary", DCP_FALSE, DCP_BitOutputData(dcbEncoded),
                              DCP_BitOutputSize(dcbEncoded), &hintEmptyDict, DCP_OK,
                              (const dcpU8 *)"abc", 3);
        checkDictionaryDecode("dcz empty dictionary", DCP_TRUE, DCP_BitOutputData(dczEncoded),
                              DCP_BitOutputSize(dczEncoded), &hintEmptyDict, DCP_OK,
                              (const dcpU8 *)"abc", 3);
    }
    DCP_DestroyBitOutput(dcbEncoded);
    DCP_DestroyBitOutput(dczEncoded);

    CHECK(DCP_SharedDictionaryHintInitCopy(&hintCopy, dictionary, dictionaryLength, contentLength,
                                           DCP_NULL) == DCP_OK);
    savedFirst = dictionary[0];
    CHECK(DCP_Sha256Digest(dictionary, dictionaryLength, alternateDigest) == DCP_OK);
    dictionary[0] = (dcpU8)(dictionary[0] ^ 0x7Fu);
    CHECK(hintCopy.dictionary[0] == savedFirst);
    CHECK(memcmp(hintCopy.digest, alternateDigest, DCP_SHA256_DIGEST_SIZE) == 0);
    DCP_SharedDictionaryHintDestroy(&hintCopy);
    dictionary[0] = savedFirst;

    for (index = 0; index < dictionaryLength; index++)
    {
        wrongDictionary[index] = dictionary[index];
    }
    wrongDictionary[0] = (dcpU8)(wrongDictionary[0] ^ 0x01u);
    CHECK(DCP_SharedDictionaryHintInit(&wrongHint, wrongDictionary, dictionaryLength,
                                       contentLength) == DCP_OK);
    dcbEncoded =
        dictionaryEncode("dcb wrong dictionary encode", DCP_FALSE, content, contentLength, &hint);
    dczEncoded =
        dictionaryEncode("dcz wrong dictionary encode", DCP_TRUE, content, contentLength, &hint);
    if (dcbEncoded != DCP_NULL && dczEncoded != DCP_NULL)
    {
        checkDictionaryDecode("dcb wrong dictionary", DCP_FALSE, DCP_BitOutputData(dcbEncoded),
                              DCP_BitOutputSize(dcbEncoded), &wrongHint, DCP_ERROR_MALFORMED_INPUT,
                              content, contentLength);
        checkDictionaryDecode("dcz wrong dictionary", DCP_TRUE, DCP_BitOutputData(dczEncoded),
                              DCP_BitOutputSize(dczEncoded), &wrongHint, DCP_ERROR_MALFORMED_INPUT,
                              content, contentLength);
    }
    DCP_DestroyBitOutput(dcbEncoded);
    DCP_DestroyBitOutput(dczEncoded);

    dcbEncoded = dictionaryEncode("dcb malformed encode", DCP_FALSE, content, contentLength, &hint);
    dczEncoded = dictionaryEncode("dcz malformed encode", DCP_TRUE, content, contentLength, &hint);
    if (dcbEncoded != DCP_NULL && dczEncoded != DCP_NULL)
    {
        CHECK(DCP_BitOutputSize(dcbEncoded) < sizeof(mutated));
        CHECK(DCP_BitOutputSize(dczEncoded) < sizeof(mutated));
        index = 0;
        while (index < DCP_BitOutputSize(dcbEncoded))
        {
            mutated[index] = DCP_BitOutputData(dcbEncoded)[index];
            index++;
        }
        mutated[0] = (dcpU8)(mutated[0] ^ 0x01u);
        checkDictionaryDecode("dcb bad magic", DCP_FALSE, mutated, DCP_BitOutputSize(dcbEncoded),
                              &hint, DCP_ERROR_MALFORMED_INPUT, content, contentLength);
        index = 0;
        while (index < DCP_BitOutputSize(dcbEncoded))
        {
            mutated[index] = DCP_BitOutputData(dcbEncoded)[index];
            index++;
        }
        mutated[4] = (dcpU8)(mutated[4] ^ 0x01u);
        checkDictionaryDecode("dcb bad digest", DCP_FALSE, mutated, DCP_BitOutputSize(dcbEncoded),
                              &hint, DCP_ERROR_MALFORMED_INPUT, content, contentLength);
        checkDictionaryDecode("dcb truncated magic", DCP_FALSE, DCP_BitOutputData(dcbEncoded), 3,
                              &hint, DCP_ERROR_TRUNCATED_INPUT, content, contentLength);
        checkDictionaryDecode("dcb truncated digest", DCP_FALSE, DCP_BitOutputData(dcbEncoded), 35,
                              &hint, DCP_ERROR_TRUNCATED_INPUT, content, contentLength);
        checkDictionaryDecode("dcz truncated magic", DCP_TRUE, DCP_BitOutputData(dczEncoded), 5,
                              &hint, DCP_ERROR_TRUNCATED_INPUT, content, contentLength);
        checkDictionaryDecode("dcz truncated digest", DCP_TRUE, DCP_BitOutputData(dczEncoded), 39,
                              &hint, DCP_ERROR_TRUNCATED_INPUT, content, contentLength);
        index = 0;
        while (index < DCP_BitOutputSize(dczEncoded))
        {
            mutated[index] = DCP_BitOutputData(dczEncoded)[index];
            index++;
        }
        mutated[8] = (dcpU8)(mutated[8] ^ 0x01u);
        checkDictionaryDecode("dcz bad digest", DCP_TRUE, mutated, DCP_BitOutputSize(dczEncoded),
                              &hint, DCP_ERROR_MALFORMED_INPUT, content, contentLength);
    }
    DCP_DestroyBitOutput(dcbEncoded);
    DCP_DestroyBitOutput(dczEncoded);

    CHECK(DCP_SharedDictionaryHintInit(DCP_NULL, dictionary, dictionaryLength, 1) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SharedDictionaryHintInit(&tempHint, DCP_NULL, 0, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SharedDictionaryHintInit(&tempHint, emptyDictionary, 0, (dcpU64)DCP_I64_MAX + 1u) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DcbEncode(DCP_NULL, DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

    stream = DCP_NULL;
    output = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitInput(&stream, content, contentLength) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_DcbEncode(output, stream, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DczEncode(output, stream, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DcbDecode(stream, output, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DczDecode(stream, output, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(output);
    DCP_DestroyBitInput(stream);

    CHECK(DCP_AvailableDictionaryHeader(dictionary, dictionaryLength, header, sizeof(header)) ==
          DCP_OK);
    CHECK(header[0] == ':');
    CHECK(header[strlen(header) - 1] == ':');
    CHECK(DCP_AvailableDictionaryHeader(dictionary, dictionaryLength, header, 46) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_MatchesAvailableDictionary(header, dictionary, dictionaryLength, &matches) == DCP_OK);
    CHECK(matches == DCP_TRUE);
    CHECK(DCP_MatchesAvailableDictionary(header, emptyDictionary, 1, &matches) == DCP_OK);
    CHECK(matches == DCP_FALSE);
    CHECK(DCP_MatchesAvailableDictionary("invalid", dictionary, dictionaryLength, &matches) ==
          DCP_OK);
    CHECK(matches == DCP_FALSE);
    CHECK(DCP_MatchesAvailableDictionary(":not-base64:", dictionary, dictionaryLength, &matches) ==
          DCP_OK);
    CHECK(matches == DCP_FALSE);
    CHECK(DCP_AvailableDictionaryHeader(DCP_NULL, 0, header, sizeof(header)) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MatchesAvailableDictionary(DCP_NULL, dictionary, dictionaryLength, &matches) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MatchesAvailableDictionary(header, DCP_NULL, 0, &matches) ==
          DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_UseAsDictionaryHeader("/assets/*", useHeader, sizeof(useHeader)) == DCP_OK);
    CHECK(strcmp(useHeader, "match=\"/assets/*\"") == 0);
    CHECK(DCP_UseAsDictionaryMatches("match=\"/assets/*\"", "/assets/app.js", &matches) == DCP_OK);
    CHECK(matches == DCP_TRUE);
    CHECK(DCP_UseAsDictionaryMatches("match=\"/assets/app.js\"", "/assets/app.js", &matches) ==
          DCP_OK);
    CHECK(matches == DCP_TRUE);
    CHECK(DCP_UseAsDictionaryMatches("match=\"/assets/*\"", "/other/app.js", &matches) == DCP_OK);
    CHECK(matches == DCP_FALSE);
    CHECK(DCP_UseAsDictionaryMatches("invalid", "/assets/app.js", &matches) == DCP_OK);
    CHECK(matches == DCP_FALSE);
    CHECK(DCP_UseAsDictionaryHeader("", useHeader, sizeof(useHeader)) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_UseAsDictionaryHeader("a\"b", useHeader, sizeof(useHeader)) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_UseAsDictionaryHeader(DCP_NULL, useHeader, sizeof(useHeader)) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_UseAsDictionaryMatches(DCP_NULL, "/a", &matches) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_UseAsDictionaryMatches("match=\"a\"", DCP_NULL, &matches) ==
          DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_DictionaryMatchRatio(dictionary, dictionaryLength, content, contentLength, &ratio) ==
          DCP_OK);
    CHECK(ratio > 0.8);
    CHECK(DCP_DictionaryMatchRatio(smallDictionary, 2, content, contentLength, &ratio) == DCP_OK);
    CHECK(ratio == 0.0);
    CHECK(DCP_DictionaryMatchRatio(DCP_NULL, dictionaryLength, content, contentLength, &ratio) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DictionaryMatchRatio(dictionary, dictionaryLength, DCP_NULL, contentLength, &ratio) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DictionaryMatchRatio(dictionary, dictionaryLength, content, contentLength,
                                   DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

    DCP_SharedDictionaryHintDestroy(&hint);
    DCP_SharedDictionaryHintDestroy(&hintEmpty);
    DCP_SharedDictionaryHintDestroy(&hintEmptyDict);
    DCP_SharedDictionaryHintDestroy(&wrongHint);
}

int main(void)
{
    testSnappy();
    testZstd();
    testBrotli();
    testDcbDcz();

    if (gFailures != 0)
    {
        printf("%d dictionary codec v2 test(s) failed\n", gFailures);
        return 1;
    }
    printf("all dictionary codec v2 tests passed\n");
    return 0;
}
