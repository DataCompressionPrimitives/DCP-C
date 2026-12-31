#include "dcp/dcp.h"
#include "dcp/codes/bwt.h"
#include "dcp/codes/lz.h"
#include "dcp/codes/lzw.h"
#include "dcp/codes/bpe.h"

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

static void checkEncoded(const char *name, DcpEncodeFn encode, const dcpU8 *input,
                         dcpSize inputLength, const dcpU8 *expected, dcpSize expectedLength)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *stream;

    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    if (encoded == DCP_NULL)
    {
        return;
    }
    CHECK(DCP_CreateByteArrayBitInput(&stream, input, inputLength) == DCP_OK);
    if (stream == DCP_NULL)
    {
        DCP_DestroyBitOutput(encoded);
        return;
    }
    if (encode(encoded, stream, inputLength) != DCP_OK)
    {
        printf("FAIL %s: encode returned error\n", name);
        gFailures++;
    }
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) == expectedLength);
    if (DCP_BitOutputSize(encoded) == expectedLength && expectedLength != 0)
    {
        CHECK(memcmp(DCP_BitOutputData(encoded), expected, expectedLength) == 0);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(encoded);
}

static void checkDecodeStatus(const char *name, DcpDecodeFn decode, const dcpU8 *data,
                              dcpSize dataLength, dcpSize outputLength, DCP_Status expected)
{
    DCP_BitInput *stream;
    DCP_BitOutput *output;
    DCP_Status status;

    (void)name;
    stream = DCP_NULL;
    output = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitInput(&stream, data, dataLength) == DCP_OK);
    if (stream == DCP_NULL)
    {
        return;
    }
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    if (output == DCP_NULL)
    {
        DCP_DestroyBitInput(stream);
        return;
    }
    status = decode(stream, output, outputLength);
    CHECK(status == expected);
    DCP_DestroyBitOutput(output);
    DCP_DestroyBitInput(stream);
}

static void checkRoundTrip(const char *name, DcpEncodeFn encode, DcpDecodeFn decode,
                           const dcpU8 *input, dcpSize length)
{
    DCP_BitOutput *encoded;
    DCP_BitOutput *decoded;
    DCP_BitInput *stream;
    DCP_Status status;

    (void)name;
    encoded = DCP_NULL;
    decoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    if (encoded == DCP_NULL)
    {
        return;
    }
    CHECK(DCP_CreateByteArrayBitInput(&stream, input, length) == DCP_OK);
    if (stream == DCP_NULL)
    {
        DCP_DestroyBitOutput(encoded);
        return;
    }
    status = encode(encoded, stream, length);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    DCP_DestroyBitInput(stream);
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(encoded);
        return;
    }
    CHECK(DCP_CreateByteArrayBitInput(&stream, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    if (stream == DCP_NULL)
    {
        DCP_DestroyBitOutput(encoded);
        return;
    }
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    if (decoded == DCP_NULL)
    {
        DCP_DestroyBitInput(stream);
        DCP_DestroyBitOutput(encoded);
        return;
    }
    status = decode(stream, decoded, length);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == length);
    if (DCP_BitOutputSize(decoded) == length && length != 0)
    {
        CHECK(memcmp(DCP_BitOutputData(decoded), input, length) == 0);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
}

static void testBwt(void)
{
    static const dcpU8 banana[] = {'b', 'a', 'n', 'a', 'n', 'a'};
    static const dcpU8 bananaEncoded[] = {0, 0, 0, 3, 'n', 'n', 'b', 'a', 'a', 'a'};
    static const dcpU8 emptyEncoded[] = {0, 0, 0, 0};
    static const dcpU8 single[] = {42};
    static const dcpU8 singleEncoded[] = {0, 0, 0, 0, 42};
    static const dcpU8 badIndex[] = {0, 0, 0, 5, 'a', 'b', 'c'};
    static const dcpU8 negativeIndex[] = {0xFF, 0xFF, 0xFF, 0xFF, 'a'};
    static const dcpU8 truncatedPrimary[] = {0, 0, 0};
    static const dcpU8 truncatedColumn[] = {0, 0, 0, 0};
    dcpU8 allBytes[256];
    dcpU8 pattern[2048];
    dcpSize index;

    for (index = 0; index < 256; index++)
    {
        allBytes[index] = (dcpU8)index;
    }
    for (index = 0; index < 2048; index++)
    {
        pattern[index] = (dcpU8)("abcde"[index % 5]);
    }
    checkEncoded("bwt banana", DCP_BurrowsWheelerEncode, banana, sizeof(banana), bananaEncoded,
                 sizeof(bananaEncoded));
    checkEncoded("bwt empty", DCP_BurrowsWheelerEncode, banana, 0, emptyEncoded,
                 sizeof(emptyEncoded));
    checkEncoded("bwt single", DCP_BurrowsWheelerEncode, single, sizeof(single), singleEncoded,
                 sizeof(singleEncoded));
    checkRoundTrip("bwt empty", DCP_BurrowsWheelerEncode, DCP_BurrowsWheelerDecode, banana, 0);
    checkRoundTrip("bwt banana", DCP_BurrowsWheelerEncode, DCP_BurrowsWheelerDecode, banana,
                   sizeof(banana));
    checkRoundTrip("bwt single", DCP_BurrowsWheelerEncode, DCP_BurrowsWheelerDecode, single,
                   sizeof(single));
    checkRoundTrip("bwt all bytes", DCP_BurrowsWheelerEncode, DCP_BurrowsWheelerDecode, allBytes,
                   sizeof(allBytes));
    checkRoundTrip("bwt pattern", DCP_BurrowsWheelerEncode, DCP_BurrowsWheelerDecode, pattern,
                   sizeof(pattern));
    checkDecodeStatus("bwt bad index", DCP_BurrowsWheelerDecode, badIndex, sizeof(badIndex), 3,
                      DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("bwt negative index", DCP_BurrowsWheelerDecode, negativeIndex,
                      sizeof(negativeIndex), 1, DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("bwt truncated primary", DCP_BurrowsWheelerDecode, truncatedPrimary,
                      sizeof(truncatedPrimary), 0, DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("bwt truncated column", DCP_BurrowsWheelerDecode, truncatedColumn,
                      sizeof(truncatedColumn), 1, DCP_ERROR_TRUNCATED_INPUT);
}

static void testLz(void)
{
    static const dcpU8 single[] = {'A'};
    static const dcpU8 singleEncoded[] = {0x20, 0x80};
    static const dcpU8 text[] = "TOBEORNOTTOBEORTOBEORNOT";
    static const dcpU8 abracadabra[] = "abracadabra abracadabra abracadabra";
    dcpU8 allBytes[256];
    dcpU8 pattern[4096];
    dcpU8 repeated[10000];
    DCP_BitOutput *encoded;
    DCP_BitInput *stream;
    DCP_BitOutput *decoded;
    DCP_BitOutput *bits;
    dcpSize index;

    for (index = 0; index < 256; index++)
    {
        allBytes[index] = (dcpU8)index;
    }
    for (index = 0; index < 4096; index++)
    {
        pattern[index] = (dcpU8)((index * 31u + 7u) & 0xFFu);
    }
    for (index = 0; index < 10000; index++)
    {
        repeated[index] = 'r';
    }
    checkEncoded("lz single", DCP_LzEncode, single, sizeof(single), singleEncoded,
                 sizeof(singleEncoded));
    checkRoundTrip("lz empty", DCP_LzEncode, DCP_LzDecode, single, 0);
    checkRoundTrip("lz single", DCP_LzEncode, DCP_LzDecode, single, sizeof(single));
    checkRoundTrip("lz text", DCP_LzEncode, DCP_LzDecode, text, sizeof(text) - 1);
    checkRoundTrip("lz abracadabra", DCP_LzEncode, DCP_LzDecode, abracadabra,
                   sizeof(abracadabra) - 1);
    checkRoundTrip("lz all bytes", DCP_LzEncode, DCP_LzDecode, allBytes, sizeof(allBytes));
    checkRoundTrip("lz pattern", DCP_LzEncode, DCP_LzDecode, pattern, sizeof(pattern));
    checkRoundTrip("lz repeated", DCP_LzEncode, DCP_LzDecode, repeated, sizeof(repeated));

    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, repeated, sizeof(repeated)) == DCP_OK);
    CHECK(DCP_LzEncode(encoded, stream, sizeof(repeated)) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) < sizeof(repeated) / 10);
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(encoded);

    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, single, sizeof(single)) == DCP_OK);
    CHECK(DCP_LzEncode(encoded, stream, sizeof(single)) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    DCP_DestroyBitInput(stream);
    checkDecodeStatus("lz truncated literal", DCP_LzDecode, DCP_BitOutputData(encoded), 1, 1,
                      DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitOutput(encoded);

    bits = DCP_NULL;
    stream = DCP_NULL;
    decoded = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&bits, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBit(bits, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(bits, 12, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(bits, 8, 0) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(bits) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, DCP_BitOutputData(bits), DCP_BitOutputSize(bits)) ==
          DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_LzDecode(stream, decoded, 1) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(bits);

    bits = DCP_NULL;
    stream = DCP_NULL;
    decoded = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&bits, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBit(bits, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(bits, 8, 'A') == DCP_OK);
    CHECK(DCP_BitOutputWriteBit(bits, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(bits, 12, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(bits, 8, 255) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(bits) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, DCP_BitOutputData(bits), DCP_BitOutputSize(bits)) ==
          DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_LzDecode(stream, decoded, 2) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(bits);

    checkDecodeStatus("lz empty truncated", DCP_LzDecode, single, 0, 1, DCP_ERROR_TRUNCATED_INPUT);
}

static void testLzw(void)
{
    static const dcpU8 aaa[] = {'A', 'A', 'A'};
    static const dcpU8 aaaEncoded[] = {0x04, 0x11, 0x02, 0x10, 0x10};
    static const dcpU8 invalidCode[] = {0x12, 0xC0};
    static const dcpU8 specialFirst[] = {0x10, 0x20};
    static const dcpU8 endOnly[] = {0x10, 0x10};
    static const dcpU8 text[] = "TOBEORNOTTOBEORTOBEORNOT";
    static const dcpU8 abracadabra[] = "abracadabra abracadabra abracadabra";
    dcpU8 allBytes[256];
    dcpU8 pattern[4096];
    dcpU8 repeated[20000];
    dcpU8 random[20000];
    DCP_BitOutput *encoded;
    DCP_BitInput *stream;
    dcpU32 state;
    dcpSize index;

    for (index = 0; index < 256; index++)
    {
        allBytes[index] = (dcpU8)index;
    }
    for (index = 0; index < 4096; index++)
    {
        pattern[index] = (dcpU8)((index * 31u + 7u) & 0xFFu);
    }
    for (index = 0; index < 20000; index++)
    {
        repeated[index] = 'a';
    }
    state = 17;
    for (index = 0; index < 20000; index++)
    {
        state = (state * 1103515245u + 12345u) & 0x7FFFFFFFu;
        random[index] = (dcpU8)((state >> 16) & 0xFFu);
    }
    checkEncoded("lzw aaa", DCP_LzwEncode, aaa, sizeof(aaa), aaaEncoded, sizeof(aaaEncoded));
    checkRoundTrip("lzw empty", DCP_LzwEncode, DCP_LzwDecode, aaa, 0);
    checkRoundTrip("lzw aaa", DCP_LzwEncode, DCP_LzwDecode, aaa, sizeof(aaa));
    checkRoundTrip("lzw text", DCP_LzwEncode, DCP_LzwDecode, text, sizeof(text) - 1);
    checkRoundTrip("lzw abracadabra", DCP_LzwEncode, DCP_LzwDecode, abracadabra,
                   sizeof(abracadabra) - 1);
    checkRoundTrip("lzw all bytes", DCP_LzwEncode, DCP_LzwDecode, allBytes, sizeof(allBytes));
    checkRoundTrip("lzw pattern", DCP_LzwEncode, DCP_LzwDecode, pattern, sizeof(pattern));
    checkRoundTrip("lzw repeated", DCP_LzwEncode, DCP_LzwDecode, repeated, sizeof(repeated));
    checkRoundTrip("lzw random reset", DCP_LzwEncode, DCP_LzwDecode, random, sizeof(random));

    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, repeated, sizeof(repeated)) == DCP_OK);
    CHECK(DCP_LzwEncode(encoded, stream, sizeof(repeated)) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) < sizeof(repeated) / 15);
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(encoded);

    checkDecodeStatus("lzw invalid code", DCP_LzwDecode, invalidCode, sizeof(invalidCode), 1,
                      DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("lzw special first", DCP_LzwDecode, specialFirst, sizeof(specialFirst), 1,
                      DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("lzw end only", DCP_LzwDecode, endOnly, sizeof(endOnly), 3,
                      DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("lzw truncated", DCP_LzwDecode, aaaEncoded, 1, 3, DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("lzw empty hint", DCP_LzwDecode, aaaEncoded, 0, 0, DCP_OK);
    checkDecodeStatus("lzw small hint", DCP_LzwDecode, aaaEncoded, sizeof(aaaEncoded), 2,
                      DCP_ERROR_MALFORMED_INPUT);
}

static void testBpe(void)
{
    static const dcpU8 emptyEncoded[] = {0, 0, 0, 0};
    static const dcpU8 single[] = {7};
    static const dcpU8 singleEncoded[] = {0, 0, 0, 1, 8, 0, 0, 7};
    static const dcpU8 fourAs[] = {'a', 'a', 'a', 'a'};
    static const dcpU8 fourAsEncoded[] = {0, 0, 0, 2, 16, 0, 1, 0, 97, 0, 97, 1, 0, 1, 0};
    static const dcpU8 text[] = "Dictionary encoding: BPE, n-gram, LZ, Snappy, Zstandard, Brotli.";
    static const dcpU8 abracadabra[] = "abracadabra abracadabra abracadabra";
    static const dcpU8 badTokenBits[] = {0, 0, 0, 1, 7};
    static const dcpU8 badMerge[] = {0, 0, 0, 1, 16, 0, 1, 1, 0, 0, 0};
    static const dcpU8 badToken[] = {0, 0, 0, 1, 16, 0, 0, 1, 44};
    static const dcpU8 truncated[] = {0, 0};
    static const dcpU8 emptyWrongHint[] = {0, 0, 0, 0};
    dcpU8 allBytes[256];
    dcpU8 pattern[2048];
    dcpU8 repeated[4096];
    dcpU8 hugeExpansion[128];
    DCP_BitOutput *encoded;
    DCP_BitInput *stream;
    dcpSize index;
    dcpSize position;
    dcpU16 value;

    for (index = 0; index < 256; index++)
    {
        allBytes[index] = (dcpU8)index;
    }
    for (index = 0; index < 2048; index++)
    {
        pattern[index] = (dcpU8)("abcde"[index % 5]);
    }
    for (index = 0; index < 4096; index++)
    {
        repeated[index] = 'a';
    }

    checkEncoded("bpe empty", DCP_BpeEncode, single, 0, emptyEncoded, sizeof(emptyEncoded));
    checkEncoded("bpe single", DCP_BpeEncode, single, sizeof(single), singleEncoded,
                 sizeof(singleEncoded));
    checkEncoded("bpe four as", DCP_BpeEncode, fourAs, sizeof(fourAs), fourAsEncoded,
                 sizeof(fourAsEncoded));
    checkRoundTrip("bpe empty", DCP_BpeEncode, DCP_BpeDecode, single, 0);
    checkRoundTrip("bpe single", DCP_BpeEncode, DCP_BpeDecode, single, sizeof(single));
    checkRoundTrip("bpe four as", DCP_BpeEncode, DCP_BpeDecode, fourAs, sizeof(fourAs));
    checkRoundTrip("bpe text", DCP_BpeEncode, DCP_BpeDecode, text, sizeof(text) - 1);
    checkRoundTrip("bpe abracadabra", DCP_BpeEncode, DCP_BpeDecode, abracadabra,
                   sizeof(abracadabra) - 1);
    checkRoundTrip("bpe all bytes", DCP_BpeEncode, DCP_BpeDecode, allBytes, sizeof(allBytes));
    checkRoundTrip("bpe pattern", DCP_BpeEncode, DCP_BpeDecode, pattern, sizeof(pattern));
    checkRoundTrip("bpe repeated", DCP_BpeEncode, DCP_BpeDecode, repeated, sizeof(repeated));

    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, repeated, sizeof(repeated)) == DCP_OK);
    CHECK(DCP_BpeEncode(encoded, stream, sizeof(repeated)) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(encoded) < sizeof(repeated) / 4);
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(encoded);

    checkDecodeStatus("bpe bad token bits", DCP_BpeDecode, badTokenBits, sizeof(badTokenBits), 1,
                      DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("bpe bad merge", DCP_BpeDecode, badMerge, sizeof(badMerge), 1,
                      DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("bpe bad token", DCP_BpeDecode, badToken, sizeof(badToken), 1,
                      DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("bpe truncated", DCP_BpeDecode, truncated, sizeof(truncated), 0,
                      DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("bpe empty wrong hint", DCP_BpeDecode, emptyWrongHint, sizeof(emptyWrongHint),
                      1, DCP_ERROR_MALFORMED_INPUT);

    hugeExpansion[0] = 0;
    hugeExpansion[1] = 0;
    hugeExpansion[2] = 0;
    hugeExpansion[3] = 1;
    hugeExpansion[4] = 16;
    hugeExpansion[5] = 0;
    hugeExpansion[6] = 23;
    position = 7;
    for (index = 0; index < 23; index++)
    {
        if (index == 0)
        {
            value = 0;
        }
        else
        {
            value = (dcpU16)(256 + index - 1);
        }
        hugeExpansion[position] = (dcpU8)(value >> 8);
        hugeExpansion[position + 1] = (dcpU8)(value & 0xFF);
        hugeExpansion[position + 2] = (dcpU8)(value >> 8);
        hugeExpansion[position + 3] = (dcpU8)(value & 0xFF);
        position += 4;
    }
    checkDecodeStatus("bpe huge expansion", DCP_BpeDecode, hugeExpansion, position, 1,
                      DCP_ERROR_MALFORMED_INPUT);
}

int main(void)
{
    testBwt();
    testLz();
    testLzw();
    testBpe();

    if (gFailures != 0)
    {
        printf("%d dictionary codec test(s) failed\n", gFailures);
        return 1;
    }
    printf("all dictionary codec tests passed\n");
    return 0;
}
