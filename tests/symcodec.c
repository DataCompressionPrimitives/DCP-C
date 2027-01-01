#include "dcp/dcp.h"
#include "dcp/codes/morse.h"
#include "dcp/codes/varicod.h"
#include "dcp/codes/smaz.h"
#include "dcp/codes/varname.h"
#include "dcp/codes/prefix.h"
#include "dcp/codes/match.h"
#include "dcp/codes/dictsup.h"
#include "dcp/codes/dict.h"
#include "dcp/prim/elias/gamma.h"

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

    (void)name;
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
    DCP_DestroyBitOutput(output);
    DCP_DestroyBitInput(stream);
}

static void checkDecodeOutput(const char *name, DcpDecodeFn decode, const dcpU8 *data,
                              dcpSize dataLength, dcpSize outputLength, const dcpU8 *expected,
                              dcpSize expectedLength)
{
    DCP_BitInput *stream;
    DCP_BitOutput *output;
    DCP_Status status;

    (void)name;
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
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) == expectedLength);
    if (status == DCP_OK && DCP_BitOutputSize(output) == expectedLength && expectedLength != 0)
    {
        CHECK(memcmp(DCP_BitOutputData(output), expected, expectedLength) == 0);
    }
    DCP_DestroyBitOutput(output);
    DCP_DestroyBitInput(stream);
}

static void testMorse(void)
{
    static const dcpU8 sos[] = {'S', 'O', 'S'};
    static const dcpU8 sosEncoded[] = {0x54, 0xA8, 0x54};
    static const dcpU8 helloText[] = "HELLO WORLD 73.";
    static const dcpU8 helloEncoded[] = {0x55, 0x11, 0x94, 0x65, 0x2A, 0x36, 0x8A, 0x86,
                                         0x46, 0x52, 0x53, 0xA5, 0x45, 0x68, 0x66, 0x60};
    static const dcpU8 abText[] = {'A', ' ', 'B'};
    static const dcpU8 abEncoded[] = {0x63, 0x95, 0x00};
    static const dcpU8 digitsText[] = "0123456789";
    static const dcpU8 digitsEncoded[] = {0xAA, 0x86, 0xA8, 0x5A, 0x85, 0x68, 0x55, 0x85,
                                          0x54, 0x95, 0x4A, 0x54, 0xA9, 0x4A, 0xA4};
    static const dcpU8 allText[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,?'!/()&:;=+-_\"$@";
    static const dcpU8 lower[] = "hello";
    static const dcpU8 emptyChar[] = {0x00};
    static const dcpU8 wordInside[] = {0x70};
    static const dcpU8 unknownCode[] = {0x55, 0x55, 0x00};
    DCP_BitInput *stream;
    DCP_BitOutput *encoded;
    DCP_Status status;

    checkEncoded("morse sos", DCP_MorseEncode, sos, sizeof(sos), sosEncoded, sizeof(sosEncoded));
    checkEncoded("morse hello", DCP_MorseEncode, helloText, sizeof(helloText) - 1, helloEncoded,
                 sizeof(helloEncoded));
    checkEncoded("morse a b", DCP_MorseEncode, abText, sizeof(abText), abEncoded,
                 sizeof(abEncoded));
    checkEncoded("morse digits", DCP_MorseEncode, digitsText, sizeof(digitsText) - 1, digitsEncoded,
                 sizeof(digitsEncoded));
    checkDecodeOutput("morse sos decode", DCP_MorseDecode, sosEncoded, sizeof(sosEncoded),
                      sizeof(sos), sos, sizeof(sos));
    checkRoundTrip("morse empty", DCP_MorseEncode, DCP_MorseDecode, sos, 0);
    checkRoundTrip("morse all", DCP_MorseEncode, DCP_MorseDecode, allText, sizeof(allText) - 1);
    checkRoundTrip("morse space", DCP_MorseEncode, DCP_MorseDecode, abText, sizeof(abText));

    checkDecodeStatus("morse empty code", DCP_MorseDecode, emptyChar, sizeof(emptyChar), 1,
                      DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("morse word space inside", DCP_MorseDecode, wordInside, sizeof(wordInside), 1,
                      DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("morse unknown code", DCP_MorseDecode, unknownCode, sizeof(unknownCode), 1,
                      DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("morse truncated decode", DCP_MorseDecode, sosEncoded, 0, 1,
                      DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("morse truncated prefix", DCP_MorseDecode, sosEncoded, 1, 3,
                      DCP_ERROR_TRUNCATED_INPUT);

    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, lower, 0) == DCP_OK);
    if (encoded != DCP_NULL && stream != DCP_NULL)
    {
        status = DCP_MorseEncode(encoded, stream, sizeof(lower) - 1);
        CHECK(status == DCP_ERROR_TRUNCATED_INPUT);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(encoded);

    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, lower, sizeof(lower) - 1) == DCP_OK);
    if (encoded != DCP_NULL && stream != DCP_NULL)
    {
        status = DCP_MorseEncode(encoded, stream, sizeof(lower) - 1);
        CHECK(status == DCP_ERROR_INVALID_ARGUMENT);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(encoded);

    CHECK(DCP_MorseEncode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_MorseDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testVaricode(void)
{
    static const dcpU8 aText[] = {'A'};
    static const dcpU8 aEncoded[] = {0x02, 0x10};
    static const dcpU8 hiText[] = {'H', 'i', '!'};
    static const dcpU8 hiEncoded[] = {0x02, 0x48, 0x1A, 0x81, 0x10};
    static const dcpU8 text[] = "Variable length code";
    static const dcpU8 textEncoded[] = {0x02, 0xB8, 0x18, 0x80, 0xE6, 0x06, 0xA0, 0x31,
                                        0x01, 0x8C, 0x0D, 0xA0, 0x66, 0x04, 0x20, 0x6D,
                                        0x03, 0x30, 0x1B, 0xC0, 0xD0, 0x07, 0x50, 0x34,
                                        0x82, 0x10, 0x32, 0x01, 0xC0, 0x0C, 0xA0, 0x66};
    static const dcpU8 bytesText[] = {0, 1, 127, 128, 255};
    static const dcpU8 bytesEncoded[] = {0xA0, 0x10, 0x00, 0x20, 0x40, 0x20, 0x00};
    dcpU8 allBytes[256];
    DCP_BitOutput *bits;
    DCP_BitInput *stream;
    dcpSize index;
    DCP_Status status;

    checkEncoded("varicode A", DCP_VaricodeEncode, aText, sizeof(aText), aEncoded,
                 sizeof(aEncoded));
    checkEncoded("varicode Hi!", DCP_VaricodeEncode, hiText, sizeof(hiText), hiEncoded,
                 sizeof(hiEncoded));
    checkEncoded("varicode text", DCP_VaricodeEncode, text, sizeof(text) - 1, textEncoded,
                 sizeof(textEncoded));
    checkEncoded("varicode bytes", DCP_VaricodeEncode, bytesText, sizeof(bytesText), bytesEncoded,
                 sizeof(bytesEncoded));
    checkDecodeOutput("varicode Hi! decode", DCP_VaricodeDecode, hiEncoded, sizeof(hiEncoded),
                      sizeof(hiText), hiText, sizeof(hiText));
    checkRoundTrip("varicode empty", DCP_VaricodeEncode, DCP_VaricodeDecode, aText, 0);
    for (index = 0; index < 256; index++)
    {
        allBytes[index] = (dcpU8)index;
    }
    checkRoundTrip("varicode all bytes", DCP_VaricodeEncode, DCP_VaricodeDecode, allBytes,
                   sizeof(allBytes));
    checkDecodeStatus("varicode truncated", DCP_VaricodeDecode, aEncoded, 0, 1,
                      DCP_ERROR_TRUNCATED_INPUT);

    bits = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&bits, DCP_NULL) == DCP_OK);
    if (bits != DCP_NULL)
    {
        CHECK(DCP_EliasGammaWrite(bits, 300) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(bits) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&stream, DCP_BitOutputData(bits),
                                          DCP_BitOutputSize(bits)) == DCP_OK);
    }
    if (stream != DCP_NULL)
    {
        checkDecodeStatus("varicode out of range", DCP_VaricodeDecode, DCP_BitOutputData(bits),
                          DCP_BitOutputSize(bits), 1, DCP_ERROR_MALFORMED_INPUT);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(bits);

    CHECK(DCP_VaricodeEncode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_VaricodeDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    (void)status;
}

static void testSmaz(void)
{
    static const dcpU8 text[] =
        "the data compression primitive string is common and shared. the data string.";
    static const dcpU8 textEncoded[] = {0x00, 0x35, 0xFE, 0x01, 0x20, 0x36, 0x03, 0xFE, 0x01, 0x20,
                                        0x37, 0xFE, 0x01, 0x20, 0x38, 0x0A, 0xFE, 0x01, 0x20, 0x3A,
                                        0x09, 0x1B, 0xFE, 0x01, 0x20, 0x3B, 0xFE, 0x02, 0x2E, 0x20,
                                        0x00, 0x35, 0xFE, 0x01, 0x20, 0x38, 0xFE, 0x01, 0x2E};
    static const dcpU8 hello[] = "hello";
    static const dcpU8 helloEncoded[] = {0x27, 0xFE, 0x03, 0x6C, 0x6C, 0x6F};
    static const dcpU8 theText[] = "the ";
    static const dcpU8 theEncoded[] = {0x00};
    static const dcpU8 abcdef[] = "abcdef";
    static const dcpU8 abcdefEncoded[] = {0xFE, 0x06, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66};
    static const dcpU8 dataComp[] = "data compression";
    static const dcpU8 dataCompEncoded[] = {0x35, 0xFE, 0x01, 0x20, 0x36, 0x03};
    static const dcpU8 commonHead[] = "common header";
    static const dcpU8 commonHeadEncoded[] = {0x3A, 0xFE, 0x01, 0x20, 0x3C};
    static const dcpU8 special[] = {0, 254, 255, 65};
    static const dcpU8 specialEncoded[] = {0xFE, 0x04, 0x00, 0xFE, 0xFF, 0x41};
    static const dcpU8 zeroLiteral[] = {0xFE, 0x00, 0xFE, 0x01, 0x61};
    static const dcpU8 zeroLiteralOut[] = {0x61};
    static const dcpU8 truncatedLiteral[] = {0xFE};
    static const dcpU8 truncatedBody[] = {0xFE, 0x03, 0x61};
    static const dcpU8 literalTooLong[] = {0xFE, 0x05, 0x61};
    static const dcpU8 unknown61[] = {61};
    static const dcpU8 unknown255[] = {255};
    dcpU8 allBytes[256];
    const dcpU8 *entryBytes;
    dcpSize entryLength;
    DCP_BitOutput *encoded;
    DCP_BitInput *stream;
    dcpSize index;
    DCP_Status status;

    checkEncoded("smaz text", DCP_SmazEncode, text, sizeof(text) - 1, textEncoded,
                 sizeof(textEncoded));
    checkEncoded("smaz hello", DCP_SmazEncode, hello, sizeof(hello) - 1, helloEncoded,
                 sizeof(helloEncoded));
    checkEncoded("smaz the", DCP_SmazEncode, theText, sizeof(theText) - 1, theEncoded,
                 sizeof(theEncoded));
    checkEncoded("smaz abcdef", DCP_SmazEncode, abcdef, sizeof(abcdef) - 1, abcdefEncoded,
                 sizeof(abcdefEncoded));
    checkEncoded("smaz data compression", DCP_SmazEncode, dataComp, sizeof(dataComp) - 1,
                 dataCompEncoded, sizeof(dataCompEncoded));
    checkEncoded("smaz common header", DCP_SmazEncode, commonHead, sizeof(commonHead) - 1,
                 commonHeadEncoded, sizeof(commonHeadEncoded));
    checkEncoded("smaz special", DCP_SmazEncode, special, sizeof(special), specialEncoded,
                 sizeof(specialEncoded));
    checkDecodeOutput("smaz hello decode", DCP_SmazDecode, helloEncoded, sizeof(helloEncoded),
                      sizeof(hello) - 1, hello, sizeof(hello) - 1);
    checkRoundTrip("smaz empty", DCP_SmazEncode, DCP_SmazDecode, hello, 0);
    for (index = 0; index < 256; index++)
    {
        allBytes[index] = (dcpU8)index;
    }
    checkRoundTrip("smaz all bytes", DCP_SmazEncode, DCP_SmazDecode, allBytes, sizeof(allBytes));
    checkDecodeOutput("smaz zero literal", DCP_SmazDecode, zeroLiteral, sizeof(zeroLiteral), 1,
                      zeroLiteralOut, sizeof(zeroLiteralOut));
    CHECK(DCP_SmazDictionarySize() == 61u);
    CHECK(DCP_SmazDictionaryEntry(0u, &entryBytes, &entryLength) == DCP_OK);
    CHECK(entryLength == 4u && memcmp(entryBytes, "the ", 4) == 0);
    CHECK(DCP_SmazDictionaryEntry(60u, &entryBytes, &entryLength) == DCP_OK);
    CHECK(entryLength == 6u && memcmp(entryBytes, "header", 6) == 0);
    CHECK(DCP_SmazDictionaryEntry(61u, &entryBytes, &entryLength) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SmazDictionaryEntry(0u, DCP_NULL, &entryLength) == DCP_ERROR_INVALID_ARGUMENT);

    checkDecodeStatus("smaz truncated literal", DCP_SmazDecode, truncatedLiteral,
                      sizeof(truncatedLiteral), 1, DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("smaz truncated body", DCP_SmazDecode, truncatedBody, sizeof(truncatedBody),
                      3, DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("smaz literal too long", DCP_SmazDecode, literalTooLong,
                      sizeof(literalTooLong), 1, DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("smaz entry too long", DCP_SmazDecode, theEncoded, sizeof(theEncoded), 3,
                      DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("smaz unknown 61", DCP_SmazDecode, unknown61, sizeof(unknown61), 1,
                      DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("smaz unknown 255", DCP_SmazDecode, unknown255, sizeof(unknown255), 1,
                      DCP_ERROR_MALFORMED_INPUT);

    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, hello, 0) == DCP_OK);
    if (encoded != DCP_NULL && stream != DCP_NULL)
    {
        status = DCP_SmazEncode(encoded, stream, (dcpSize)2147483647u + (dcpSize)1u);
        CHECK(status == DCP_ERROR_OVERFLOW);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(encoded);
    CHECK(DCP_SmazEncode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SmazDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testVariableName(void)
{
    static const dcpU8 text[] =
        "longVariableName + longVariableName * longVariableName = result; result++;";
    static const dcpU8 textEncoded[] = {
        0x01, 0x00, 0x10, 0x6C, 0x6F, 0x6E, 0x67, 0x56, 0x61, 0x72, 0x69, 0x61, 0x62,
        0x6C, 0x65, 0x4E, 0x61, 0x6D, 0x65, 0x00, 0x20, 0x00, 0x2B, 0x00, 0x20, 0x02,
        0x00, 0x00, 0x00, 0x20, 0x00, 0x2A, 0x00, 0x20, 0x02, 0x00, 0x00, 0x00, 0x20,
        0x00, 0x3D, 0x00, 0x20, 0x01, 0x00, 0x06, 0x72, 0x65, 0x73, 0x75, 0x6C, 0x74,
        0x00, 0x3B, 0x00, 0x20, 0x02, 0x00, 0x01, 0x00, 0x2B, 0x00, 0x2B, 0x00, 0x3B};
    static const dcpU8 foo[] = "foo.bar(foo)";
    static const dcpU8 fooEncoded[] = {0x01, 0x00, 0x03, 0x66, 0x6F, 0x6F, 0x00,
                                       0x2E, 0x01, 0x00, 0x03, 0x62, 0x61, 0x72,
                                       0x00, 0x28, 0x02, 0x00, 0x00, 0x00, 0x29};
    static const dcpU8 mixed[] = "a1 _b a1!";
    static const dcpU8 mixedEncoded[] = {0x01, 0x00, 0x02, 0x61, 0x31, 0x00, 0x20, 0x01, 0x00, 0x02,
                                         0x5F, 0x62, 0x00, 0x20, 0x02, 0x00, 0x00, 0x00, 0x21};
    static const dcpU8 repeated[] = "aaaaaaaaaa";
    static const dcpU8 repeatedEncoded[] = {0x01, 0x00, 0x0A, 0x61, 0x61, 0x61, 0x61,
                                            0x61, 0x61, 0x61, 0x61, 0x61, 0x61};
    static const dcpU8 bytesText[] = {0, 1, 'a', 'b', ' ', 'a', 'b', 255};
    static const dcpU8 bytesEncoded[] = {0x00, 0x00, 0x00, 0x01, 0x01, 0x00, 0x02, 0x61,
                                         0x62, 0x00, 0x20, 0x02, 0x00, 0x00, 0x00, 0xFF};
    static const dcpU8 unknownRecord[] = {9};
    static const dcpU8 badRef[] = {0x02, 0x00, 0x00};
    static const dcpU8 defTooLong[] = {0x01, 0x00, 0x03, 'a', 'b', 'c'};
    static const dcpU8 truncatedHeader[] = {0x01, 0x00};
    static const dcpU8 truncatedLiteral[] = {0x00};
    static const dcpU8 truncatedBody[] = {0x01, 0x00, 0x03, 'a'};
    static const dcpU8 emptyNames[] = {0x01, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 'x'};
    static const dcpU8 emptyNamesOut[] = {'x'};
    dcpU8 allBytes[256];
    DCP_BitOutput *encoded;
    DCP_BitInput *stream;
    dcpSize index;
    DCP_Status status;

    checkEncoded("varname text", DCP_VariableNameEncode, text, sizeof(text) - 1, textEncoded,
                 sizeof(textEncoded));
    checkEncoded("varname foo", DCP_VariableNameEncode, foo, sizeof(foo) - 1, fooEncoded,
                 sizeof(fooEncoded));
    checkEncoded("varname mixed", DCP_VariableNameEncode, mixed, sizeof(mixed) - 1, mixedEncoded,
                 sizeof(mixedEncoded));
    checkEncoded("varname repeated", DCP_VariableNameEncode, repeated, sizeof(repeated) - 1,
                 repeatedEncoded, sizeof(repeatedEncoded));
    checkEncoded("varname bytes", DCP_VariableNameEncode, bytesText, sizeof(bytesText),
                 bytesEncoded, sizeof(bytesEncoded));
    checkDecodeOutput("varname foo decode", DCP_VariableNameDecode, fooEncoded, sizeof(fooEncoded),
                      sizeof(foo) - 1, foo, sizeof(foo) - 1);
    checkRoundTrip("varname empty", DCP_VariableNameEncode, DCP_VariableNameDecode, text, 0);
    checkRoundTrip("varname text roundtrip", DCP_VariableNameEncode, DCP_VariableNameDecode, text,
                   sizeof(text) - 1);
    for (index = 0; index < 256; index++)
    {
        allBytes[index] = (dcpU8)index;
    }
    checkRoundTrip("varname all bytes", DCP_VariableNameEncode, DCP_VariableNameDecode, allBytes,
                   sizeof(allBytes));
    checkDecodeOutput("varname empty names", DCP_VariableNameDecode, emptyNames, sizeof(emptyNames),
                      1, emptyNamesOut, sizeof(emptyNamesOut));
    CHECK(DCP_VariableNameIsNameCharacter((dcpU8)'a') == DCP_TRUE);
    CHECK(DCP_VariableNameIsNameCharacter((dcpU8)'Z') == DCP_TRUE);
    CHECK(DCP_VariableNameIsNameCharacter((dcpU8)'0') == DCP_TRUE);
    CHECK(DCP_VariableNameIsNameCharacter((dcpU8)'_') == DCP_TRUE);
    CHECK(DCP_VariableNameIsNameCharacter((dcpU8)'-') == DCP_FALSE);
    CHECK(DCP_VariableNameIsNameCharacter((dcpU8)' ') == DCP_FALSE);

    checkDecodeStatus("varname unknown record", DCP_VariableNameDecode, unknownRecord,
                      sizeof(unknownRecord), 1, DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("varname bad ref", DCP_VariableNameDecode, badRef, sizeof(badRef), 1,
                      DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("varname def too long", DCP_VariableNameDecode, defTooLong,
                      sizeof(defTooLong), 2, DCP_ERROR_MALFORMED_INPUT);
    checkDecodeStatus("varname truncated header", DCP_VariableNameDecode, truncatedHeader,
                      sizeof(truncatedHeader), 1, DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("varname truncated literal", DCP_VariableNameDecode, truncatedLiteral,
                      sizeof(truncatedLiteral), 1, DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("varname truncated body", DCP_VariableNameDecode, truncatedBody,
                      sizeof(truncatedBody), 3, DCP_ERROR_TRUNCATED_INPUT);

    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, text, 0) == DCP_OK);
    if (encoded != DCP_NULL && stream != DCP_NULL)
    {
        status = DCP_VariableNameEncode(encoded, stream, (dcpSize)2147483647u + (dcpSize)1u);
        CHECK(status == DCP_ERROR_OVERFLOW);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(encoded);
    CHECK(DCP_VariableNameEncode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_VariableNameDecode(DCP_NULL, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testPrefix(void)
{
    DCP_PrefixCodeNode nodes[8];
    dcpU32 nodeCount;
    dcpI32 leafA;
    dcpI32 leafB;
    dcpI32 leafC;
    dcpI32 left;
    dcpI32 root;
    DCP_BitOutput *encoded;
    DCP_BitInput *stream;
    DCP_Status status;
    static const dcpU8 aaa[] = {'A', 'A', 'A'};
    static const dcpU8 aaaEncoded[] = {0x20, 0x80};
    static const dcpU8 aaaa[] = {'A', 'A', 'A', 'A'};
    static const dcpU8 aaaaEncoded[] = {0x90, 0x48, 0x3E};
    static const dcpU8 abba[] = {'A', 'B', 'B', 'A'};
    static const dcpU8 abbaEncoded[] = {0x90, 0x48, 0x4C};
    static const dcpU8 abc[] = {'A', 'B', 'C'};
    static const dcpU8 abcEncoded[] = {0xC8, 0x24, 0x22, 0x18, 0xC0};
    static const dcpU8 deep[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

    nodeCount = 0;
    CHECK(DCP_PrefixNodeLeaf(nodes, 8u, &nodeCount, 'A', 1, &leafA) == DCP_OK);
    CHECK(DCP_PrefixNodeLeaf(nodes, 8u, &nodeCount, 'B', 1, &leafB) == DCP_OK);
    CHECK(DCP_PrefixNodeLeaf(nodes, 8u, &nodeCount, 'C', 1, &leafC) == DCP_OK);
    CHECK(nodeCount == 3u);
    CHECK(DCP_PrefixNodeIsLeaf(&nodes[leafA]) == DCP_TRUE);
    CHECK(DCP_PrefixNodeLeaf(nodes, 2u, &nodeCount, 'X', 1, &left) == DCP_ERROR_BUFFER_TOO_SMALL);

    root = leafA;
    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    if (encoded != DCP_NULL)
    {
        CHECK(DCP_PrefixEncodePayload(encoded, aaa, sizeof(aaa), nodes, nodeCount, root) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(encoded) == sizeof(aaaEncoded));
        CHECK(DCP_BitOutputSize(encoded) != sizeof(aaaEncoded) ||
              memcmp(DCP_BitOutputData(encoded), aaaEncoded, sizeof(aaaEncoded)) == 0);
    }
    if (encoded != DCP_NULL)
    {
        CHECK(DCP_CreateByteArrayBitInput(&stream, DCP_BitOutputData(encoded),
                                          DCP_BitOutputSize(encoded)) == DCP_OK);
    }
    if (stream != DCP_NULL)
    {
        DCP_BitOutput *decoded;

        decoded = DCP_NULL;
        CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
        if (decoded != DCP_NULL)
        {
            CHECK(DCP_PrefixDecodePayload(stream, decoded, sizeof(aaa)) == DCP_OK);
            CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
            CHECK(DCP_BitOutputSize(decoded) == sizeof(aaa));
            CHECK(DCP_BitOutputSize(decoded) != sizeof(aaa) ||
                  memcmp(DCP_BitOutputData(decoded), aaa, sizeof(aaa)) == 0);
        }
        DCP_DestroyBitOutput(decoded);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(encoded);

    CHECK(DCP_PrefixNodeInternal(nodes, 8u, &nodeCount, leafA, leafA, &root) == DCP_OK);
    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    if (encoded != DCP_NULL)
    {
        CHECK(DCP_PrefixEncodePayload(encoded, aaaa, sizeof(aaaa), nodes, nodeCount, root) ==
              DCP_OK);
        CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(encoded) == sizeof(aaaaEncoded));
        CHECK(DCP_BitOutputSize(encoded) != sizeof(aaaaEncoded) ||
              memcmp(DCP_BitOutputData(encoded), aaaaEncoded, sizeof(aaaaEncoded)) == 0);
    }
    if (encoded != DCP_NULL)
    {
        CHECK(DCP_CreateByteArrayBitInput(&stream, DCP_BitOutputData(encoded),
                                          DCP_BitOutputSize(encoded)) == DCP_OK);
    }
    if (stream != DCP_NULL)
    {
        DCP_BitOutput *decoded;

        decoded = DCP_NULL;
        CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
        if (decoded != DCP_NULL)
        {
            CHECK(DCP_PrefixDecodePayload(stream, decoded, sizeof(aaaa)) == DCP_OK);
            CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
            CHECK(DCP_BitOutputSize(decoded) == sizeof(aaaa));
            CHECK(DCP_BitOutputSize(decoded) != sizeof(aaaa) ||
                  memcmp(DCP_BitOutputData(decoded), aaaa, sizeof(aaaa)) == 0);
        }
        DCP_DestroyBitOutput(decoded);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(encoded);

    nodeCount = 3u;
    CHECK(DCP_PrefixNodeInternal(nodes, 8u, &nodeCount, leafA, leafB, &root) == DCP_OK);
    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    if (encoded != DCP_NULL)
    {
        CHECK(DCP_PrefixEncodePayload(encoded, abba, sizeof(abba), nodes, nodeCount, root) ==
              DCP_OK);
        CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(encoded) == sizeof(abbaEncoded));
        CHECK(DCP_BitOutputSize(encoded) != sizeof(abbaEncoded) ||
              memcmp(DCP_BitOutputData(encoded), abbaEncoded, sizeof(abbaEncoded)) == 0);
    }
    if (encoded != DCP_NULL)
    {
        CHECK(DCP_CreateByteArrayBitInput(&stream, DCP_BitOutputData(encoded),
                                          DCP_BitOutputSize(encoded)) == DCP_OK);
    }
    if (stream != DCP_NULL)
    {
        DCP_BitOutput *decoded;

        decoded = DCP_NULL;
        CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
        if (decoded != DCP_NULL)
        {
            CHECK(DCP_PrefixDecodePayload(stream, decoded, sizeof(abba)) == DCP_OK);
            CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
            CHECK(DCP_BitOutputSize(decoded) == sizeof(abba));
            CHECK(DCP_BitOutputSize(decoded) != sizeof(abba) ||
                  memcmp(DCP_BitOutputData(decoded), abba, sizeof(abba)) == 0);
        }
        DCP_DestroyBitOutput(decoded);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(encoded);

    nodeCount = 3u;
    CHECK(DCP_PrefixNodeInternal(nodes, 8u, &nodeCount, leafA, leafB, &left) == DCP_OK);
    CHECK(DCP_PrefixNodeInternal(nodes, 8u, &nodeCount, left, leafC, &root) == DCP_OK);
    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    if (encoded != DCP_NULL)
    {
        CHECK(DCP_PrefixEncodePayload(encoded, abc, sizeof(abc), nodes, nodeCount, root) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(encoded) == sizeof(abcEncoded));
        CHECK(DCP_BitOutputSize(encoded) != sizeof(abcEncoded) ||
              memcmp(DCP_BitOutputData(encoded), abcEncoded, sizeof(abcEncoded)) == 0);
    }
    if (encoded != DCP_NULL)
    {
        CHECK(DCP_CreateByteArrayBitInput(&stream, DCP_BitOutputData(encoded),
                                          DCP_BitOutputSize(encoded)) == DCP_OK);
    }
    if (stream != DCP_NULL)
    {
        DCP_BitOutput *decoded;

        decoded = DCP_NULL;
        CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
        if (decoded != DCP_NULL)
        {
            CHECK(DCP_PrefixDecodePayload(stream, decoded, sizeof(abc)) == DCP_OK);
            CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
            CHECK(DCP_BitOutputSize(decoded) == sizeof(abc));
            CHECK(DCP_BitOutputSize(decoded) != sizeof(abc) ||
                  memcmp(DCP_BitOutputData(decoded), abc, sizeof(abc)) == 0);
        }
        DCP_DestroyBitOutput(decoded);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(encoded);

    encoded = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    if (encoded != DCP_NULL)
    {
        CHECK(DCP_PrefixEncodePayload(encoded, DCP_NULL, 0, DCP_NULL, 0, -1) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(encoded) == 0);
    }
    DCP_DestroyBitOutput(encoded);

    stream = DCP_NULL;
    encoded = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitInput(&stream, aaaa, 0) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    if (stream != DCP_NULL && encoded != DCP_NULL)
    {
        CHECK(DCP_PrefixDecodePayload(stream, encoded, 0) == DCP_OK);
        CHECK(DCP_BitOutputSize(encoded) == 0);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(encoded);

    nodeCount = 3u;
    CHECK(DCP_PrefixNodeInternal(nodes, 8u, &nodeCount, leafA, leafB, &root) == DCP_OK);
    encoded = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    if (encoded != DCP_NULL)
    {
        status = DCP_PrefixEncodePayload(encoded, (const dcpU8 *)"C", 1, nodes, nodeCount, root);
        CHECK(status == DCP_ERROR_INVALID_ARGUMENT);
    }
    DCP_DestroyBitOutput(encoded);

    checkDecodeStatus("prefix truncated tree", DCP_PrefixDecodePayload, aaaa, 0, 1,
                      DCP_ERROR_TRUNCATED_INPUT);
    checkDecodeStatus("prefix deep tree", DCP_PrefixDecodePayload, deep, sizeof(deep), 1,
                      DCP_ERROR_MALFORMED_INPUT);
}

static void testMatchFinder(void)
{
    static const dcpU8 input[] = "abcabcabcabc";
    static const dcpU8 single[] = {'A', 'B', 'C'};
    DCP_Lz77MatchFinder finder;
    DCP_Lz77Match match;
    dcpSize position;
    dcpSize length;
    DCP_Status status;

    length = sizeof(input) - 1u;
    status = DCP_Lz77MatchFinderInitDefault(&finder, input, length, 64u, 3u, 32u);
    CHECK(status == DCP_OK);
    if (status == DCP_OK)
    {
        CHECK(DCP_Lz77MatchFinderFindLongest(&finder, 0u, &match) == DCP_OK);
        CHECK(DCP_Lz77MatchFound(&match) == DCP_FALSE);
        CHECK(match.length == 0u && match.distance == 0u);
        for (position = 0; position < length; position++)
        {
            if (position + 3u < length)
            {
                CHECK(DCP_Lz77MatchFinderInsert(&finder, position) == DCP_OK);
            }
        }
        CHECK(DCP_Lz77MatchFinderFindLongest(&finder, 3u, &match) == DCP_OK);
        CHECK(DCP_Lz77MatchFound(&match) == DCP_TRUE);
        CHECK(match.length == 9u);
        CHECK(match.distance == 3u);
        CHECK(DCP_Lz77MatchFinderFindLongest(&finder, length - 2u, &match) == DCP_OK);
        CHECK(DCP_Lz77MatchFound(&match) == DCP_FALSE);
        CHECK(DCP_Lz77MatchFinderFindLongest(&finder, length, &match) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_Lz77MatchFinderInsert(&finder, length) == DCP_ERROR_INVALID_ARGUMENT);
        DCP_Lz77MatchFinderRelease(&finder);
    }

    status =
        DCP_Lz77MatchFinderInit(&finder, input, length, 2u, 3u, 32u, 64u, DCP_DefaultAllocator());
    CHECK(status == DCP_OK);
    if (status == DCP_OK)
    {
        for (position = 0; position < length; position++)
        {
            if (position + 3u < length)
            {
                CHECK(DCP_Lz77MatchFinderInsert(&finder, position) == DCP_OK);
            }
        }
        CHECK(DCP_Lz77MatchFinderFindLongest(&finder, 3u, &match) == DCP_OK);
        CHECK(DCP_Lz77MatchFound(&match) == DCP_FALSE);
        DCP_Lz77MatchFinderRelease(&finder);
    }

    status = DCP_Lz77MatchFinderInit(&finder, single, sizeof(single), 2u, 3u, 32u, 64u,
                                     DCP_DefaultAllocator());
    CHECK(status == DCP_OK);
    if (status == DCP_OK)
    {
        CHECK(DCP_Lz77MatchFinderInsert(&finder, 0u) == DCP_OK);
        CHECK(DCP_Lz77MatchFinderInsert(&finder, 2u) == DCP_OK);
        CHECK(DCP_Lz77MatchFinderFindLongest(&finder, 0u, &match) == DCP_OK);
        CHECK(DCP_Lz77MatchFound(&match) == DCP_FALSE);
        DCP_Lz77MatchFinderRelease(&finder);
    }

    CHECK(DCP_Lz77MatchFinderInit(DCP_NULL, input, length, 2u, 3u, 32u, 64u,
                                  DCP_DefaultAllocator()) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Lz77MatchFinderInit(&finder, DCP_NULL, length, 2u, 3u, 32u, 64u,
                                  DCP_DefaultAllocator()) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Lz77MatchFinderInit(&finder, input, length, 0u, 3u, 32u, 64u,
                                  DCP_DefaultAllocator()) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Lz77MatchFinderInit(&finder, input, length, 2u, 0u, 32u, 64u,
                                  DCP_DefaultAllocator()) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Lz77MatchFinderInit(&finder, input, length, 2u, 33u, 32u, 64u,
                                  DCP_DefaultAllocator()) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Lz77MatchFinderInit(&finder, input, length, 2u, 3u, 2u, 64u,
                                  DCP_DefaultAllocator()) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Lz77MatchFinderInit(&finder, input, length, 2u, 3u, 32u, 0u,
                                  DCP_DefaultAllocator()) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Lz77MatchFinderFindLongest(DCP_NULL, 0u, &match) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Lz77MatchFinderFindLongest(&finder, 0u, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Lz77MatchFinderInsert(DCP_NULL, 0u) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Lz77MatchFound(DCP_NULL) == DCP_FALSE);
    DCP_Lz77MatchFinderRelease(DCP_NULL);
}

static DCP_Status dcpTestIdentity(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length)
{
    dcpU8 buffer[64];
    dcpSize remaining;
    dcpSize chunk;
    DCP_Status status;

    remaining = length;
    while (remaining > 0)
    {
        chunk = remaining > (dcpSize)sizeof(buffer) ? (dcpSize)sizeof(buffer) : remaining;
        status = DCP_BitInputReadBytes(input, buffer, chunk);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_BitOutputWriteBytes(output, buffer, chunk);
        if (status != DCP_OK)
        {
            return status;
        }
        remaining -= chunk;
    }
    return DCP_OK;
}

static DCP_Status dcpTestEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length)
{
    return dcpTestIdentity(input, output, length);
}

static DCP_Status dcpTestDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length)
{
    return dcpTestIdentity(input, output, length);
}

static const dcpU8 dcpTestDictBytes[] = {'d', 'i', 'c', 't'};
static const dcpU8 dcpTestWrongBytes[] = {'x', 'x', 'x', 'x'};

static DCP_Status dcpTestPrefixShortDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                           dcpSize length)
{
    dcpSize count;
    dcpSize index;
    DCP_Status status;

    (void)input;
    count = length < (dcpSize)sizeof(dcpTestDictBytes) ? length : (dcpSize)sizeof(dcpTestDictBytes);
    for (index = 0; index < count; index++)
    {
        status = DCP_BitOutputWriteByte(output, dcpTestDictBytes[index]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

static DCP_Status dcpTestWrongPrefixDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                           dcpSize length)
{
    dcpSize count;
    dcpSize index;
    DCP_Status status;

    (void)input;
    count =
        length < (dcpSize)sizeof(dcpTestWrongBytes) ? length : (dcpSize)sizeof(dcpTestWrongBytes);
    for (index = 0; index < count; index++)
    {
        status = DCP_BitOutputWriteByte(output, dcpTestWrongBytes[index]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

static void checkDictionaryDecode(const char *name, const dcpU8 *data, dcpSize dataLength,
                                  const DCP_SharedDictionaryHint *hint,
                                  DCP_DictionaryCodecDecodeFn decode, const dcpU8 *magic,
                                  dcpSize magicLength, DCP_Status expected)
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
    status = DCP_DictionaryDecode(stream, output, hint, decode, magic, magicLength);
    if (status != expected)
    {
        printf("FAIL %s: decode returned %s expected %s\n", name, DCP_StatusString(status),
               DCP_StatusString(expected));
        gFailures++;
    }
    DCP_DestroyBitOutput(output);
    DCP_DestroyBitInput(stream);
}

static void testDictionarySupport(void)
{
    static const dcpU8 dictionary[] = "dictionary shared test ";
    static const dcpU8 content[] = "the dictionary content here";
    static const dcpU8 magic[] = {0xFF, 0x44, 0x50, 0x54};
    static const dcpU8 empty[] = {0};
    DCP_SharedDictionaryHint hint;
    DCP_SharedDictionaryHint hintEmpty;
    DCP_SharedDictionaryHint hintWrong;
    DCP_SharedDictionaryHint hintMismatch;
    DCP_SharedDictionaryHint overflowHint;
    DCP_BitOutput *encoded;
    DCP_BitInput *stream;
    DCP_BitOutput *decoded;
    dcpU8 buffer[512];
    dcpU8 modified[512];
    dcpU8 wrongDictionary[sizeof(dictionary)];
    dcpU64 totalLength;
    dcpSize dictLength;
    dcpSize contentLength;
    dcpSize encodedLength = 0;
    dcpSize index;
    DCP_Status status;

    dictLength = sizeof(dictionary) - 1u;
    contentLength = sizeof(content) - 1u;
    CHECK(DCP_SharedDictionaryHintInit(&hint, dictionary, dictLength, contentLength) == DCP_OK);
    CHECK(DCP_SharedDictionaryHintInit(&hintEmpty, dictionary, dictLength, 0u) == DCP_OK);

    CHECK(DCP_DictionaryTotalLength(&hint, &totalLength) == DCP_OK);
    CHECK(totalLength == (dcpU64)dictLength + (dcpU64)contentLength);

    encoded = DCP_NULL;
    stream = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&stream, content, contentLength) == DCP_OK);
    if (encoded != DCP_NULL && stream != DCP_NULL)
    {
        CHECK(DCP_DictionaryEncode(encoded, stream, &hint, dcpTestEncode, magic, sizeof(magic)) ==
              DCP_OK);
        CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
        encodedLength = DCP_BitOutputSize(encoded);
        CHECK(encodedLength == (dcpSize)sizeof(magic) + 32u + dictLength + contentLength);
        CHECK(encodedLength <= (dcpSize)sizeof(buffer));
        if (encodedLength <= (dcpSize)sizeof(buffer))
        {
            memcpy(buffer, DCP_BitOutputData(encoded), encodedLength);
            CHECK(memcmp(buffer, magic, sizeof(magic)) == 0);
            CHECK(memcmp(buffer + sizeof(magic), hint.digest, 32u) == 0);
            CHECK(memcmp(buffer + sizeof(magic) + 32u, dictionary, dictLength) == 0);
            CHECK(memcmp(buffer + sizeof(magic) + 32u + dictLength, content, contentLength) == 0);
        }
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(encoded);
    CHECK(encodedLength <= (dcpSize)sizeof(buffer));

    stream = DCP_NULL;
    decoded = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitInput(&stream, buffer, encodedLength) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    if (stream != DCP_NULL && decoded != DCP_NULL)
    {
        CHECK(DCP_DictionaryDecode(stream, decoded, &hint, dcpTestDecode, magic, sizeof(magic)) ==
              DCP_OK);
        CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(decoded) == contentLength);
        CHECK(DCP_BitOutputSize(decoded) != contentLength ||
              memcmp(DCP_BitOutputData(decoded), content, contentLength) == 0);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(decoded);

    stream = DCP_NULL;
    decoded = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitInput(&stream, buffer, encodedLength) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    if (stream != DCP_NULL && decoded != DCP_NULL)
    {
        CHECK(DCP_DictionaryDecodeAlloc(stream, decoded, &hint, dcpTestDecode, magic, sizeof(magic),
                                        DCP_DefaultAllocator()) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(decoded) == contentLength);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(decoded);

    stream = DCP_NULL;
    decoded = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitInput(&stream, empty, 0) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    if (stream != DCP_NULL && decoded != DCP_NULL)
    {
        CHECK(DCP_DictionaryEncode(decoded, stream, &hintEmpty, dcpTestEncode, magic,
                                   sizeof(magic)) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(decoded) == (dcpSize)sizeof(magic) + 32u + dictLength);
        CHECK(DCP_BitOutputSize(decoded) <= (dcpSize)sizeof(buffer));
        if (DCP_BitOutputSize(decoded) <= (dcpSize)sizeof(buffer))
        {
            memcpy(modified, DCP_BitOutputData(decoded), DCP_BitOutputSize(decoded));
        }
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(decoded);
    stream = DCP_NULL;
    decoded = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitInput(&stream, modified,
                                      (dcpSize)sizeof(magic) + 32u + dictLength) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK);
    if (stream != DCP_NULL && decoded != DCP_NULL)
    {
        CHECK(DCP_DictionaryDecode(stream, decoded, &hintEmpty, dcpTestDecode, magic,
                                   sizeof(magic)) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(decoded) == 0);
    }
    DCP_DestroyBitInput(stream);
    DCP_DestroyBitOutput(decoded);

    CHECK(DCP_DictionaryTotalLength(&hint, &totalLength) == DCP_OK);
    memcpy(modified, buffer, encodedLength);
    modified[0] = (dcpU8)(modified[0] ^ 0x01u);
    checkDictionaryDecode("dict bad magic", modified, encodedLength, &hint, dcpTestDecode, magic,
                          sizeof(magic), DCP_ERROR_MALFORMED_INPUT);
    memcpy(modified, buffer, encodedLength);
    modified[sizeof(magic)] = (dcpU8)(modified[sizeof(magic)] ^ 0x01u);
    checkDictionaryDecode("dict bad digest", modified, encodedLength, &hint, dcpTestDecode, magic,
                          sizeof(magic), DCP_ERROR_MALFORMED_INPUT);

    memcpy(wrongDictionary, dictionary, sizeof(dictionary));
    wrongDictionary[0] = (dcpU8)(wrongDictionary[0] ^ 0x01u);
    CHECK(DCP_SharedDictionaryHintInit(&hintWrong, wrongDictionary, dictLength, contentLength) ==
          DCP_OK);
    checkDictionaryDecode("dict wrong hint", buffer, encodedLength, &hintWrong, dcpTestDecode,
                          magic, sizeof(magic), DCP_ERROR_MALFORMED_INPUT);

    checkDictionaryDecode("dict truncated magic", buffer, 2u, &hint, dcpTestDecode, magic,
                          sizeof(magic), DCP_ERROR_TRUNCATED_INPUT);
    checkDictionaryDecode("dict truncated digest", buffer, sizeof(magic) + 10u, &hint,
                          dcpTestDecode, magic, sizeof(magic), DCP_ERROR_TRUNCATED_INPUT);
    checkDictionaryDecode("dict truncated payload", buffer, encodedLength - 1u, &hint,
                          dcpTestDecode, magic, sizeof(magic), DCP_ERROR_TRUNCATED_INPUT);

    CHECK(DCP_SharedDictionaryHintInit(&hintMismatch, dcpTestDictBytes, sizeof(dcpTestDictBytes),
                                       3u) == DCP_OK);
    checkDictionaryDecode("dict short content", buffer, encodedLength, &hintMismatch,
                          dcpTestPrefixShortDecode, magic, sizeof(magic),
                          DCP_ERROR_MALFORMED_INPUT);
    checkDictionaryDecode("dict wrong prefix", buffer, encodedLength, &hintMismatch,
                          dcpTestWrongPrefixDecode, magic, sizeof(magic),
                          DCP_ERROR_MALFORMED_INPUT);

    memset(&overflowHint, 0, sizeof(overflowHint));
    overflowHint.dictionary = dictionary;
    overflowHint.dictionaryLength = (dcpSize)-1;
    overflowHint.contentLength = 1u;
    CHECK(DCP_DictionaryTotalLength(&overflowHint, &totalLength) == DCP_ERROR_OVERFLOW);
    CHECK(DCP_DictionaryTotalLength(DCP_NULL, &totalLength) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DictionaryTotalLength(&hint, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_DictionaryEncode(DCP_NULL, DCP_NULL, DCP_NULL, DCP_NULL, DCP_NULL, 0) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DictionaryDecode(DCP_NULL, DCP_NULL, DCP_NULL, DCP_NULL, DCP_NULL, 0) ==
          DCP_ERROR_INVALID_ARGUMENT);

    DCP_SharedDictionaryHintDestroy(&hint);
    DCP_SharedDictionaryHintDestroy(&hintEmpty);
    DCP_SharedDictionaryHintDestroy(&hintWrong);
    DCP_SharedDictionaryHintDestroy(&hintMismatch);
    (void)index;
    (void)status;
}

int main(void)
{
    testMorse();
    testVaricode();
    testSmaz();
    testVariableName();
    testPrefix();
    testMatchFinder();
    testDictionarySupport();
    if (gFailures != 0)
    {
        printf("%d failures\n", gFailures);
        return 1;
    }
    printf("all symcodec tests passed\n");
    return 0;
}
