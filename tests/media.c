#include "dcp/dcp.h"
#include "dcp/media/media.h"
#include "internal/dcpmath.h"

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

static double makeSpecialDouble(dcpU64 bits)
{
    double value;

    value = 0.0;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static double makeNaN(void)
{
    return makeSpecialDouble(((dcpU64)0x7FF8UL) << 48);
}

static double makeInfinity(void)
{
    return makeSpecialDouble(((dcpU64)0x7FF0UL) << 48);
}

static float makeNaNf(void)
{
    dcpU32 bits;
    float value;

    bits = 0x7FC00000U;
    value = 0.0f;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static dcpBool almostEqual(double a, double b, double tolerance)
{
    double difference;

    difference = a - b;
    if (difference < 0.0)
    {
        difference = -difference;
    }
    return difference <= tolerance ? DCP_TRUE : DCP_FALSE;
}

static dcpI64 testRound(double value)
{
    dcpI64 truncated;

    truncated = (dcpI64)value;
    if (value >= 0.0)
    {
        if (value - (double)truncated >= 0.5)
        {
            return truncated + 1;
        }
        return truncated;
    }
    if ((double)truncated - value > 0.5)
    {
        return truncated - 1;
    }
    return truncated;
}

static void testAprsBase91(void)
{
    char buffer[16];
    dcpU64 value;
    dcpU64 expectedValues[5];
    dcpU32 index;

    CHECK(DCP_AprsBase91Encode(0, 4, buffer, sizeof(buffer)) == DCP_OK);
    CHECK(strcmp(buffer, "!!!!") == 0);
    CHECK(DCP_AprsBase91Decode(buffer, 4, &value) == DCP_OK);
    CHECK(value == 0);
    expectedValues[0] = 1;
    expectedValues[1] = 90;
    expectedValues[2] = 91;
    expectedValues[3] = 123456;
    expectedValues[4] = 753570;
    for (index = 0; index < 5; index++)
    {
        CHECK(DCP_AprsBase91Encode(expectedValues[index], 4, buffer, sizeof(buffer)) == DCP_OK);
        CHECK(strlen(buffer) == 4);
        CHECK((unsigned char)buffer[0] >= 33 && (unsigned char)buffer[0] <= 123);
        CHECK(DCP_AprsBase91Decode(buffer, 4, &value) == DCP_OK);
        CHECK(value == expectedValues[index]);
    }
    CHECK(DCP_AprsBase91Encode(123456789UL, 9, buffer, sizeof(buffer)) == DCP_OK);
    CHECK(DCP_AprsBase91Decode(buffer, 9, &value) == DCP_OK);
    CHECK(value == 123456789UL);
    CHECK(DCP_AprsBase91Decode("!!!!!", 5, &value) == DCP_OK);
    CHECK(value == 0);
    CHECK(DCP_AprsBase91Encode(0, 0, buffer, sizeof(buffer)) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AprsBase91Encode(0, 11, buffer, sizeof(buffer)) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AprsBase91Encode(91UL * 91UL, 2, buffer, sizeof(buffer)) == DCP_ERROR_OVERFLOW);
    CHECK(DCP_AprsBase91Encode(0, 10, buffer, sizeof(buffer)) == DCP_ERROR_OVERFLOW);
    CHECK(DCP_AprsBase91Encode(0, 4, buffer, 4) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_AprsBase91Encode(0, 4, DCP_NULL, sizeof(buffer)) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AprsBase91Decode(DCP_NULL, 0, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AprsBase91Decode("", 0, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AprsBase91Decode("!!!!!!!!!!!", 11, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AprsBase91Decode("!!!! ", 5, &value) == DCP_ERROR_MALFORMED_INPUT);
    CHECK(DCP_AprsBase91Decode("!!!!", 4, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testFt8Crc(void)
{
    static const dcpU8 messageBytes[10] = {0x00, 0x00, 0x00, 0x20, 0x4D,
                                           0xEF, 0x1A, 0x8A, 0x19, 0x88};
    dcpU8 payload[77];
    dcpU8 message[91];
    dcpU32 crc;
    dcpU32 extracted;
    dcpU32 bit;
    dcpBool valid;
    dcpBool payloadMatches;

    for (bit = 0; bit < 77U; bit++)
    {
        payload[bit] = (dcpU8)(((messageBytes[bit / 8U] >> (7U - (bit % 8U))) & 1U) != 0U ? 1 : 0);
    }
    CHECK(DCP_Ft8CrcCompute(payload, 77, &crc) == DCP_OK);
    CHECK(crc == 0xB2EU);
    CHECK(DCP_Ft8CrcAppend(payload, 77, message, 91) == DCP_OK);
    extracted = 0;
    for (bit = 77U; bit < 91U; bit++)
    {
        extracted = (extracted << 1) | (dcpU32)message[bit];
    }
    CHECK(extracted == 0xB2EU);
    CHECK(DCP_Ft8CrcVerify(message, 91, &valid) == DCP_OK);
    CHECK(valid == DCP_TRUE);
    message[3] = (dcpU8)(message[3] == 0 ? 1 : 0);
    CHECK(DCP_Ft8CrcVerify(message, 91, &valid) == DCP_OK);
    CHECK(valid == DCP_FALSE);

    for (bit = 0; bit < 77U; bit++)
    {
        payload[bit] = (dcpU8)(((bit * 37U) % 5U) == 0U ? 1 : 0);
    }
    CHECK(DCP_Ft8CrcCompute(payload, 77, &crc) == DCP_OK);
    CHECK(crc < (1U << 14));
    CHECK(DCP_Ft8CrcAppend(payload, 77, message, 91) == DCP_OK);
    payloadMatches = DCP_TRUE;
    for (bit = 0; bit < 77U; bit++)
    {
        if (message[bit] != payload[bit])
        {
            payloadMatches = DCP_FALSE;
        }
    }
    CHECK(payloadMatches == DCP_TRUE);
    CHECK(DCP_Ft8CrcVerify(message, 91, &valid) == DCP_OK);
    CHECK(valid == DCP_TRUE);
    message[10] = (dcpU8)(message[10] == 0 ? 1 : 0);
    CHECK(DCP_Ft8CrcVerify(message, 91, &valid) == DCP_OK);
    CHECK(valid == DCP_FALSE);

    CHECK(DCP_Ft8CrcCompute(DCP_NULL, 77, &crc) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Ft8CrcCompute(payload, 76, &crc) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Ft8CrcAppend(payload, 77, message, 90) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_Ft8CrcVerify(DCP_NULL, 91, &valid) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Ft8CrcVerify(message, 90, &valid) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testFt8Ldpc(void)
{
    static const dcpU8 expectedParity[11] = {0x0A, 0xD6, 0xC3, 0x50, 0x87, 0x6A,
                                             0xB6, 0xCF, 0x10, 0x75, 0xE0};
    static const dcpU8 cqParity[11] = {0xA8, 0x24, 0x6F, 0x0F, 0x03, 0xA5,
                                       0xBE, 0x9A, 0x42, 0x94, 0xC0};
    static const dcpU8 cqMessageBytes[10] = {0x00, 0x00, 0x00, 0x20, 0x4D,
                                             0xEF, 0x1A, 0x8A, 0x19, 0x88};
    dcpU8 message[91];
    dcpU8 parity[83];
    dcpU8 packed[11];
    dcpU8 codeword[174];
    dcpU8 payload[77];
    dcpBool valid;
    dcpU32 bit;
    dcpBool ok;

    for (bit = 0; bit < 91U; bit++)
    {
        message[bit] = (dcpU8)(((bit * 37U) % 5U) == 0U ? 1 : 0);
    }
    CHECK(DCP_Ft8LdpcParity(message, 91, parity, 83) == DCP_OK);
    memset(packed, 0, sizeof(packed));
    for (bit = 0; bit < 83U; bit++)
    {
        if (parity[bit] != 0)
        {
            packed[bit / 8U] |= (dcpU8)(0x80U >> (bit % 8U));
        }
    }
    ok = DCP_TRUE;
    for (bit = 0; bit < 11U; bit++)
    {
        if (packed[bit] != expectedParity[bit])
        {
            ok = DCP_FALSE;
        }
    }
    CHECK(ok == DCP_TRUE);
    CHECK(DCP_Ft8LdpcEncode(message, 91, codeword, 174) == DCP_OK);
    for (bit = 0; bit < 91U; bit++)
    {
        CHECK(codeword[bit] == message[bit]);
    }
    for (bit = 0; bit < 83U; bit++)
    {
        CHECK(codeword[91U + bit] == parity[bit]);
    }
    CHECK(DCP_Ft8LdpcVerify(codeword, 174, &valid) == DCP_OK);
    CHECK(valid == DCP_TRUE);
    codeword[173] = (dcpU8)(codeword[173] == 0 ? 1 : 0);
    CHECK(DCP_Ft8LdpcVerify(codeword, 174, &valid) == DCP_OK);
    CHECK(valid == DCP_FALSE);

    for (bit = 0; bit < 91U; bit++)
    {
        message[bit] = 0;
    }
    CHECK(DCP_Ft8LdpcParity(message, 91, parity, 83) == DCP_OK);
    ok = DCP_TRUE;
    for (bit = 0; bit < 83U; bit++)
    {
        if (parity[bit] != 0)
        {
            ok = DCP_FALSE;
        }
    }
    CHECK(ok == DCP_TRUE);
    CHECK(DCP_Ft8LdpcEncode(message, 91, codeword, 174) == DCP_OK);
    CHECK(DCP_Ft8LdpcVerify(codeword, 174, &valid) == DCP_OK);
    CHECK(valid == DCP_TRUE);

    for (bit = 0; bit < 77U; bit++)
    {
        payload[bit] =
            (dcpU8)(((cqMessageBytes[bit / 8U] >> (7U - (bit % 8U))) & 1U) != 0U ? 1 : 0);
    }
    CHECK(DCP_Ft8CrcAppend(payload, 77, message, 91) == DCP_OK);
    CHECK(DCP_Ft8LdpcEncode(message, 91, codeword, 174) == DCP_OK);
    CHECK(DCP_Ft8LdpcVerify(codeword, 174, &valid) == DCP_OK);
    CHECK(valid == DCP_TRUE);
    memset(packed, 0, sizeof(packed));
    for (bit = 0; bit < 83U; bit++)
    {
        if (codeword[91U + bit] != 0)
        {
            packed[bit / 8U] |= (dcpU8)(0x80U >> (bit % 8U));
        }
    }
    ok = DCP_TRUE;
    for (bit = 0; bit < 11U; bit++)
    {
        if (packed[bit] != cqParity[bit])
        {
            ok = DCP_FALSE;
        }
    }
    CHECK(ok == DCP_TRUE);

    for (bit = 0; bit < 77U; bit++)
    {
        payload[bit] = (dcpU8)(((bit * 13U) % 7U) == 0U ? 1 : 0);
    }
    CHECK(DCP_Ft8CrcAppend(payload, 77, message, 91) == DCP_OK);
    CHECK(DCP_Ft8LdpcEncode(message, 91, codeword, 174) == DCP_OK);
    CHECK(DCP_Ft8LdpcVerify(codeword, 174, &valid) == DCP_OK);
    CHECK(valid == DCP_TRUE);
    CHECK(DCP_Ft8CrcVerify(message, 91, &valid) == DCP_OK);
    CHECK(valid == DCP_TRUE);

    CHECK(DCP_Ft8LdpcParity(DCP_NULL, 91, parity, 83) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Ft8LdpcParity(message, 90, parity, 83) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Ft8LdpcParity(message, 91, parity, 82) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_Ft8LdpcEncode(message, 92, codeword, 174) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Ft8LdpcVerify(DCP_NULL, 174, &valid) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_Ft8LdpcVerify(codeword, 173, &valid) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testXorFountain(void)
{
    static const dcpU8 smallData[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    dcpU8 largeData[1500];
    dcpU8 decoded[1500];
    dcpU8 blocks[64];
    dcpU8 present[8];
    dcpU8 mask[8];
    DCP_XorFountainSymbols *symbols;
    DCP_XorFountainDecoder *decoder;
    const DCP_XorFountainSymbol *symbol;
    DCP_XorFountainSymbol localSymbol;
    DCP_XorFountainHint hint;
    DCP_BitOutput *encoded;
    DCP_BitOutput *decodedOutput;
    DCP_BitInput *input;
    dcpSize index;
    dcpSize count;
    dcpBool added;
    dcpSize selectedCount;
    dcpSize symbolCount;
    dcpSize blockCount;
    DCP_Status status;

    CHECK(DCP_XorFountainEncode(smallData, 10, 4, 4, 7, &symbols, DCP_NULL) == DCP_OK);
    CHECK(DCP_XorFountainSymbolsCount(symbols) == 4);
    CHECK(DCP_XorFountainDecoderCreate(&decoder, 3, 4, DCP_NULL) == DCP_OK);
    CHECK(DCP_XorFountainDecoderBlockCount(decoder) == 3);
    CHECK(DCP_XorFountainDecoderBlockSize(decoder) == 4);
    CHECK(DCP_XorFountainDecoderRank(decoder) == 0);
    symbol = DCP_XorFountainSymbolsGet(symbols, 0);
    CHECK(symbol != DCP_NULL);
    CHECK(DCP_XorFountainDecoderAddSymbol(decoder, symbol, &added) == DCP_OK);
    CHECK(added == DCP_TRUE);
    symbol = DCP_XorFountainSymbolsGet(symbols, 1);
    CHECK(DCP_XorFountainDecoderAddSymbol(decoder, symbol, &added) == DCP_OK);
    CHECK(added == DCP_TRUE);
    CHECK(DCP_XorFountainDecoderRank(decoder) == 2);
    CHECK(DCP_XorFountainDecoderDecodePartial(decoder, blocks, sizeof(blocks), present,
                                              sizeof(present)) == DCP_OK);
    CHECK(present[0] != 0);
    CHECK(present[1] != 0);
    CHECK(present[2] == 0);
    CHECK(blocks[0] == 1 && blocks[1] == 2 && blocks[2] == 3 && blocks[3] == 4);
    CHECK(blocks[4] == 5 && blocks[5] == 6 && blocks[6] == 7 && blocks[7] == 8);
    symbol = DCP_XorFountainSymbolsGet(symbols, 2);
    CHECK(DCP_XorFountainDecoderAddSymbol(decoder, symbol, &added) == DCP_OK);
    CHECK(added == DCP_TRUE);
    CHECK(DCP_XorFountainDecoderIsComplete(decoder) == DCP_TRUE);
    CHECK(DCP_XorFountainDecoderDecodeData(decoder, decoded, sizeof(decoded), 10) == DCP_OK);
    CHECK(memcmp(decoded, smallData, 10) == 0);
    CHECK(DCP_XorFountainDecoderAddSymbol(decoder, symbol, &added) == DCP_OK);
    CHECK(added == DCP_FALSE);
    CHECK(DCP_XorFountainDecoderRank(decoder) == 3);
    CHECK(DCP_XorFountainDecoderDecodePartial(decoder, blocks, 8, present, sizeof(present)) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    DCP_XorFountainDecoderDestroy(decoder);
    DCP_XorFountainSymbolsDestroy(symbols);

    for (index = 0; index < 1500U; index++)
    {
        largeData[index] = (dcpU8)((index * 31U + 7U) & 0xFFU);
    }
    CHECK(DCP_XorFountainEncode(largeData, 1000, 64, 80, 12345, &symbols, DCP_NULL) == DCP_OK);
    blockCount = (1000U + 63U) / 64U;
    CHECK(blockCount == 16);
    CHECK(DCP_XorFountainDecoderCreate(&decoder, blockCount, 64, DCP_NULL) == DCP_OK);
    for (index = 0; index < blockCount; index++)
    {
        symbol = DCP_XorFountainSymbolsGet(symbols, index);
        CHECK(DCP_XorFountainDecoderAddSymbol(decoder, symbol, &added) == DCP_OK);
        CHECK(added == DCP_TRUE);
    }
    CHECK(DCP_XorFountainDecoderIsComplete(decoder) == DCP_TRUE);
    CHECK(DCP_XorFountainDecoderDecodeData(decoder, decoded, sizeof(decoded), 1000) == DCP_OK);
    CHECK(memcmp(decoded, largeData, 1000) == 0);
    DCP_XorFountainDecoderDestroy(decoder);

    CHECK(DCP_XorFountainDecoderCreate(&decoder, blockCount, 64, DCP_NULL) == DCP_OK);
    for (index = blockCount; index < 80U; index++)
    {
        symbol = DCP_XorFountainSymbolsGet(symbols, index);
        status = DCP_XorFountainDecoderAddSymbol(decoder, symbol, &added);
        CHECK(status == DCP_OK);
    }
    CHECK(DCP_XorFountainDecoderIsComplete(decoder) == DCP_TRUE);
    CHECK(DCP_XorFountainDecoderDecodeData(decoder, decoded, sizeof(decoded), 1000) == DCP_OK);
    CHECK(memcmp(decoded, largeData, 1000) == 0);
    DCP_XorFountainDecoderDestroy(decoder);
    DCP_XorFountainSymbolsDestroy(symbols);

    CHECK(DCP_XorFountainSubsetForSymbol(3, 1, mask, sizeof(mask), DCP_NULL) == DCP_OK);
    CHECK(mask[0] == 0 && mask[1] == 1 && mask[2] == 0);
    CHECK(DCP_XorFountainSubsetForSymbol(5, 9999, mask, sizeof(mask), DCP_NULL) == DCP_OK);
    selectedCount = 0;
    for (index = 0; index < 5U; index++)
    {
        if (mask[index] != 0)
        {
            selectedCount++;
        }
    }
    CHECK(selectedCount >= 1 && selectedCount <= 5);
    CHECK(DCP_XorFountainSubsetForSymbol(0, 1, mask, sizeof(mask), DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_XorFountainSubsetForSymbol(3, 1, mask, 2, DCP_NULL) == DCP_ERROR_BUFFER_TOO_SMALL);

    for (index = 0; index < 1500U; index++)
    {
        largeData[index] = (dcpU8)((index * 31U + 7U) & 0xFFU);
    }
    CHECK(DCP_XorFountainHintInit(&hint, 64, 1500, 125, 12345) == DCP_OK);
    CHECK(hint.blockCount == 24);
    CHECK(DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, largeData, 1500) == DCP_OK);
    CHECK(DCP_XorFountainStreamEncode(encoded, input, &hint, DCP_NULL) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decodedOutput, DCP_NULL) == DCP_OK);
    CHECK(DCP_XorFountainStreamDecode(input, decodedOutput, &hint, DCP_NULL) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_BitOutputSize(decodedOutput) == 1500);
    CHECK(memcmp(DCP_BitOutputData(decodedOutput), largeData, 1500) == 0);
    DCP_DestroyBitOutput(decodedOutput);

    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(encoded),
                                      DCP_BitOutputSize(encoded)) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&decodedOutput, DCP_NULL) == DCP_OK);
    {
        dcpU8 badMagic[9000];
        dcpU8 badVersion[9000];
        dcpSize size;

        size = DCP_BitOutputSize(encoded);
        memcpy(badMagic, DCP_BitOutputData(encoded), size);
        memcpy(badVersion, DCP_BitOutputData(encoded), size);
        badMagic[0] = 'X';
        badVersion[8] = 2;
        CHECK(DCP_XorFountainStreamDecode(input, decodedOutput, &hint, DCP_NULL) == DCP_OK);
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(decodedOutput);
        CHECK(DCP_CreateByteArrayBitInput(&input, badMagic, size) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitOutput(&decodedOutput, DCP_NULL) == DCP_OK);
        CHECK(DCP_XorFountainStreamDecode(input, decodedOutput, &hint, DCP_NULL) ==
              DCP_ERROR_MALFORMED_INPUT);
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(decodedOutput);
        CHECK(DCP_CreateByteArrayBitInput(&input, badVersion, size) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitOutput(&decodedOutput, DCP_NULL) == DCP_OK);
        CHECK(DCP_XorFountainStreamDecode(input, decodedOutput, &hint, DCP_NULL) ==
              DCP_ERROR_MALFORMED_INPUT);
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(decodedOutput);
    }
    DCP_DestroyBitOutput(encoded);

    CHECK(DCP_XorFountainHintInit(&hint, 0, 1500, 10, 1) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_XorFountainHintInit(&hint, 64, 0, 10, 1) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_XorFountainHintInit(&hint, 64, 1500, 23, 1) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_XorFountainEncode(DCP_NULL, 8, 8, 2, 1, &symbols, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_XorFountainEncode(smallData, 0, 8, 2, 1, &symbols, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_XorFountainEncode(smallData, 10, 0, 2, 1, &symbols, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_XorFountainEncode(smallData, 10, 8, 1, 1, &symbols, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_XorFountainDecoderCreate(&decoder, 0, 4, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_XorFountainDecoderCreate(&decoder, 1, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_XorFountainDecoderCreate(&decoder, 1, 2, DCP_NULL) == DCP_OK);
    CHECK(DCP_XorFountainDecoderDecodeData(decoder, decoded, 2, 2) == DCP_ERROR_MALFORMED_INPUT);
    localSymbol.seed = 0;
    localSymbol.data = smallData;
    localSymbol.length = 2;
    CHECK(DCP_XorFountainDecoderAddSymbol(decoder, &localSymbol, &added) == DCP_OK);
    CHECK(added == DCP_TRUE);
    localSymbol.seed = 5;
    localSymbol.data = smallData + 2;
    CHECK(DCP_XorFountainDecoderAddSymbol(decoder, &localSymbol, &added) ==
          DCP_ERROR_MALFORMED_INPUT);
    CHECK(DCP_XorFountainDecoderDecodeData(decoder, decoded, 2, 3) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_XorFountainDecoderAddSymbol(decoder, DCP_NULL, &added) == DCP_ERROR_INVALID_ARGUMENT);
    localSymbol.length = 1;
    CHECK(DCP_XorFountainDecoderAddSymbol(decoder, &localSymbol, &added) ==
          DCP_ERROR_INVALID_ARGUMENT);
    DCP_XorFountainDecoderDestroy(decoder);
    DCP_XorFountainDecoderDestroy(DCP_NULL);
    DCP_XorFountainSymbolsDestroy(DCP_NULL);
    symbolCount = 0;
    (void)symbolCount;
    (void)count;
}

static void testFilmGrain(void)
{
    DCP_FilmGrainSideChannel *grain;
    DCP_FilmGrainSideChannel *silent;
    dcpU8 first[16];
    dcpU8 second[16];
    dcpU8 silentSamples[4];
    dcpSize index;
    dcpBool same;

    CHECK(DCP_FilmGrainSideChannelCreate(&grain, 100, 64, 42, DCP_NULL) == DCP_OK);
    CHECK(DCP_FilmGrainSideChannelIntensity(grain) == 100);
    CHECK(DCP_FilmGrainSideChannelCorrelation(grain) == 64);
    CHECK(DCP_FilmGrainSideChannelSeed(grain) == 42);
    CHECK(DCP_FilmGrainSideChannelGenerate(grain, first, 16) == DCP_OK);
    CHECK(DCP_FilmGrainSideChannelGenerate(grain, second, 16) == DCP_OK);
    same = DCP_TRUE;
    for (index = 0; index < 16U; index++)
    {
        if (first[index] != second[index])
        {
            same = DCP_FALSE;
        }
    }
    CHECK(same == DCP_TRUE);
    CHECK(DCP_FilmGrainSideChannelGenerate(grain, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_FilmGrainSideChannelGenerate(grain, DCP_NULL, 1) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_FilmGrainSideChannelDestroy(grain);
    CHECK(DCP_FilmGrainSideChannelCreate(&silent, 0, 64, 1, DCP_NULL) == DCP_OK);
    CHECK(DCP_FilmGrainSideChannelGenerate(silent, silentSamples, 4) == DCP_OK);
    for (index = 0; index < 4U; index++)
    {
        CHECK(silentSamples[index] == 128);
    }
    DCP_FilmGrainSideChannelDestroy(silent);
    CHECK(DCP_FilmGrainSideChannelCreate(&grain, -1, 0, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_FilmGrainSideChannelCreate(&grain, 256, 0, 0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_FilmGrainSideChannelCreate(&grain, 0, -1, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_FilmGrainSideChannelCreate(&grain, 0, 256, 0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_FilmGrainSideChannelCreate(DCP_NULL, 0, 0, 0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    DCP_FilmGrainSideChannelDestroy(DCP_NULL);
}

static void testLatentTemporalConditioner(void)
{
    dcpI16 frames[32];
    dcpI16 otherFrames[8];
    dcpI16 expanded[32];
    dcpI16 inter[6];
    dcpI16 intra[6];
    dcpI16 result[6];
    dcpI32 latent[4];
    dcpU8 refreshed[3];
    dcpI16 tieFrames[8];
    dcpI32 tieLatent[1];
    dcpSize frame;
    dcpSize index;

    for (frame = 0; frame < 16U; frame++)
    {
        frames[frame * 2U] = (dcpI16)(frame * 100U);
        frames[frame * 2U + 1U] = (dcpI16)(-(dcpI32)frame * 50);
    }
    CHECK(DCP_LatentTemporalConditionerDownsample8(frames, 32, 2, latent, 4) == DCP_OK);
    CHECK(latent[0] == 350);
    CHECK(latent[1] == -175);
    CHECK(latent[2] == 1150);
    CHECK(latent[3] == -575);
    CHECK(DCP_LatentTemporalConditionerUpsample8(latent, 4, 16, 2, expanded, 32) == DCP_OK);
    for (frame = 0; frame < 16U; frame++)
    {
        CHECK(expanded[frame * 2U] == latent[(frame / 8U) * 2U]);
        CHECK(expanded[frame * 2U + 1U] == latent[(frame / 8U) * 2U + 1U]);
    }
    inter[0] = 1;
    inter[1] = 1;
    inter[2] = 2;
    inter[3] = 2;
    inter[4] = 3;
    inter[5] = 3;
    intra[0] = 9;
    intra[1] = 9;
    intra[2] = 8;
    intra[3] = 8;
    intra[4] = 7;
    intra[5] = 7;
    refreshed[0] = 1;
    refreshed[1] = 0;
    refreshed[2] = 1;
    CHECK(DCP_LatentTemporalConditionerBlendRefresh(inter, intra, 6, 2, refreshed, 3, result, 6) ==
          DCP_OK);
    CHECK(result[0] == 9 && result[1] == 9 && result[2] == 2 && result[3] == 2 && result[4] == 7 &&
          result[5] == 7);
    for (index = 0; index < 8U; index++)
    {
        tieFrames[index] = (dcpI16)(index == 0 ? -4 : 0);
    }
    CHECK(DCP_LatentTemporalConditionerDownsample8(tieFrames, 8, 1, tieLatent, 1) == DCP_OK);
    CHECK(tieLatent[0] == 0);
    tieFrames[0] = -5;
    CHECK(DCP_LatentTemporalConditionerDownsample8(tieFrames, 8, 1, tieLatent, 1) == DCP_OK);
    CHECK(tieLatent[0] == -1);
    tieFrames[0] = -3;
    CHECK(DCP_LatentTemporalConditionerDownsample8(tieFrames, 8, 1, tieLatent, 1) == DCP_OK);
    CHECK(tieLatent[0] == 0);

    CHECK(DCP_LatentTemporalConditionerDownsample8(DCP_NULL, 32, 2, latent, 4) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentTemporalConditionerDownsample8(frames, 3, 2, latent, 4) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentTemporalConditionerDownsample8(frames, 32, 2, latent, 3) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_LatentTemporalConditionerUpsample8(DCP_NULL, 4, 16, 2, expanded, 32) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentTemporalConditionerUpsample8(latent, 3, 16, 2, expanded, 32) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentTemporalConditionerUpsample8(latent, 4, 16, 0, expanded, 32) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentTemporalConditionerUpsample8(latent, 0, 8, 2, expanded, 16) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentTemporalConditionerUpsample8(latent, 0, 0, 2, DCP_NULL, 0) == DCP_OK);
    CHECK(DCP_LatentTemporalConditionerUpsample8(latent, 4, 16, 2, expanded, 31) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_LatentTemporalConditionerBlendRefresh(DCP_NULL, intra, 6, 2, refreshed, 3, result,
                                                    6) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentTemporalConditionerBlendRefresh(inter, DCP_NULL, 6, 2, refreshed, 3, result,
                                                    6) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentTemporalConditionerBlendRefresh(inter, intra, 6, 2, DCP_NULL, 3, result, 6) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentTemporalConditionerBlendRefresh(inter, intra, 6, 2, refreshed, 2, result, 6) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentTemporalConditionerBlendRefresh(inter, intra, 6, 0, refreshed, 3, result, 6) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentTemporalConditionerBlendRefresh(inter, intra, 6, 2, refreshed, 3, result, 5) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    (void)otherFrames;
}

static void testLatentEntropy(void)
{
    DCP_LatentHyperprior hyperprior;
    DCP_LatentHyperprior readHyperprior;
    DCP_LaplaceLatentEntropyModel *laplace;
    DCP_LatentEntropyModel custom;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpI32 alphabet;
    double probability;

    CHECK(DCP_LatentHyperpriorInit(&hyperprior, 2.0) == DCP_OK);
    CHECK(DCP_LatentHyperpriorScale(&hyperprior) == 2.0);
    CHECK(DCP_LatentHyperpriorInit(&hyperprior, 0.0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentHyperpriorInit(&hyperprior, -1.0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentHyperpriorInit(&hyperprior, makeNaN()) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentHyperpriorInit(&hyperprior, makeInfinity()) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentHyperpriorInit(&hyperprior, 2.0) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_LatentHyperpriorWrite(&hyperprior, output) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_LatentHyperpriorRead(input, &readHyperprior) == DCP_OK);
    CHECK(readHyperprior.scale == 2.0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    {
        dcpU8 empty = 0;

        CHECK(DCP_CreateByteArrayBitInput(&input, &empty, 0) == DCP_OK);
        CHECK(DCP_LatentHyperpriorRead(input, &readHyperprior) == DCP_ERROR_TRUNCATED_INPUT);
        DCP_DestroyBitInput(input);
    }

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    {
        DCP_Decimal decimal;
        DCP_Status status;

        status = DCP_DecimalInitFromDouble(&decimal, -1.0);
        CHECK(status == DCP_OK);
        CHECK(DCP_DecimalWrite(output, &decimal) == DCP_OK);
    }
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_LatentHyperpriorRead(input, &readHyperprior) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_LaplaceLatentEntropyModelCreate(&laplace, 32, 1.5, DCP_NULL) == DCP_OK);
    CHECK(DCP_LaplaceLatentEntropyModelAlphabetSize(laplace) == 32);
    CHECK(almostEqual(DCP_LaplaceLatentEntropyModelProbability(laplace, 0), 1.0, 1.0e-9));
    CHECK(almostEqual(DCP_LaplaceLatentEntropyModelProbability(laplace, 1), 0.513417119032592,
                      1.0e-9));
    CHECK(almostEqual(DCP_LaplaceLatentEntropyModelProbability(laplace, 2), 0.2635971381157268,
                      1.0e-9));
    CHECK(almostEqual(DCP_LaplaceLatentEntropyModelProbability(laplace, 10), 0.00127263380133981,
                      1.0e-12));
    CHECK(DCP_LaplaceLatentEntropyModelProbability(laplace, -1) == 0.0);
    CHECK(DCP_LaplaceLatentEntropyModelProbability(laplace, 32) == 0.0);
    CHECK(DCP_LatentEntropyModelGetAlphabetSize(
              DCP_LaplaceLatentEntropyModelConstInterface(laplace), &alphabet) == DCP_OK);
    CHECK(alphabet == 32);
    CHECK(DCP_LatentEntropyModelGetProbability(DCP_LaplaceLatentEntropyModelConstInterface(laplace),
                                               3, &probability) == DCP_OK);
    CHECK(almostEqual(probability, 0.1353352832366127, 1.0e-9));
    CHECK(DCP_LatentHyperpriorInit(&hyperprior, 1.5) == DCP_OK);
    DCP_LaplaceLatentEntropyModelDestroy(laplace);
    CHECK(DCP_LaplaceLatentEntropyModelCreateFromHyperprior(&laplace, 32, &hyperprior, DCP_NULL) ==
          DCP_OK);
    CHECK(almostEqual(DCP_LaplaceLatentEntropyModelProbability(laplace, 1), 0.513417119032592,
                      1.0e-9));
    DCP_LaplaceLatentEntropyModelDestroy(laplace);
    CHECK(DCP_LaplaceLatentEntropyModelCreate(&laplace, 0, 1.0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LaplaceLatentEntropyModelCreate(&laplace, 32, 0.0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LaplaceLatentEntropyModelCreate(&laplace, 32, makeNaN(), DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LaplaceLatentEntropyModelCreate(&laplace, 32, makeInfinity(), DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LaplaceLatentEntropyModelCreateFromHyperprior(&laplace, 32, DCP_NULL, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    DCP_LaplaceLatentEntropyModelDestroy(DCP_NULL);
    custom.alphabetSize = DCP_NULL;
    custom.probability = DCP_NULL;
    CHECK(DCP_LatentEntropyModelGetAlphabetSize(&custom, &alphabet) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentEntropyModelGetProbability(&custom, 0, &probability) ==
          DCP_ERROR_INVALID_ARGUMENT);
}

static void testLatentResidualCodec(void)
{
    double predictions[8];
    double latents[8];
    double decoded[8];
    double predictedPlug[4];
    double latentPlug[4];
    double decodedPlug[4];
    double reconstructed[8];
    double smallLatent[5];
    double smallPrediction[5];
    dcpI32 residuals[8];
    dcpI32 smallResiduals[5];
    dcpI32 directResiduals[6];
    dcpI32 directRead[8];
    DCP_LatentHyperprior hyperprior;
    DCP_LaplaceLatentEntropyModel *laplace;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize index;
    dcpSize countRead;
    DCP_Status status;

    predictions[0] = 0.0;
    predictions[1] = 0.5;
    predictions[2] = -1.0;
    predictions[3] = 2.0;
    predictions[4] = 2.0;
    predictions[5] = -0.25;
    predictions[6] = 4.0;
    predictions[7] = 4.0;
    latents[0] = 0.05;
    latents[1] = 0.95;
    latents[2] = -1.02;
    latents[3] = 1.0;
    latents[4] = 3.2;
    latents[5] = -0.4;
    latents[6] = 4.0;
    latents[7] = 4.48;
    CHECK(DCP_LatentHyperpriorInit(&hyperprior, 2.0) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_LatentResidualCodecWriteWithHyperprior(output, latents, predictions, 8, 0.1,
                                                     &hyperprior, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_BitOutputSize(output) > 0);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_LatentResidualCodecReadWithHyperprior(input, predictions, 8, decoded, DCP_NULL) ==
          DCP_OK);
    for (index = 0; index < 8U; index++)
    {
        CHECK(almostEqual(latents[index], decoded[index], 0.05 + 1.0e-9));
    }
    DCP_DestroyBitInput(input);

    CHECK(DCP_LatentResidualCodecQuantizeResiduals(latents, predictions, 8, 0.1, residuals) ==
          DCP_OK);
    CHECK(DCP_LatentResidualCodecReconstruct(residuals, predictions, 8, 0.1, reconstructed) ==
          DCP_OK);
    for (index = 0; index < 8U; index++)
    {
        CHECK(almostEqual(latents[index], reconstructed[index], 0.05 + 1.0e-9));
    }

    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_LatentResidualCodecReadWithHyperprior(input, predictions, 7, decoded, DCP_NULL) ==
          DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    {
        dcpU8 truncated[3];
        dcpSize size;

        size = DCP_BitOutputSize(output);
        memcpy(truncated, DCP_BitOutputData(output), 3U < size ? 3U : size);
        CHECK(DCP_CreateByteArrayBitInput(&input, truncated, 3) == DCP_OK);
        status =
            DCP_LatentResidualCodecReadWithHyperprior(input, predictions, 8, decoded, DCP_NULL);
        CHECK(status == DCP_ERROR_TRUNCATED_INPUT || status == DCP_ERROR_MALFORMED_INPUT);
        DCP_DestroyBitInput(input);
    }
    DCP_DestroyBitOutput(output);

    predictedPlug[0] = 0.0;
    predictedPlug[1] = 1.0;
    predictedPlug[2] = -2.0;
    predictedPlug[3] = 0.5;
    latentPlug[0] = 0.12;
    latentPlug[1] = 0.88;
    latentPlug[2] = -2.33;
    latentPlug[3] = 0.49;
    CHECK(DCP_LaplaceLatentEntropyModelCreate(&laplace, 32, 1.5, DCP_NULL) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_LatentResidualCodecWriteWithModel(
              output, latentPlug, predictedPlug, 4, 0.1,
              DCP_LaplaceLatentEntropyModelConstInterface(laplace), DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_LatentResidualCodecReadWithModel(input, predictedPlug, 4,
                                               DCP_LaplaceLatentEntropyModelConstInterface(laplace),
                                               decodedPlug, DCP_NULL) == DCP_OK);
    for (index = 0; index < 4U; index++)
    {
        CHECK(almostEqual(latentPlug[index], decodedPlug[index], 0.05 + 1.0e-9));
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_LatentResidualCodecWriteResiduals(
              output, residuals, 8, DCP_LaplaceLatentEntropyModelConstInterface(laplace),
              DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_LatentResidualCodecReadResiduals(input,
                                               DCP_LaplaceLatentEntropyModelConstInterface(laplace),
                                               directRead, 8, &countRead, DCP_NULL) == DCP_OK);
    CHECK(countRead == 8);
    for (index = 0; index < 8U; index++)
    {
        CHECK(directRead[index] == residuals[index]);
    }
    DCP_DestroyBitInput(input);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_LatentResidualCodecReadResiduals(
              input, DCP_LaplaceLatentEntropyModelConstInterface(laplace), directRead, 7,
              &countRead, DCP_NULL) == DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(countRead == 8);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    DCP_LaplaceLatentEntropyModelDestroy(laplace);
    CHECK(DCP_LaplaceLatentEntropyModelCreate(&laplace, 64, 2.0, DCP_NULL) == DCP_OK);
    directResiduals[0] = -5;
    directResiduals[1] = 0;
    directResiduals[2] = 5;
    directResiduals[3] = 31;
    directResiduals[4] = -31;
    directResiduals[5] = 30;
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_LatentResidualCodecWriteResiduals(
              output, directResiduals, 6, DCP_LaplaceLatentEntropyModelConstInterface(laplace),
              DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_LatentResidualCodecReadResiduals(input,
                                               DCP_LaplaceLatentEntropyModelConstInterface(laplace),
                                               directRead, 8, &countRead, DCP_NULL) == DCP_OK);
    CHECK(countRead == 6);
    for (index = 0; index < 6U; index++)
    {
        CHECK(directRead[index] == directResiduals[index]);
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    directResiduals[5] = 100;
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_LatentResidualCodecWriteResiduals(
              output, directResiduals, 6, DCP_LaplaceLatentEntropyModelConstInterface(laplace),
              DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(output);
    DCP_LaplaceLatentEntropyModelDestroy(laplace);

    smallPrediction[0] = 0.0;
    smallPrediction[1] = 0.0;
    smallPrediction[2] = 0.0;
    smallPrediction[3] = 0.0;
    smallPrediction[4] = 0.0;
    smallLatent[0] = 0.5;
    smallLatent[1] = -0.5;
    smallLatent[2] = 1.5;
    smallLatent[3] = -1.5;
    smallLatent[4] = -2.5;
    CHECK(DCP_LatentResidualCodecQuantizeResiduals(smallLatent, smallPrediction, 5, 1.0,
                                                   smallResiduals) == DCP_OK);
    CHECK(smallResiduals[0] == 1);
    CHECK(smallResiduals[1] == 0);
    CHECK(smallResiduals[2] == 2);
    CHECK(smallResiduals[3] == -1);
    CHECK(smallResiduals[4] == -2);
    smallLatent[0] = 3000000000.0;
    CHECK(DCP_LatentResidualCodecQuantizeResiduals(smallLatent, smallPrediction, 5, 1.0,
                                                   smallResiduals) == DCP_ERROR_OVERFLOW);
    smallLatent[0] = makeNaN();
    CHECK(DCP_LatentResidualCodecQuantizeResiduals(smallLatent, smallPrediction, 5, 1.0,
                                                   smallResiduals) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentResidualCodecQuantizeResiduals(latents, predictions, 8, 0.0, residuals) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentResidualCodecQuantizeResiduals(latents, predictions, 8, -1.0, residuals) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentResidualCodecQuantizeResiduals(latents, predictions, 8, makeNaN(), residuals) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentResidualCodecQuantizeResiduals(DCP_NULL, predictions, 8, 0.1, residuals) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentResidualCodecReconstruct(DCP_NULL, predictions, 8, 0.1, reconstructed) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentResidualCodecReconstruct(residuals, predictions, 8, 0.0, reconstructed) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CreateByteArrayBitInput(&input, (const dcpU8 *)"", 0) == DCP_OK);
    CHECK(DCP_LatentResidualCodecReadWithHyperprior(input, predictions, 8, decoded, DCP_NULL) ==
          DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
    CHECK(DCP_LatentResidualCodecReadWithHyperprior(DCP_NULL, predictions, 8, decoded, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_LatentResidualCodecWriteWithHyperprior(DCP_NULL, latents, predictions, 8, 0.1,
                                                     &hyperprior,
                                                     DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testFactorizedRvq(void)
{
    float stage0[4];
    float stage1[4];
    DCP_FactorizedRvqCodebook codebooks[2];
    float vector[2];
    float normalized[2];
    float reconstruction[2];
    float reconstructed[2];
    dcpI32 indices[2];
    float exactVector[2];
    float exactReconstruction[2];
    dcpI32 exactIndices[2];
    float badVector[1];
    float mismatchEntry[1];

    stage0[0] = 1.0f;
    stage0[1] = 0.0f;
    stage0[2] = 0.0f;
    stage0[3] = 1.0f;
    stage1[0] = 0.5f;
    stage1[1] = 0.5f;
    stage1[2] = -0.5f;
    stage1[3] = 0.5f;
    codebooks[0].values = stage0;
    codebooks[0].entryCount = 2;
    codebooks[0].dimension = 2;
    codebooks[1].values = stage1;
    codebooks[1].entryCount = 2;
    codebooks[1].dimension = 2;
    vector[0] = 1.25f;
    vector[1] = 0.75f;
    CHECK(DCP_FactorizedRvqQuantize(vector, 2, codebooks, 2, indices, reconstruction, DCP_NULL) ==
          DCP_OK);
    CHECK(indices[0] == 0 && indices[1] == 0);
    CHECK(almostEqual(reconstruction[0], 1.5, 1.0e-6));
    CHECK(almostEqual(reconstruction[1], 0.5, 1.0e-6));
    CHECK(DCP_FactorizedRvqReconstruct(indices, 2, codebooks, 2, reconstructed, 2) == DCP_OK);
    CHECK(almostEqual(reconstructed[0], reconstruction[0], 0.0));
    CHECK(almostEqual(reconstructed[1], reconstruction[1], 0.0));
    exactVector[0] = 1.0f;
    exactVector[1] = 0.0f;
    CHECK(DCP_FactorizedRvqQuantize(exactVector, 2, codebooks, 2, exactIndices, exactReconstruction,
                                    DCP_NULL) == DCP_OK);
    CHECK(exactIndices[0] == 0);
    CHECK(exactIndices[1] == DCP_FACTORIZED_RVQ_SKIP);
    CHECK(almostEqual(exactReconstruction[0], 1.0, 1.0e-6));
    CHECK(almostEqual(exactReconstruction[1], 0.0, 1.0e-6));
    CHECK(DCP_FactorizedRvqReconstruct(exactIndices, 2, codebooks, 2, reconstructed, 2) == DCP_OK);
    CHECK(almostEqual(reconstructed[0], 1.0, 1.0e-6));
    CHECK(almostEqual(reconstructed[1], 0.0, 1.0e-6));
    vector[0] = 3.0f;
    vector[1] = 4.0f;
    CHECK(DCP_FactorizedRvqNormalize(vector, 2, normalized) == DCP_OK);
    CHECK(almostEqual(normalized[0], 0.6, 1.0e-6));
    CHECK(almostEqual(normalized[1], 0.8, 1.0e-6));

    vector[0] = 0.0f;
    vector[1] = 0.0f;
    CHECK(DCP_FactorizedRvqNormalize(vector, 2, normalized) == DCP_ERROR_INVALID_ARGUMENT);
    badVector[0] = makeNaNf();
    CHECK(DCP_FactorizedRvqNormalize(badVector, 1, normalized) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_FactorizedRvqNormalize(DCP_NULL, 2, normalized) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_FactorizedRvqQuantize(DCP_NULL, 2, codebooks, 2, indices, reconstruction, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_FactorizedRvqQuantize(exactVector, 0, codebooks, 2, indices, reconstruction,
                                    DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_FactorizedRvqQuantize(exactVector, 2, DCP_NULL, 2, indices, reconstruction,
                                    DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_FactorizedRvqQuantize(exactVector, 2, codebooks, 0, indices, reconstruction,
                                    DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    mismatchEntry[0] = 1.0f;
    codebooks[0].values = mismatchEntry;
    codebooks[0].entryCount = 1;
    codebooks[0].dimension = 1;
    CHECK(DCP_FactorizedRvqQuantize(exactVector, 2, codebooks, 2, indices, reconstruction,
                                    DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    codebooks[0].values = stage0;
    codebooks[0].entryCount = 2;
    codebooks[0].dimension = 2;
    stage0[0] = makeNaNf();
    CHECK(DCP_FactorizedRvqQuantize(exactVector, 2, codebooks, 2, indices, reconstruction,
                                    DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    stage0[0] = 1.0f;
    CHECK(DCP_FactorizedRvqReconstruct(DCP_NULL, 2, codebooks, 2, reconstructed, 2) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_FactorizedRvqReconstruct(indices, 1, codebooks, 2, reconstructed, 2) ==
          DCP_ERROR_INVALID_ARGUMENT);
    indices[0] = 2;
    indices[1] = 0;
    CHECK(DCP_FactorizedRvqReconstruct(indices, 2, codebooks, 2, reconstructed, 2) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_FactorizedRvqReconstruct(indices, 2, codebooks, 2, reconstructed, 1) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
}

static void testSemanticAudioRvq(void)
{
    float semanticValues[4];
    float scale0Stage0[2];
    float scale1Stage0[2];
    DCP_SemanticAudioRvqCodebook semantic;
    DCP_FactorizedRvqCodebook scale0Stages[1];
    DCP_FactorizedRvqCodebook scale1Stages[1];
    DCP_SemanticAudioRvqScale scales[2];
    float vector[2];
    float prefixes[6];
    float reconstructed[2];
    float exactVector[2];
    dcpSize prefixCount;
    DCP_SemanticAudioRvqFrame *frame;
    DCP_SemanticAudioRvqFrame *readFrame;
    DCP_SemanticAudioRvqFrame *customFrame;
    DCP_SemanticAudioRvqFrame *emptyFrame;
    DCP_ProgressiveHint semanticOnly;
    DCP_ProgressiveHint firstScale;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpI32 token;
    dcpI32 badTokens[1];
    const dcpI32 *tokenLists[1];
    dcpSize tokenCounts[1];
    dcpBool allowed;
    dcpI64 remaining;

    semanticValues[0] = 1.0f;
    semanticValues[1] = 0.0f;
    semanticValues[2] = 0.0f;
    semanticValues[3] = 1.0f;
    semantic.values = semanticValues;
    semantic.entryCount = 2;
    semantic.dimension = 2;
    scale0Stage0[0] = 0.5f;
    scale0Stage0[1] = 0.5f;
    scale1Stage0[0] = 0.25f;
    scale1Stage0[1] = 0.25f;
    scale0Stages[0].values = scale0Stage0;
    scale0Stages[0].entryCount = 1;
    scale0Stages[0].dimension = 2;
    scale1Stages[0].values = scale1Stage0;
    scale1Stages[0].entryCount = 1;
    scale1Stages[0].dimension = 2;
    scales[0].stages = scale0Stages;
    scales[0].stageCount = 1;
    scales[1].stages = scale1Stages;
    scales[1].stageCount = 1;
    vector[0] = 1.75f;
    vector[1] = 0.75f;

    CHECK(DCP_SemanticAudioRvqQuantizeFrame(vector, 2, &semantic, scales, 2, &frame, DCP_NULL) ==
          DCP_OK);
    CHECK(DCP_SemanticAudioRvqFrameDimension(frame) == 2);
    CHECK(DCP_SemanticAudioRvqFrameSemanticIndex(frame) == 0);
    CHECK(DCP_SemanticAudioRvqFrameScaleCount(frame) == 2);
    CHECK(DCP_SemanticAudioRvqFrameStageCount(frame, 0) == 1);
    CHECK(DCP_SemanticAudioRvqFrameStageCount(frame, 1) == 1);
    CHECK(DCP_SemanticAudioRvqFrameGetToken(frame, 0, 0, &token) == DCP_OK && token == 0);
    CHECK(DCP_SemanticAudioRvqFrameGetToken(frame, 1, 0, &token) == DCP_OK && token == 0);
    CHECK(DCP_SemanticAudioRvqProgressiveReconstruction(frame, &semantic, scales, 2, prefixes, 6,
                                                        &prefixCount, DCP_NULL) == DCP_OK);
    CHECK(prefixCount == 3);
    CHECK(almostEqual(prefixes[0], 1.0, 1.0e-6));
    CHECK(almostEqual(prefixes[1], 0.0, 1.0e-6));
    CHECK(almostEqual(prefixes[2], 1.5, 1.0e-6));
    CHECK(almostEqual(prefixes[3], 0.5, 1.0e-6));
    CHECK(almostEqual(prefixes[4], 1.75, 1.0e-6));
    CHECK(almostEqual(prefixes[5], 0.75, 1.0e-6));
    CHECK(DCP_SemanticAudioRvqReconstruct(frame, &semantic, scales, 2, reconstructed, 2,
                                          DCP_NULL) == DCP_OK);
    CHECK(almostEqual(reconstructed[0], 1.75, 1.0e-6));
    CHECK(almostEqual(reconstructed[1], 0.75, 1.0e-6));

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_SemanticAudioRvqWriteFrame(output, frame) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_SemanticAudioRvqReadFrame(input, &readFrame, DCP_NULL) == DCP_OK);
    CHECK(DCP_SemanticAudioRvqFrameDimension(readFrame) == 2);
    CHECK(DCP_SemanticAudioRvqFrameSemanticIndex(readFrame) == 0);
    CHECK(DCP_SemanticAudioRvqFrameScaleCount(readFrame) == 2);
    CHECK(DCP_SemanticAudioRvqFrameGetToken(readFrame, 0, 0, &token) == DCP_OK && token == 0);
    CHECK(DCP_SemanticAudioRvqFrameGetToken(readFrame, 1, 0, &token) == DCP_OK && token == 0);
    CHECK(DCP_SemanticAudioRvqReconstruct(readFrame, &semantic, scales, 2, reconstructed, 2,
                                          DCP_NULL) == DCP_OK);
    CHECK(almostEqual(reconstructed[0], 1.75, 1.0e-6));
    CHECK(almostEqual(reconstructed[1], 0.75, 1.0e-6));
    DCP_DestroyBitInput(input);
    DCP_SemanticAudioRvqFrameDestroy(readFrame);

    exactVector[0] = 1.0f;
    exactVector[1] = 0.0f;
    CHECK(DCP_SemanticAudioRvqQuantizeFrame(exactVector, 2, &semantic, scales, 2, &customFrame,
                                            DCP_NULL) == DCP_OK);
    CHECK(DCP_SemanticAudioRvqFrameGetToken(customFrame, 0, 0, &token) == DCP_OK &&
          token == DCP_FACTORIZED_RVQ_SKIP);
    CHECK(DCP_SemanticAudioRvqFrameGetToken(customFrame, 1, 0, &token) == DCP_OK &&
          token == DCP_FACTORIZED_RVQ_SKIP);
    CHECK(DCP_SemanticAudioRvqReconstruct(customFrame, &semantic, scales, 2, reconstructed, 2,
                                          DCP_NULL) == DCP_OK);
    CHECK(almostEqual(reconstructed[0], 1.0, 1.0e-6));
    CHECK(almostEqual(reconstructed[1], 0.0, 1.0e-6));
    DCP_DestroyBitOutput(output);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_SemanticAudioRvqWriteFrame(output, customFrame) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_SemanticAudioRvqReadFrame(input, &readFrame, DCP_NULL) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_SemanticAudioRvqFrameGetToken(readFrame, 0, 0, &token) == DCP_OK &&
          token == DCP_FACTORIZED_RVQ_SKIP);
    CHECK(DCP_SemanticAudioRvqFrameGetToken(readFrame, 1, 0, &token) == DCP_OK &&
          token == DCP_FACTORIZED_RVQ_SKIP);
    DCP_DestroyBitOutput(output);
    DCP_SemanticAudioRvqFrameDestroy(readFrame);
    DCP_SemanticAudioRvqFrameDestroy(customFrame);

    CHECK(DCP_ProgressiveHintInit(&semanticOnly, 2, -1, 0) == DCP_OK);
    CHECK(DCP_ProgressiveHintInit(&firstScale, 2, -1, 1) == DCP_OK);
    CHECK(DCP_ProgressiveHintHasMaxQualityLayer(&semanticOnly) == DCP_TRUE);
    CHECK(DCP_ProgressiveHintHasMaxBitsToRead(&semanticOnly) == DCP_FALSE);
    CHECK(DCP_SemanticAudioRvqProgressiveReconstructionWithHint(frame, &semantic, scales, 2,
                                                                &semanticOnly, prefixes, 6,
                                                                &prefixCount, DCP_NULL) == DCP_OK);
    CHECK(prefixCount == 1);
    CHECK(almostEqual(prefixes[0], 1.0, 1.0e-6));
    CHECK(almostEqual(prefixes[1], 0.0, 1.0e-6));
    CHECK(DCP_SemanticAudioRvqReconstructWithHint(frame, &semantic, scales, 2, &semanticOnly,
                                                  reconstructed, 2, DCP_NULL) == DCP_OK);
    CHECK(almostEqual(reconstructed[0], 1.0, 0.0));
    CHECK(almostEqual(reconstructed[1], 0.0, 0.0));
    CHECK(DCP_SemanticAudioRvqProgressiveReconstructionWithHint(frame, &semantic, scales, 2,
                                                                &firstScale, prefixes, 6,
                                                                &prefixCount, DCP_NULL) == DCP_OK);
    CHECK(prefixCount == 2);
    CHECK(almostEqual(prefixes[2], 1.5, 1.0e-6));
    CHECK(almostEqual(prefixes[3], 0.5, 1.0e-6));
    CHECK(DCP_SemanticAudioRvqReconstructWithHint(frame, &semantic, scales, 2, &firstScale,
                                                  reconstructed, 2, DCP_NULL) == DCP_OK);
    CHECK(almostEqual(reconstructed[0], 1.5, 0.0));
    CHECK(almostEqual(reconstructed[1], 0.5, 0.0));

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_SemanticAudioRvqWriteFrame(output, frame) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_SemanticAudioRvqReadFrameWithHint(input, &firstScale, &readFrame, DCP_NULL) ==
          DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_SemanticAudioRvqFrameScaleCount(readFrame) == 1);
    CHECK(DCP_SemanticAudioRvqFrameGetToken(readFrame, 0, 0, &token) == DCP_OK && token == 0);
    CHECK(DCP_SemanticAudioRvqReconstructWithHint(readFrame, &semantic, scales, 2, &firstScale,
                                                  reconstructed, 2, DCP_NULL) == DCP_OK);
    CHECK(almostEqual(reconstructed[0], 1.5, 0.0));
    CHECK(almostEqual(reconstructed[1], 0.5, 0.0));
    DCP_SemanticAudioRvqFrameDestroy(readFrame);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_SemanticAudioRvqWriteFrameWithHint(output, frame, &firstScale) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_SemanticAudioRvqReadFrame(input, &readFrame, DCP_NULL) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_SemanticAudioRvqFrameScaleCount(readFrame) == 1);
    CHECK(DCP_SemanticAudioRvqReconstruct(readFrame, &semantic, scales, 2, reconstructed, 2,
                                          DCP_NULL) == DCP_OK);
    CHECK(almostEqual(reconstructed[0], 1.5, 0.0));
    CHECK(almostEqual(reconstructed[1], 0.5, 0.0));
    DCP_SemanticAudioRvqFrameDestroy(readFrame);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_SemanticAudioRvqReadFrameWithHint(input, &semanticOnly, &readFrame, DCP_NULL) ==
          DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_SemanticAudioRvqFrameScaleCount(readFrame) == 0);
    CHECK(DCP_SemanticAudioRvqReconstruct(readFrame, &semantic, scales, 2, reconstructed, 2,
                                          DCP_NULL) == DCP_OK);
    CHECK(almostEqual(reconstructed[0], 1.0, 0.0));
    CHECK(almostEqual(reconstructed[1], 0.0, 0.0));
    DCP_SemanticAudioRvqFrameDestroy(readFrame);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_SemanticAudioRvqWriteFrameWithHint(output, frame, &semanticOnly) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_SemanticAudioRvqReadFrame(input, &readFrame, DCP_NULL) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(DCP_SemanticAudioRvqFrameScaleCount(readFrame) == 0);
    CHECK(DCP_SemanticAudioRvqReconstruct(readFrame, &semantic, scales, 2, reconstructed, 2,
                                          DCP_NULL) == DCP_OK);
    CHECK(almostEqual(reconstructed[0], 1.0, 0.0));
    CHECK(almostEqual(reconstructed[1], 0.0, 0.0));
    DCP_SemanticAudioRvqFrameDestroy(readFrame);
    DCP_DestroyBitOutput(output);
    DCP_SemanticAudioRvqFrameDestroy(frame);

    CHECK(DCP_SemanticAudioRvqFrameCreate(&emptyFrame, 2, 0, DCP_NULL, DCP_NULL, 0, DCP_NULL) ==
          DCP_OK);
    CHECK(DCP_SemanticAudioRvqFrameScaleCount(emptyFrame) == 0);
    CHECK(DCP_SemanticAudioRvqReconstruct(emptyFrame, &semantic, scales, 2, reconstructed, 2,
                                          DCP_NULL) == DCP_OK);
    CHECK(almostEqual(reconstructed[0], 1.0, 0.0));
    CHECK(almostEqual(reconstructed[1], 0.0, 0.0));
    DCP_SemanticAudioRvqFrameDestroy(emptyFrame);

    CHECK(DCP_SemanticAudioRvqQuantizeFrame(DCP_NULL, 2, &semantic, scales, 2, &frame, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SemanticAudioRvqQuantizeFrame(vector, 0, &semantic, scales, 2, &frame, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    vector[0] = makeNaNf();
    CHECK(DCP_SemanticAudioRvqQuantizeFrame(vector, 2, &semantic, scales, 2, &frame, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    vector[0] = 1.75f;
    CHECK(DCP_SemanticAudioRvqQuantizeFrame(vector, 2, DCP_NULL, scales, 2, &frame, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    {
        DCP_SemanticAudioRvqCodebook badSemantic;

        badSemantic = semantic;
        badSemantic.entryCount = 0;
        CHECK(DCP_SemanticAudioRvqQuantizeFrame(vector, 2, &badSemantic, scales, 2, &frame,
                                                DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
        badSemantic = semantic;
        badSemantic.dimension = 3;
        CHECK(DCP_SemanticAudioRvqQuantizeFrame(vector, 2, &badSemantic, scales, 2, &frame,
                                                DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    }
    CHECK(DCP_SemanticAudioRvqQuantizeFrame(vector, 2, &semantic, DCP_NULL, 2, &frame, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    {
        DCP_SemanticAudioRvqScale badScales[1];

        badScales[0].stages = DCP_NULL;
        badScales[0].stageCount = 1;
        CHECK(DCP_SemanticAudioRvqQuantizeFrame(vector, 2, &semantic, badScales, 1, &frame,
                                                DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
        badScales[0].stages = scale0Stages;
        badScales[0].stageCount = 0;
        CHECK(DCP_SemanticAudioRvqQuantizeFrame(vector, 2, &semantic, badScales, 1, &frame,
                                                DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    }
    CHECK(DCP_SemanticAudioRvqFrameCreate(&customFrame, 0, 0, DCP_NULL, DCP_NULL, 0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SemanticAudioRvqFrameCreate(&customFrame, 2, -1, DCP_NULL, DCP_NULL, 0, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    tokenLists[0] = DCP_NULL;
    tokenCounts[0] = 0;
    CHECK(DCP_SemanticAudioRvqFrameCreate(&customFrame, 2, 0, tokenLists, tokenCounts, 1,
                                          DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    badTokens[0] = 65535;
    tokenLists[0] = badTokens;
    tokenCounts[0] = 1;
    CHECK(DCP_SemanticAudioRvqFrameCreate(&customFrame, 2, 0, tokenLists, tokenCounts, 1,
                                          DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    badTokens[0] = -2;
    CHECK(DCP_SemanticAudioRvqFrameCreate(&customFrame, 2, 0, tokenLists, tokenCounts, 1,
                                          DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SemanticAudioRvqWriteFrame(DCP_NULL, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SemanticAudioRvqReadFrame(DCP_NULL, &customFrame, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ProgressiveHintInit(&semanticOnly, -1, -1, -1) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ProgressiveHintAllowsQualityLayer(&semanticOnly, -1, &allowed) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ProgressiveHintBitLimitReached(&semanticOnly, -1, &allowed) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ProgressiveHintRemainingBits(&semanticOnly, -1, &remaining) ==
          DCP_ERROR_INVALID_ARGUMENT);
    {
        dcpBool reached;

        CHECK(DCP_ProgressiveHintInit(&semanticOnly, 0, 4, -1) == DCP_OK);
        CHECK(DCP_ProgressiveHintBitLimitReached(&semanticOnly, 4, &reached) == DCP_OK);
        CHECK(reached == DCP_TRUE);
        CHECK(DCP_ProgressiveHintBitLimitReached(&semanticOnly, 3, &reached) == DCP_OK);
        CHECK(reached == DCP_FALSE);
        CHECK(DCP_ProgressiveHintRemainingBits(&semanticOnly, 1, &remaining) == DCP_OK);
        CHECK(remaining == 3);
        CHECK(DCP_ProgressiveHintRemainingBits(&semanticOnly, 9, &remaining) == DCP_OK);
        CHECK(remaining == 0);
    }
    CHECK(DCP_SemanticAudioRvqProgressiveReconstructionWithHint(
              DCP_NULL, &semantic, scales, 2, &firstScale, prefixes, 6, &prefixCount, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SemanticAudioRvqWriteFrameWithHint(DCP_NULL, DCP_NULL, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
}

static void testSinusoidalVocoder(void)
{
    dcpI16 samples[256];
    dcpI16 synthesized[256];
    dcpI16 decodedSamples[256];
    dcpI16 zeroSamples[5];
    double frequencies[3];
    double amplitudes[3];
    double phases[3];
    double signal;
    double noise;
    double difference;
    double value;
    dcpI32 tone;
    dcpSize sample;
    dcpSize index;
    dcpBool matched[3];
    DCP_SinusoidalVocoderFrame frame;
    DCP_SinusoidalVocoderFrame decodedFrame;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU8 bytes[512];
    dcpSize size;

    frequencies[0] = 14.0 * 8000.0 / 256.0;
    frequencies[1] = 35.0 * 8000.0 / 256.0;
    frequencies[2] = 54.0 * 8000.0 / 256.0;
    amplitudes[0] = 12000.0;
    amplitudes[1] = 6000.0;
    amplitudes[2] = 3000.0;
    phases[0] = 0.3;
    phases[1] = -0.7;
    phases[2] = 1.1;
    for (sample = 0; sample < 256U; sample++)
    {
        value = 0.0;
        for (tone = 0; tone < 3; tone++)
        {
            value += amplitudes[tone] *
                     dcpMathSin(2.0 * DCP_MATH_PI * frequencies[tone] * (double)sample / 8000.0 +
                                phases[tone]);
        }
        samples[sample] = (dcpI16)testRound(value);
    }
    CHECK(DCP_SinusoidalVocoderAnalyze(samples, 256, 8000, 3, &frame, DCP_NULL) == DCP_OK);
    CHECK(frame.sampleCount == 256);
    CHECK(frame.sampleRate == 8000);
    CHECK(frame.sinusoidCount == 3);
    matched[0] = DCP_FALSE;
    matched[1] = DCP_FALSE;
    matched[2] = DCP_FALSE;
    for (index = 0; index < frame.sinusoidCount; index++)
    {
        for (tone = 0; tone < 3; tone++)
        {
            if (!matched[tone] &&
                almostEqual(frame.sinusoids[index].frequencyHz, frequencies[tone], 1.0))
            {
                matched[tone] = DCP_TRUE;
                CHECK(almostEqual(frame.sinusoids[index].amplitude, amplitudes[tone], 50.0));
                break;
            }
        }
    }
    CHECK(matched[0] && matched[1] && matched[2]);
    CHECK(DCP_SinusoidalVocoderSynthesize(&frame, synthesized, 256) == DCP_OK);
    signal = 0.0;
    noise = 0.0;
    for (index = 0; index < 256U; index++)
    {
        signal += (double)samples[index] * (double)samples[index];
        difference = (double)samples[index] - (double)synthesized[index];
        noise += difference * difference;
    }
    CHECK(noise == 0.0 || signal / noise > 316.2277660168);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_SinusoidalVocoderEncodeTo(output, &frame) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    size = DCP_BitOutputSize(output);
    CHECK(size < sizeof(bytes));
    memcpy(bytes, DCP_BitOutputData(output), size);
    CHECK(DCP_CreateByteArrayBitInput(&input, bytes, size) == DCP_OK);
    CHECK(DCP_SinusoidalVocoderDecodeFrom(input, &decodedFrame) == DCP_OK);
    DCP_DestroyBitInput(input);
    CHECK(decodedFrame.sampleRate == frame.sampleRate);
    CHECK(decodedFrame.sampleCount == frame.sampleCount);
    CHECK(decodedFrame.sinusoidCount == frame.sinusoidCount);
    CHECK(DCP_SinusoidalVocoderSynthesize(&decodedFrame, decodedSamples, 256) == DCP_OK);
    signal = 0.0;
    noise = 0.0;
    for (index = 0; index < 256U; index++)
    {
        signal += (double)samples[index] * (double)samples[index];
        difference = (double)samples[index] - (double)decodedSamples[index];
        noise += difference * difference;
    }
    CHECK(noise == 0.0 || signal / noise > 100.0);
    for (index = 0; index < frame.sinusoidCount; index++)
    {
        CHECK(almostEqual(frame.sinusoids[index].frequencyHz,
                          decodedFrame.sinusoids[index].frequencyHz, 0.11));
    }
    DCP_DestroyBitOutput(output);

    {
        DCP_SinusoidalVocoderFrame smallFrame;

        smallFrame.sampleRate = frame.sampleRate;
        smallFrame.sampleCount = 5;
        smallFrame.sinusoidCount = 0;
        CHECK(DCP_SinusoidalVocoderSynthesize(&smallFrame, zeroSamples, 5) == DCP_OK);
        for (index = 0; index < 5U; index++)
        {
            CHECK(zeroSamples[index] == 0);
        }
        smallFrame.sinusoidCount = 1;
        smallFrame.sinusoids[0].amplitude = 0.0;
        smallFrame.sinusoids[0].frequencyHz = 0.0;
        smallFrame.sinusoids[0].phaseRadians = 0.0;
        CHECK(DCP_SinusoidalVocoderSynthesize(&smallFrame, zeroSamples, 5) == DCP_OK);
        CHECK(DCP_SinusoidalVocoderSynthesize(&smallFrame, zeroSamples, 4) ==
              DCP_ERROR_BUFFER_TOO_SMALL);
    }
    frame.sinusoidCount = 3;

    CHECK(DCP_SinusoidalVocoderAnalyze(DCP_NULL, 256, 8000, 3, &frame, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SinusoidalVocoderAnalyze(samples, 0, 8000, 3, &frame, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SinusoidalVocoderAnalyze(samples, 256, 0, 3, &frame, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SinusoidalVocoderAnalyze(samples, 256, 8000, 0, &frame, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SinusoidalVocoderAnalyze(samples, 256, 8000, 65, &frame, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SinusoidalVocoderAnalyze(samples, 4, 8000, 4, &frame, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SinusoidalVocoderSynthesize(DCP_NULL, synthesized, 256) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SinusoidalVocoderEncodeTo(DCP_NULL, &frame) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_SinusoidalVocoderDecodeFrom(DCP_NULL, &decodedFrame) == DCP_ERROR_INVALID_ARGUMENT);
    {
        dcpI16 oneSample[1];
        DCP_SinusoidalVocoderFrame tinyFrame;

        oneSample[0] = 1000;
        CHECK(DCP_SinusoidalVocoderAnalyze(oneSample, 1, 8000, 1, &tinyFrame, DCP_NULL) == DCP_OK);
        CHECK(tinyFrame.sinusoidCount == 1);
        CHECK(almostEqual(tinyFrame.sinusoids[0].frequencyHz, 0.0, 1.0e-9));
    }
    {
        DCP_BitOutput *badOutput;
        DCP_BitInput *badInput;
        DCP_SinusoidalVocoderFrame badFrame;

        CHECK(DCP_CreateByteArrayBitOutput(&badOutput, DCP_NULL) == DCP_OK);
        CHECK(DCP_BitOutputWriteBits(badOutput, 32U, 8000U) == DCP_OK);
        CHECK(DCP_BitOutputWriteBits(badOutput, 32U, 256U) == DCP_OK);
        CHECK(DCP_BitOutputWriteBits(badOutput, 8U, 65U) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(badOutput) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&badInput, DCP_BitOutputData(badOutput),
                                          DCP_BitOutputSize(badOutput)) == DCP_OK);
        CHECK(DCP_SinusoidalVocoderDecodeFrom(badInput, &badFrame) == DCP_ERROR_MALFORMED_INPUT);
        DCP_DestroyBitInput(badInput);
        DCP_DestroyBitOutput(badOutput);
    }
}

int main(void)
{
    testAprsBase91();
    testFt8Crc();
    testFt8Ldpc();
    testXorFountain();
    testFilmGrain();
    testLatentTemporalConditioner();
    testLatentEntropy();
    testLatentResidualCodec();
    testFactorizedRvq();
    testSemanticAudioRvq();
    testSinusoidalVocoder();
    if (gFailures == 0)
    {
        printf("media tests passed\n");
    }
    else
    {
        printf("media tests failed: %d\n", gFailures);
    }
    return gFailures == 0 ? 0 : 1;
}
