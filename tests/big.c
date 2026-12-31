#include "dcp/prim/biguint.h"
#include "dcp/prim/bigint.h"
#include "dcp/prim/bigdec.h"
#include "dcp/prim/decimal.h"
#include "dcp/io/bytearr.h"
#include "dcp/io/metrics.h"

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

static int outputMatchesBits(DCP_BitOutput *output, const char *expected)
{
    DCP_BitInput *input;
    dcpU8 bit;
    dcpSize index;
    dcpSize length;

    if (DCP_BitOutputFlushBits(output) != DCP_OK)
    {
        return 0;
    }
    length = (dcpSize)strlen(expected);
    if (DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output), DCP_BitOutputSize(output)) !=
        DCP_OK)
    {
        return 0;
    }
    for (index = 0; index < length; index++)
    {
        if (DCP_BitInputReadBit(input, &bit) != DCP_OK)
        {
            DCP_DestroyBitInput(input);
            return 0;
        }
        if (bit != (dcpU8)(expected[index] == '1' ? 1 : 0))
        {
            DCP_DestroyBitInput(input);
            return 0;
        }
    }
    DCP_DestroyBitInput(input);
    return 1;
}

static DCP_Status bitsToBytes(const char *bits, dcpU8 *out, dcpSize capacity, dcpSize *outBytes)
{
    dcpSize length;
    dcpSize byteCount;
    dcpSize index;
    dcpU32 bitIndex;
    dcpU8 current;

    if (bits == DCP_NULL || out == DCP_NULL || outBytes == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    length = (dcpSize)strlen(bits);
    if ((length % 8) != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    byteCount = length / 8;
    if (byteCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < byteCount; index++)
    {
        current = 0;
        for (bitIndex = 0; bitIndex < 8; bitIndex++)
        {
            current = (dcpU8)(current << 1);
            if (bits[index * 8 + (dcpSize)bitIndex] == '1')
            {
                current = (dcpU8)(current | 1);
            }
            else if (bits[index * 8 + (dcpSize)bitIndex] != '0')
            {
                return DCP_ERROR_INVALID_ARGUMENT;
            }
        }
        out[index] = current;
    }
    *outBytes = byteCount;
    return DCP_OK;
}

static void testBigUnsigned(void)
{
    {
        DCP_BigUnsignedInteger *encoded;
        DCP_BigUnsignedInteger *decoded;
        DCP_BitOutput *output;
        DCP_BitInput *input;
        dcpU64 small;
        char text[64];
        dcpSize length;

        CHECK(DCP_BigUnsignedIntegerCreateFromString(&encoded, DCP_NULL, "255", 8) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerSizeInBits(encoded) == 8);
        CHECK(DCP_BigUnsignedIntegerBitLength(encoded) == 8);
        CHECK(DCP_BigUnsignedIntegerIsZero(encoded) == DCP_FALSE);
        CHECK(DCP_BigUnsignedIntegerToU64(encoded, &small) == DCP_OK);
        CHECK(small == 255);
        CHECK(DCP_BigUnsignedIntegerToString(encoded, text, sizeof(text), &length) == DCP_OK);
        CHECK(length == 3);
        CHECK(strcmp(text, "255") == 0);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerWrite(output, encoded) == DCP_OK);
        CHECK(outputMatchesBits(output, "11111111"));
        CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                          DCP_BitOutputSize(output)) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerRead(input, 8, DCP_NULL, &decoded) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerEquals(encoded, decoded) == DCP_TRUE);
        CHECK(DCP_BigUnsignedIntegerBitLength(decoded) == 8);
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(output);
        DCP_BigUnsignedIntegerDestroy(encoded);
        DCP_BigUnsignedIntegerDestroy(decoded);
    }

    {
        DCP_BigUnsignedInteger *zero;
        DCP_BigUnsignedInteger *fourBitZero;
        DCP_BigUnsignedInteger *decoded;
        DCP_BitOutput *output;
        DCP_BitInput *input;
        dcpU64 small;
        char text[8];
        dcpSize length;

        CHECK(DCP_BigUnsignedIntegerCreate(&zero, DCP_NULL, 0) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerIsZero(zero) == DCP_TRUE);
        CHECK(DCP_BigUnsignedIntegerBitLength(zero) == 0);
        CHECK(DCP_BigUnsignedIntegerToU64(zero, &small) == DCP_OK);
        CHECK(small == 0);
        CHECK(DCP_BigUnsignedIntegerToString(zero, text, sizeof(text), &length) == DCP_OK);
        CHECK(length == 1);
        CHECK(strcmp(text, "0") == 0);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerWrite(output, zero) == DCP_OK);
        CHECK(outputMatchesBits(output, ""));
        CHECK(DCP_BitOutputSize(output) == 0);
        CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                          DCP_BitOutputSize(output)) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerRead(input, 0, DCP_NULL, &decoded) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerIsZero(decoded) == DCP_TRUE);
        CHECK(DCP_BigUnsignedIntegerSizeInBits(decoded) == 0);
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(output);
        DCP_BigUnsignedIntegerDestroy(zero);
        DCP_BigUnsignedIntegerDestroy(decoded);

        CHECK(DCP_BigUnsignedIntegerCreateFromString(&fourBitZero, DCP_NULL, "0", 4) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerWrite(output, fourBitZero) == DCP_OK);
        CHECK(outputMatchesBits(output, "0000"));
        DCP_DestroyBitOutput(output);
        DCP_BigUnsignedIntegerDestroy(fourBitZero);
    }

    {
        const char *large = "123456789012345678901234567890123456789012345678901234567890";
        DCP_BigUnsignedInteger *encoded;
        DCP_BigUnsignedInteger *decoded;
        DCP_BitOutput *output;
        DCP_BitInput *input;
        char text[128];
        dcpSize length;
        dcpU64 small;

        CHECK(DCP_BigUnsignedIntegerCreateFromString(&encoded, DCP_NULL, large, 200) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerToU64(encoded, &small) == DCP_ERROR_OVERFLOW);
        CHECK(DCP_BigUnsignedIntegerToString(encoded, text, sizeof(text), &length) == DCP_OK);
        CHECK(strcmp(text, large) == 0);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerWrite(output, encoded) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
        CHECK(DCP_BitOutputSize(output) == 25);
        CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                          DCP_BitOutputSize(output)) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerRead(input, 200, DCP_NULL, &decoded) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerEquals(encoded, decoded) == DCP_TRUE);
        CHECK(DCP_BigUnsignedIntegerToString(decoded, text, sizeof(text), &length) == DCP_OK);
        CHECK(strcmp(text, large) == 0);
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(output);
        DCP_BigUnsignedIntegerDestroy(encoded);
        DCP_BigUnsignedIntegerDestroy(decoded);
    }

    {
        DCP_BigUnsignedInteger *encoded;
        DCP_BigUnsignedInteger *decoded;
        DCP_BigUnsignedInteger *other;
        DCP_BitOutput *output;
        DCP_BitInput *input;
        dcpU64 small;
        char text[32];
        char tiny[2];
        dcpSize length;

        CHECK(DCP_BigUnsignedIntegerCreateFromU64(&encoded, DCP_NULL, 5, 8) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerWrite(output, encoded) == DCP_OK);
        CHECK(outputMatchesBits(output, "00000101"));
        DCP_DestroyBitOutput(output);
        DCP_BigUnsignedIntegerDestroy(encoded);

        CHECK(DCP_BigUnsignedIntegerCreateFromU64(&encoded, DCP_NULL, DCP_U64_MAX, 64) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerBitLength(encoded) == 64);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerWrite(output, encoded) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
        CHECK(DCP_BitOutputSize(output) == 8);
        CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                          DCP_BitOutputSize(output)) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerRead(input, 64, DCP_NULL, &decoded) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerEquals(encoded, decoded) == DCP_TRUE);
        CHECK(DCP_BigUnsignedIntegerToU64(decoded, &small) == DCP_OK);
        CHECK(small == DCP_U64_MAX);
        CHECK(DCP_BigUnsignedIntegerToString(decoded, text, sizeof(text), &length) == DCP_OK);
        CHECK(strcmp(text, "18446744073709551615") == 0);
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(output);
        DCP_BigUnsignedIntegerDestroy(encoded);
        DCP_BigUnsignedIntegerDestroy(decoded);

        CHECK(DCP_BigUnsignedIntegerCreateFromString(&encoded, DCP_NULL, "17", 8) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerCreateFromString(&other, DCP_NULL, "17", 16) == DCP_OK);
        CHECK(DCP_BigUnsignedIntegerEquals(encoded, other) == DCP_TRUE);
        CHECK(DCP_BigUnsignedIntegerToString(encoded, tiny, sizeof(tiny), &length) ==
              DCP_ERROR_BUFFER_TOO_SMALL);
        CHECK(length == 2);
        DCP_BigUnsignedIntegerDestroy(encoded);
        DCP_BigUnsignedIntegerDestroy(other);
    }

    {
        DCP_BigUnsignedInteger *bad;
        DCP_BitInput *input;
        dcpU8 byte;
        DCP_Status status;

        bad = DCP_NULL;
        CHECK(DCP_BigUnsignedIntegerCreateFromU64(&bad, DCP_NULL, 1, 0) == DCP_ERROR_OVERFLOW);
        CHECK(bad == DCP_NULL);
        CHECK(DCP_BigUnsignedIntegerCreateFromU64(&bad, DCP_NULL, 256, 8) == DCP_ERROR_OVERFLOW);
        CHECK(bad == DCP_NULL);
        CHECK(DCP_BigUnsignedIntegerCreateFromString(&bad, DCP_NULL, "-1", 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(bad == DCP_NULL);
        CHECK(DCP_BigUnsignedIntegerCreateFromString(&bad, DCP_NULL, "256", 8) ==
              DCP_ERROR_OVERFLOW);
        CHECK(bad == DCP_NULL);
        CHECK(DCP_BigUnsignedIntegerCreateFromString(&bad, DCP_NULL, "abc", 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(bad == DCP_NULL);
        CHECK(DCP_BigUnsignedIntegerCreateFromString(&bad, DCP_NULL, "", 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(bad == DCP_NULL);
        CHECK(DCP_BigUnsignedIntegerCreateFromString(&bad, DCP_NULL, "12a", 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(bad == DCP_NULL);
        CHECK(DCP_BigUnsignedIntegerCreateFromString(&bad, DCP_NULL, DCP_NULL, 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(bad == DCP_NULL);
        CHECK(DCP_BigUnsignedIntegerCreate(DCP_NULL, DCP_NULL, 8) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigUnsignedIntegerWrite(DCP_NULL, bad) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigUnsignedIntegerToU64(bad, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigUnsignedIntegerToString(bad, DCP_NULL, 0, DCP_NULL) ==
              DCP_ERROR_INVALID_ARGUMENT);

        byte = 0xFF;
        CHECK(DCP_CreateByteArrayBitInput(&input, &byte, 1) == DCP_OK);
        bad = (DCP_BigUnsignedInteger *)1;
        status = DCP_BigUnsignedIntegerRead(input, 9, DCP_NULL, &bad);
        CHECK(status == DCP_ERROR_TRUNCATED_INPUT);
        CHECK(bad == DCP_NULL);
        DCP_DestroyBitInput(input);
        CHECK(DCP_BigUnsignedIntegerRead(DCP_NULL, 8, DCP_NULL, &bad) ==
              DCP_ERROR_INVALID_ARGUMENT);
    }
}

static void testBigInteger(void)
{
    {
        DCP_BigInteger *positive;
        DCP_BigInteger *negative;
        DCP_BigInteger *decoded;
        DCP_BitOutput *output;
        DCP_BitInput *input;
        dcpI64 small;
        char text[32];
        dcpSize length;

        CHECK(DCP_BigIntegerCreateFromString(&positive, DCP_NULL, "5", 8) == DCP_OK);
        CHECK(DCP_BigIntegerSizeInBits(positive) == 8);
        CHECK(DCP_BigIntegerMagnitudeBitLength(positive) == 3);
        CHECK(DCP_BigIntegerIsZero(positive) == DCP_FALSE);
        CHECK(DCP_BigIntegerIsNegative(positive) == DCP_FALSE);
        CHECK(DCP_BigIntegerToI64(positive, &small) == DCP_OK);
        CHECK(small == 5);
        CHECK(DCP_BigIntegerToString(positive, text, sizeof(text), &length) == DCP_OK);
        CHECK(strcmp(text, "5") == 0);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BigIntegerWrite(output, positive) == DCP_OK);
        CHECK(outputMatchesBits(output, "00000101"));
        CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                          DCP_BitOutputSize(output)) == DCP_OK);
        CHECK(DCP_BigIntegerRead(input, 8, DCP_NULL, &decoded) == DCP_OK);
        CHECK(DCP_BigIntegerEquals(positive, decoded) == DCP_TRUE);
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(output);
        DCP_BigIntegerDestroy(positive);
        DCP_BigIntegerDestroy(decoded);

        CHECK(DCP_BigIntegerCreateFromString(&negative, DCP_NULL, "-5", 8) == DCP_OK);
        CHECK(DCP_BigIntegerIsNegative(negative) == DCP_TRUE);
        CHECK(DCP_BigIntegerMagnitudeBitLength(negative) == 3);
        CHECK(DCP_BigIntegerToI64(negative, &small) == DCP_OK);
        CHECK(small == -5);
        CHECK(DCP_BigIntegerToString(negative, text, sizeof(text), &length) == DCP_OK);
        CHECK(strcmp(text, "-5") == 0);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BigIntegerWrite(output, negative) == DCP_OK);
        CHECK(outputMatchesBits(output, "10000101"));
        CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                          DCP_BitOutputSize(output)) == DCP_OK);
        CHECK(DCP_BigIntegerRead(input, 8, DCP_NULL, &decoded) == DCP_OK);
        CHECK(DCP_BigIntegerEquals(negative, decoded) == DCP_TRUE);
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(output);
        DCP_BigIntegerDestroy(negative);
        DCP_BigIntegerDestroy(decoded);
    }

    {
        DCP_BigInteger *value;
        DCP_BigInteger *decoded;
        DCP_BitOutput *output;
        DCP_BitInput *input;
        dcpU8 bytes[4];
        dcpSize byteCount;
        char text[8];
        dcpSize length;

        CHECK(DCP_BigIntegerCreate(&value, DCP_NULL, 8) == DCP_OK);
        CHECK(DCP_BigIntegerIsZero(value) == DCP_TRUE);
        CHECK(DCP_BigIntegerIsNegative(value) == DCP_FALSE);
        CHECK(DCP_BigIntegerToString(value, text, sizeof(text), &length) == DCP_OK);
        CHECK(strcmp(text, "0") == 0);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BigIntegerWrite(output, value) == DCP_OK);
        CHECK(outputMatchesBits(output, "00000000"));
        DCP_DestroyBitOutput(output);
        DCP_BigIntegerDestroy(value);

        CHECK(bitsToBytes("10000000", bytes, sizeof(bytes), &byteCount) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&input, bytes, byteCount) == DCP_OK);
        CHECK(DCP_BigIntegerRead(input, 8, DCP_NULL, &decoded) == DCP_OK);
        CHECK(DCP_BigIntegerIsZero(decoded) == DCP_TRUE);
        CHECK(DCP_BigIntegerIsNegative(decoded) == DCP_FALSE);
        CHECK(DCP_BigIntegerToString(decoded, text, sizeof(text), &length) == DCP_OK);
        CHECK(strcmp(text, "0") == 0);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BigIntegerWrite(output, decoded) == DCP_OK);
        CHECK(outputMatchesBits(output, "00000000"));
        DCP_DestroyBitOutput(output);
        DCP_DestroyBitInput(input);
        DCP_BigIntegerDestroy(decoded);

        CHECK(DCP_BigIntegerCreateFromString(&value, DCP_NULL, "-0", 8) == DCP_OK);
        CHECK(DCP_BigIntegerIsZero(value) == DCP_TRUE);
        CHECK(DCP_BigIntegerIsNegative(value) == DCP_FALSE);
        DCP_BigIntegerDestroy(value);
    }

    {
        const char *large = "123456789012345678901234567890123456789012345678901234567890";
        DCP_BigInteger *positive;
        DCP_BigInteger *negative;
        DCP_BigInteger *other;
        DCP_BitOutput *output;
        DCP_BitInput *input;
        char text[128];
        dcpSize length;

        CHECK(DCP_BigIntegerCreateFromString(&positive, DCP_NULL, large, 200) == DCP_OK);
        CHECK(DCP_BigIntegerCreateFromString(
                  &negative, DCP_NULL,
                  "-123456789012345678901234567890123456789012345678901234567890", 200) == DCP_OK);
        CHECK(DCP_BigIntegerIsNegative(positive) == DCP_FALSE);
        CHECK(DCP_BigIntegerIsNegative(negative) == DCP_TRUE);
        CHECK(DCP_BigIntegerToString(positive, text, sizeof(text), &length) == DCP_OK);
        CHECK(strcmp(text, large) == 0);
        CHECK(DCP_BigIntegerToString(negative, text, sizeof(text), &length) == DCP_OK);
        CHECK(strcmp(text, "-123456789012345678901234567890123456789012345678901234567890") == 0);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BigIntegerWrite(output, negative) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
        CHECK(DCP_BitOutputSize(output) == 25);
        CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                          DCP_BitOutputSize(output)) == DCP_OK);
        CHECK(DCP_BigIntegerRead(input, 200, DCP_NULL, &other) == DCP_OK);
        CHECK(DCP_BigIntegerEquals(negative, other) == DCP_TRUE);
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(output);
        DCP_BigIntegerDestroy(positive);
        DCP_BigIntegerDestroy(negative);
        DCP_BigIntegerDestroy(other);

        CHECK(DCP_BigIntegerCreateFromString(&positive, DCP_NULL, "17", 8) == DCP_OK);
        CHECK(DCP_BigIntegerCreateFromString(&other, DCP_NULL, "+17", 16) == DCP_OK);
        CHECK(DCP_BigIntegerEquals(positive, other) == DCP_TRUE);
        DCP_BigIntegerDestroy(positive);
        DCP_BigIntegerDestroy(other);
    }

    {
        DCP_BigInteger *value;
        DCP_BigInteger *decoded;
        DCP_BitOutput *output;
        DCP_BitInput *input;
        dcpI64 small;
        char text[32];
        char tiny[2];
        dcpSize length;
        dcpU8 byte;
        DCP_Status status;

        CHECK(DCP_BigIntegerCreateFromI64(&value, DCP_NULL, 127, 8) == DCP_OK);
        DCP_BigIntegerDestroy(value);
        CHECK(DCP_BigIntegerCreateFromI64(&value, DCP_NULL, -127, 8) == DCP_OK);
        DCP_BigIntegerDestroy(value);
        CHECK(DCP_BigIntegerCreateFromI64(&value, DCP_NULL, 128, 8) == DCP_ERROR_OVERFLOW);
        CHECK(value == DCP_NULL);
        CHECK(DCP_BigIntegerCreateFromI64(&value, DCP_NULL, -128, 8) == DCP_ERROR_OVERFLOW);
        CHECK(DCP_BigIntegerCreateFromI64(&value, DCP_NULL, -128, 9) == DCP_OK);
        CHECK(DCP_BigIntegerToI64(value, &small) == DCP_OK);
        CHECK(small == -128);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BigIntegerWrite(output, value) == DCP_OK);
        CHECK(outputMatchesBits(output, "110000000"));
        DCP_DestroyBitOutput(output);
        DCP_BigIntegerDestroy(value);

        CHECK(DCP_BigIntegerCreateFromI64(&value, DCP_NULL, DCP_I64_MAX, 64) == DCP_OK);
        CHECK(DCP_BigIntegerToI64(value, &small) == DCP_OK);
        CHECK(small == DCP_I64_MAX);
        DCP_BigIntegerDestroy(value);
        CHECK(DCP_BigIntegerCreateFromI64(&value, DCP_NULL, DCP_I64_MIN, 64) == DCP_ERROR_OVERFLOW);
        CHECK(DCP_BigIntegerCreateFromI64(&value, DCP_NULL, DCP_I64_MIN, 65) == DCP_OK);
        CHECK(DCP_BigIntegerToI64(value, &small) == DCP_OK);
        CHECK(small == DCP_I64_MIN);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BigIntegerWrite(output, value) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                          DCP_BitOutputSize(output)) == DCP_OK);
        CHECK(DCP_BigIntegerRead(input, 65, DCP_NULL, &decoded) == DCP_OK);
        CHECK(DCP_BigIntegerEquals(value, decoded) == DCP_TRUE);
        CHECK(DCP_BigIntegerToI64(decoded, &small) == DCP_OK);
        CHECK(small == DCP_I64_MIN);
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(output);
        DCP_BigIntegerDestroy(value);
        DCP_BigIntegerDestroy(decoded);

        CHECK(DCP_BigIntegerCreateFromString(&value, DCP_NULL, "9223372036854775808", 65) ==
              DCP_OK);
        CHECK(DCP_BigIntegerToI64(value, &small) == DCP_ERROR_OVERFLOW);
        CHECK(DCP_BigIntegerToString(value, tiny, sizeof(tiny), &length) ==
              DCP_ERROR_BUFFER_TOO_SMALL);
        CHECK(length == 19);
        DCP_BigIntegerDestroy(value);

        CHECK(DCP_BigIntegerCreateFromString(&value, DCP_NULL, "-9223372036854775808", 65) ==
              DCP_OK);
        CHECK(DCP_BigIntegerToI64(value, &small) == DCP_OK);
        CHECK(small == DCP_I64_MIN);
        CHECK(DCP_BigIntegerToString(value, text, sizeof(text), &length) == DCP_OK);
        CHECK(strcmp(text, "-9223372036854775808") == 0);
        DCP_BigIntegerDestroy(value);

        CHECK(DCP_BigIntegerCreate(&value, DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(value == DCP_NULL);
        CHECK(DCP_BigIntegerCreateFromI64(&value, DCP_NULL, 1, 1) == DCP_ERROR_OVERFLOW);
        CHECK(DCP_BigIntegerCreateFromString(&value, DCP_NULL, "-", 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigIntegerCreateFromString(&value, DCP_NULL, "+", 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigIntegerCreateFromString(&value, DCP_NULL, "", 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigIntegerCreateFromString(&value, DCP_NULL, "1x", 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigIntegerCreateFromString(&value, DCP_NULL, DCP_NULL, 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigIntegerRead(DCP_NULL, 8, DCP_NULL, &value) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigIntegerWrite(DCP_NULL, value) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigIntegerToI64(value, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigIntegerToString(value, DCP_NULL, 0, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);

        byte = 0xFF;
        CHECK(DCP_CreateByteArrayBitInput(&input, &byte, 1) == DCP_OK);
        value = (DCP_BigInteger *)1;
        status = DCP_BigIntegerRead(input, 9, DCP_NULL, &value);
        CHECK(status == DCP_ERROR_TRUNCATED_INPUT);
        CHECK(value == DCP_NULL);
        DCP_DestroyBitInput(input);
    }
}

static void checkBigDecimalRoundTrip(const char *inputText, const char *expectedPlain,
                                     dcpI32 expectedScale, dcpU32 valueBits, dcpU32 scaleBits)
{
    DCP_BigDecimal *encoded;
    DCP_BigDecimal *decoded;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    DCP_BitStreamMetrics metrics;
    char plain[256];
    char unscaled[256];
    char decodedPlain[256];
    dcpSize length;

    CHECK(DCP_BigDecimalCreateFromString(&encoded, DCP_NULL, inputText, valueBits, scaleBits) ==
          DCP_OK);
    if (encoded == DCP_NULL)
    {
        return;
    }
    CHECK(DCP_BigDecimalValueBits(encoded) == valueBits);
    CHECK(DCP_BigDecimalScaleBits(encoded) == scaleBits);
    CHECK(DCP_BigDecimalSizeInBits(encoded) == (dcpU64)valueBits + (dcpU64)scaleBits);
    CHECK(DCP_BigDecimalScale(encoded) == expectedScale);
    CHECK(DCP_BigDecimalToString(encoded, plain, sizeof(plain), &length) == DCP_OK);
    CHECK(strcmp(plain, expectedPlain) == 0);
    CHECK(length == (dcpSize)strlen(expectedPlain));
    CHECK(DCP_BigDecimalUnscaledToString(encoded, unscaled, sizeof(unscaled), &length) == DCP_OK);
    CHECK(length == (dcpSize)strlen(unscaled));
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BigDecimalWrite(output, encoded) == DCP_OK);
    CHECK(DCP_BitOutputGetMetrics(output, &metrics) == DCP_OK);
    CHECK(metrics.bitsWritten == (dcpU64)valueBits + (dcpU64)scaleBits);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_BigDecimalRead(input, valueBits, scaleBits, DCP_NULL, &decoded) == DCP_OK);
    CHECK(DCP_BigDecimalEquals(encoded, decoded) == DCP_TRUE);
    CHECK(DCP_BigDecimalScale(decoded) == expectedScale);
    CHECK(DCP_BigDecimalToString(decoded, decodedPlain, sizeof(decodedPlain), &length) == DCP_OK);
    CHECK(strcmp(decodedPlain, expectedPlain) == 0);
    CHECK(DCP_BigDecimalUnscaledToString(decoded, decodedPlain, sizeof(decodedPlain), &length) ==
          DCP_OK);
    CHECK(strcmp(decodedPlain, unscaled) == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    DCP_BigDecimalDestroy(encoded);
    DCP_BigDecimalDestroy(decoded);
}

static void testBigDecimal(void)
{
    checkBigDecimalRoundTrip("0", "0", 0, 8, 8);
    checkBigDecimalRoundTrip("1", "1", 0, 8, 8);
    checkBigDecimalRoundTrip("-1", "-1", 0, 8, 8);
    checkBigDecimalRoundTrip("123.456", "123.456", 3, 24, 8);
    checkBigDecimalRoundTrip("-123.456", "-123.456", 3, 24, 8);
    checkBigDecimalRoundTrip("0.000001", "0.000001", 6, 8, 8);
    checkBigDecimalRoundTrip("100", "100", 0, 8, 8);
    checkBigDecimalRoundTrip("1E+2", "100", -2, 8, 8);
    checkBigDecimalRoundTrip("0E+2", "0", -2, 8, 8);
    checkBigDecimalRoundTrip("0E-2", "0.00", 2, 8, 8);
    checkBigDecimalRoundTrip("1E-3", "0.001", 3, 8, 8);
    checkBigDecimalRoundTrip("0.000", "0.000", 3, 8, 8);
    checkBigDecimalRoundTrip("-0.00", "0.00", 2, 8, 8);
    checkBigDecimalRoundTrip("999999999999999999999999999999.000000000001",
                             "999999999999999999999999999999.000000000001", 12, 160, 8);

    {
        DCP_BigDecimal *value;
        char *nullBuffer;
        dcpSize length;

        nullBuffer = DCP_NULL;
        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, "1E+2147483648", 8, 64) == DCP_OK);
        CHECK(DCP_BigDecimalScale(value) == (dcpI32)(-2147483647L - 1L));
        CHECK(DCP_BigDecimalToString(value, nullBuffer, 0, &length) == DCP_ERROR_INVALID_ARGUMENT);
        DCP_BigDecimalDestroy(value);
    }

    {
        DCP_BigDecimal *value;
        DCP_BigDecimal *decoded;
        DCP_BitOutput *output;
        DCP_BitInput *input;
        char text[32];
        char tiny[2];
        dcpSize length;

        CHECK(DCP_BigDecimalCreateFromParts(&value, DCP_NULL, DCP_TRUE, "1250", 2, 24, 8) ==
              DCP_OK);
        CHECK(DCP_BigDecimalValueBits(value) == 24);
        CHECK(DCP_BigDecimalScaleBits(value) == 8);
        CHECK(DCP_BigDecimalScale(value) == 2);
        CHECK(DCP_BigDecimalUnscaledIsNegative(value) == DCP_TRUE);
        CHECK(DCP_BigDecimalToString(value, text, sizeof(text), &length) == DCP_OK);
        CHECK(strcmp(text, "-12.50") == 0);
        CHECK(DCP_BigDecimalUnscaledToString(value, text, sizeof(text), &length) == DCP_OK);
        CHECK(strcmp(text, "-1250") == 0);
        CHECK(DCP_BigDecimalUnscaledToString(value, tiny, sizeof(tiny), &length) ==
              DCP_ERROR_BUFFER_TOO_SMALL);
        CHECK(length == 5);
        CHECK(DCP_BigDecimalToString(value, tiny, sizeof(tiny), &length) ==
              DCP_ERROR_BUFFER_TOO_SMALL);
        CHECK(length == 6);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BigDecimalWrite(output, value) == DCP_OK);
        CHECK(outputMatchesBits(output, "10000000000001001110001000000010"));
        CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                          DCP_BitOutputSize(output)) == DCP_OK);
        CHECK(DCP_BigDecimalRead(input, 24, 8, DCP_NULL, &decoded) == DCP_OK);
        CHECK(DCP_BigDecimalEquals(value, decoded) == DCP_TRUE);
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(output);
        DCP_BigDecimalDestroy(value);
        DCP_BigDecimalDestroy(decoded);
    }

    {
        DCP_BigDecimal *value;
        DCP_BigDecimal *decoded;
        DCP_BitOutput *output;
        DCP_BitInput *input;
        dcpSize length;

        CHECK(DCP_BigDecimalCreateFromParts(&value, DCP_NULL, DCP_FALSE, "1",
                                            (dcpI32)(-2147483647L - 1L), 8, 33) == DCP_OK);
        CHECK(DCP_BigDecimalScale(value) == (dcpI32)(-2147483647L - 1L));
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BigDecimalWrite(output, value) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                          DCP_BitOutputSize(output)) == DCP_OK);
        CHECK(DCP_BigDecimalRead(input, 8, 33, DCP_NULL, &decoded) == DCP_OK);
        CHECK(DCP_BigDecimalEquals(value, decoded) == DCP_TRUE);
        CHECK(DCP_BigDecimalScale(decoded) == (dcpI32)(-2147483647L - 1L));
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(output);
        DCP_BigDecimalDestroy(value);
        DCP_BigDecimalDestroy(decoded);

        CHECK(DCP_BigDecimalCreateFromParts(&value, DCP_NULL, DCP_FALSE, "0", 2147483647L, 8, 33) ==
              DCP_OK);
        CHECK(DCP_BigDecimalScale(value) == 2147483647L);
        CHECK(DCP_BigDecimalUnscaledToString(value, NULL, 0, &length) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BigDecimalWrite(output, value) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                          DCP_BitOutputSize(output)) == DCP_OK);
        CHECK(DCP_BigDecimalRead(input, 8, 33, DCP_NULL, &decoded) == DCP_OK);
        CHECK(DCP_BigDecimalEquals(value, decoded) == DCP_TRUE);
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(output);
        DCP_BigDecimalDestroy(value);
        DCP_BigDecimalDestroy(decoded);
    }

    {
        DCP_BigDecimal *value;
        DCP_BitOutput *output;
        DCP_BitInput *input;
        dcpU8 byte;
        dcpSize length;

        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, "128", 8, 8) == DCP_ERROR_OVERFLOW);
        CHECK(value == DCP_NULL);
        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, "1.23", 8, 1) == DCP_ERROR_OVERFLOW);
        CHECK(value == DCP_NULL);
        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, "1", 0, 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, "1", 8, 0) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalCreate(&value, DCP_NULL, 0, 8) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalCreate(&value, DCP_NULL, 8, 0) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, "", 8, 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, ".", 8, 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, "-", 8, 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, "1e", 8, 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, "1e+", 8, 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, "12x", 8, 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, "1.2.3", 8, 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, " 1", 8, 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, "1 ", 8, 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, "1E+2147483649", 8, 64) ==
              DCP_ERROR_OVERFLOW);
        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, "1E-2147483648", 8, 64) ==
              DCP_ERROR_OVERFLOW);
        CHECK(DCP_BigDecimalCreateFromParts(&value, DCP_NULL, DCP_FALSE, "-1", 0, 8, 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalCreateFromParts(&value, DCP_NULL, DCP_FALSE, DCP_NULL, 0, 8, 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalCreateFromString(&value, DCP_NULL, DCP_NULL, 8, 8) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalToString(value, NULL, 0, &length) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalWrite(DCP_NULL, value) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_BigDecimalRead(DCP_NULL, 8, 8, DCP_NULL, &value) == DCP_ERROR_INVALID_ARGUMENT);

        byte = 0;
        CHECK(DCP_CreateByteArrayBitInput(&input, &byte, 1) == DCP_OK);
        value = (DCP_BigDecimal *)1;
        CHECK(DCP_BigDecimalRead(input, 16, 16, DCP_NULL, &value) == DCP_ERROR_TRUNCATED_INPUT);
        CHECK(value == DCP_NULL);
        DCP_DestroyBitInput(input);

        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_BitOutputWriteBits64(output, 8, 0) == DCP_OK);
        CHECK(DCP_BitOutputWriteBits64(output, 34, (dcpU64)1 << 31) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                          DCP_BitOutputSize(output)) == DCP_OK);
        value = (DCP_BigDecimal *)1;
        CHECK(DCP_BigDecimalRead(input, 8, 34, DCP_NULL, &value) == DCP_ERROR_MALFORMED_INPUT);
        CHECK(value == DCP_NULL);
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(output);
    }
}

static void checkDecimalIntegralRoundTrip(const DCP_DecimalIntegral *integral,
                                          const char *expectedBits)
{
    DCP_Decimal value;
    DCP_Decimal restored;
    DCP_DecimalFormatInfo info;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    DCP_BitStreamMetrics metrics;
    dcpU32 totalBits;

    CHECK(DCP_DecimalFormatGetInfo(integral->format, &info) == DCP_OK);
    totalBits = info.signBits + info.exponentBits + info.mantissaBits;
    CHECK(DCP_DecimalInitFromIntegral(&value, integral) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_DecimalWrite(output, &value) == DCP_OK);
    CHECK(DCP_BitOutputGetMetrics(output, &metrics) == DCP_OK);
    CHECK(metrics.bitsWritten == (dcpU64)totalBits);
    if (expectedBits != DCP_NULL)
    {
        CHECK(outputMatchesBits(output, expectedBits));
    }
    else
    {
        CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    }
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_DecimalRead(input, integral->format, &restored) == DCP_OK);
    CHECK(DCP_DecimalEquals(&value, &restored) == DCP_TRUE);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void checkDecimalDoubleRoundTrip(double number)
{
    DCP_Decimal value;
    DCP_Decimal restored;
    DCP_Decimal original;
    DCP_DecimalIntegral originalIntegral;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    DCP_BitStreamMetrics metrics;
    double converted;

    CHECK(DCP_DecimalIntegralFromDouble(&originalIntegral, number) == DCP_OK);
    CHECK(DCP_DecimalInitFromDouble(&value, number) == DCP_OK);
    CHECK(DCP_DecimalInitFromIntegral(&original, &originalIntegral) == DCP_OK);
    CHECK(DCP_DecimalEquals(&value, &original) == DCP_TRUE);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_DecimalWrite(output, &value) == DCP_OK);
    CHECK(DCP_BitOutputGetMetrics(output, &metrics) == DCP_OK);
    CHECK(metrics.bitsWritten == 64);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_DecimalRead(input, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64, &restored) == DCP_OK);
    CHECK(DCP_DecimalEquals(&value, &restored) == DCP_TRUE);
    CHECK(DCP_DecimalToDouble(&restored, &converted) == DCP_OK);
    CHECK(converted == number);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void checkDecimalFloatRoundTrip(float number)
{
    DCP_Decimal value;
    DCP_Decimal restored;
    DCP_Decimal original;
    DCP_DecimalIntegral originalIntegral;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    DCP_BitStreamMetrics metrics;

    CHECK(DCP_DecimalIntegralFromFloat(&originalIntegral, number) == DCP_OK);
    CHECK(DCP_DecimalInitFromFloat(&value, number) == DCP_OK);
    CHECK(DCP_DecimalInitFromIntegral(&original, &originalIntegral) == DCP_OK);
    CHECK(DCP_DecimalEquals(&value, &original) == DCP_TRUE);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_DecimalWrite(output, &value) == DCP_OK);
    CHECK(DCP_BitOutputGetMetrics(output, &metrics) == DCP_OK);
    CHECK(metrics.bitsWritten == 32);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_DecimalRead(input, DCP_DECIMAL_FORMAT_IEEE_754_FLOAT_32, &restored) == DCP_OK);
    CHECK(DCP_DecimalEquals(&value, &restored) == DCP_TRUE);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void testDecimal(void)
{
    {
        DCP_DecimalFormatInfo info;

        CHECK(DCP_DecimalFormatGetInfo(DCP_DECIMAL_FORMAT_IEEE_754_HALF_16, &info) == DCP_OK);
        CHECK(info.signBits == 1);
        CHECK(info.exponentBits == 5);
        CHECK(info.mantissaBits == 10);
        CHECK(info.exponentBias == 15);
        CHECK(DCP_DecimalFormatGetInfo(DCP_DECIMAL_FORMAT_BFLOAT_16, &info) == DCP_OK);
        CHECK(info.exponentBits == 8);
        CHECK(info.mantissaBits == 7);
        CHECK(info.exponentBias == 127);
        CHECK(DCP_DecimalFormatGetInfo(DCP_DECIMAL_FORMAT_IEEE_754_FLOAT_32, &info) == DCP_OK);
        CHECK(info.exponentBits == 8);
        CHECK(info.mantissaBits == 23);
        CHECK(info.exponentBias == 127);
        CHECK(DCP_DecimalFormatGetInfo(DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64, &info) == DCP_OK);
        CHECK(info.exponentBits == 11);
        CHECK(info.mantissaBits == 52);
        CHECK(info.exponentBias == 1023);
        CHECK(DCP_DecimalFormatGetInfo(DCP_DECIMAL_FORMAT_IEEE_754_QUADRUPLE_128, &info) == DCP_OK);
        CHECK(info.exponentBits == 15);
        CHECK(info.mantissaBits == 112);
        CHECK(info.exponentBias == 16383);
        CHECK(DCP_DecimalFormatGetInfo(DCP_DECIMAL_FORMAT_IEEE_754_OCTUPLE_256, &info) == DCP_OK);
        CHECK(info.exponentBits == 19);
        CHECK(info.mantissaBits == 236);
        CHECK(info.exponentBias == 262143);
        CHECK(DCP_DecimalFormatGetInfo((DCP_DecimalFormat)99, &info) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_DecimalFormatGetInfo(DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64, DCP_NULL) ==
              DCP_ERROR_INVALID_ARGUMENT);
    }

    {
        DCP_Decimal value;
        DCP_Decimal restored;
        DCP_BitOutput *output;
        DCP_BitInput *input;
        double converted;
        dcpU8 bytes[8];
        dcpSize byteCount;

        CHECK(DCP_DecimalInitFromDouble(&value, 2.718281828459045) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_DecimalWrite(output, &value) == DCP_OK);
        CHECK(outputMatchesBits(
            output, "0100000000000101101111110000101010001011000101000101011101101001"));
        CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                          DCP_BitOutputSize(output)) == DCP_OK);
        CHECK(DCP_DecimalRead(input, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64, &restored) == DCP_OK);
        CHECK(DCP_DecimalEquals(&value, &restored) == DCP_TRUE);
        CHECK(DCP_DecimalToDouble(&restored, &converted) == DCP_OK);
        CHECK(converted == 2.718281828459045);
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(output);

        CHECK(DCP_DecimalInitFromDouble(&value, -2.718281828459045) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_DecimalWrite(output, &value) == DCP_OK);
        CHECK(outputMatchesBits(
            output, "1100000000000101101111110000101010001011000101000101011101101001"));
        DCP_DestroyBitOutput(output);

        CHECK(bitsToBytes("0100000000000101101111110000101010001011000101000101011101101001", bytes,
                          sizeof(bytes), &byteCount) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&input, bytes, byteCount) == DCP_OK);
        CHECK(DCP_DecimalRead(input, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64, &restored) == DCP_OK);
        CHECK(DCP_DecimalToDouble(&restored, &converted) == DCP_OK);
        CHECK(converted == 2.718281828459045);
        DCP_DestroyBitInput(input);

        CHECK(bitsToBytes("1100000000000101101111110000101010001011000101000101011101101001", bytes,
                          sizeof(bytes), &byteCount) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&input, bytes, byteCount) == DCP_OK);
        CHECK(DCP_DecimalRead(input, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64, &restored) == DCP_OK);
        CHECK(DCP_DecimalToDouble(&restored, &converted) == DCP_OK);
        CHECK(converted == -2.718281828459045);
        DCP_DestroyBitInput(input);
    }

    {
        static const double doubleValues[] = {0.0,
                                              -0.0,
                                              0.1,
                                              -0.1,
                                              3.141592653589793,
                                              -3.141592653589793,
                                              2.718281828459045,
                                              -2.718281828459045};
        static const float floatValues[] = {0.0f, -0.0f, 0.1f, -0.1f, 1.5f, -2.25f};
        dcpSize index;

        for (index = 0; index < sizeof(doubleValues) / sizeof(doubleValues[0]); index++)
        {
            checkDecimalDoubleRoundTrip(doubleValues[index]);
        }
        for (index = 0; index < sizeof(floatValues) / sizeof(floatValues[0]); index++)
        {
            checkDecimalFloatRoundTrip(floatValues[index]);
        }
    }

    {
        DCP_DecimalIntegral integral;
        DCP_DecimalIntegral decoded;
        DCP_Decimal value;
        DCP_Decimal restored;
        DCP_BitOutput *output;
        DCP_BitInput *input;
        dcpU8 bytes[8];
        dcpSize byteCount;
        double converted;

        CHECK(DCP_DecimalIntegralFromBits(&integral, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64,
                                          ((dcpU64)0x7FF00000UL << 32)) == DCP_OK);
        checkDecimalIntegralRoundTrip(&integral, DCP_NULL);
        CHECK(DCP_DecimalIntegralFromBits(&integral, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64,
                                          ((dcpU64)0xFFF00000UL << 32)) == DCP_OK);
        checkDecimalIntegralRoundTrip(&integral, DCP_NULL);
        CHECK(DCP_DecimalIntegralFromBits(&integral, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64,
                                          ((dcpU64)0x7FF80000UL << 32)) == DCP_OK);
        checkDecimalIntegralRoundTrip(&integral, DCP_NULL);
        CHECK(DCP_DecimalIntegralFromBits(&integral, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64,
                                          ((dcpU64)0x7FEFFFFFUL << 32) | (dcpU64)0xFFFFFFFFUL) ==
              DCP_OK);
        checkDecimalIntegralRoundTrip(&integral, DCP_NULL);
        CHECK(DCP_DecimalIntegralFromBits(&integral, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64,
                                          (dcpU64)1) == DCP_OK);
        checkDecimalIntegralRoundTrip(&integral, DCP_NULL);
        CHECK(DCP_DecimalIntegralFromBits(&integral, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64,
                                          ((dcpU64)0x80000000UL << 32)) == DCP_OK);
        checkDecimalIntegralRoundTrip(&integral, DCP_NULL);

        CHECK(DCP_DecimalIntegralFromBits(&integral, DCP_DECIMAL_FORMAT_IEEE_754_FLOAT_32,
                                          0x7F800000UL) == DCP_OK);
        checkDecimalIntegralRoundTrip(&integral, DCP_NULL);
        CHECK(DCP_DecimalIntegralFromBits(&integral, DCP_DECIMAL_FORMAT_IEEE_754_FLOAT_32,
                                          0xFF800000UL) == DCP_OK);
        checkDecimalIntegralRoundTrip(&integral, DCP_NULL);
        CHECK(DCP_DecimalIntegralFromBits(&integral, DCP_DECIMAL_FORMAT_IEEE_754_FLOAT_32,
                                          0x7FC00000UL) == DCP_OK);
        checkDecimalIntegralRoundTrip(&integral, DCP_NULL);
        CHECK(DCP_DecimalIntegralFromBits(&integral, DCP_DECIMAL_FORMAT_IEEE_754_FLOAT_32, 1UL) ==
              DCP_OK);
        checkDecimalIntegralRoundTrip(&integral, DCP_NULL);

        integral.isNegative = DCP_TRUE;
        integral.exponentValue = 255;
        integral.mantissaValue = 1;
        integral.format = DCP_DECIMAL_FORMAT_BFLOAT_16;
        checkDecimalIntegralRoundTrip(&integral, "1111111110000001");
        CHECK(DCP_DecimalInitFromIntegral(&value, &integral) == DCP_OK);
        CHECK(DCP_DecimalToDouble(&value, &converted) == DCP_ERROR_UNSUPPORTED);

        integral.isNegative = DCP_TRUE;
        integral.exponentValue = 31;
        integral.mantissaValue = 1;
        integral.format = DCP_DECIMAL_FORMAT_IEEE_754_HALF_16;
        checkDecimalIntegralRoundTrip(&integral, "1111110000000001");
        CHECK(DCP_DecimalInitFromIntegral(&value, &integral) == DCP_OK);
        CHECK(DCP_DecimalToDouble(&value, &converted) == DCP_ERROR_UNSUPPORTED);

        CHECK(DCP_DecimalIntegralFromBits(&decoded, DCP_DECIMAL_FORMAT_BFLOAT_16, 0xFFFFUL) ==
              DCP_OK);
        CHECK(DCP_DecimalIntegralEquals(&decoded, &integral) == DCP_FALSE);

        integral.isNegative = DCP_FALSE;
        integral.exponentValue = 1;
        integral.mantissaValue = 1;
        integral.format = DCP_DECIMAL_FORMAT_IEEE_754_QUADRUPLE_128;
        CHECK(DCP_DecimalInitFromIntegral(&value, &integral) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_DecimalWrite(output, &value) == DCP_ERROR_UNSUPPORTED);
        DCP_DestroyBitOutput(output);
        CHECK(DCP_DecimalRead(DCP_NULL, DCP_DECIMAL_FORMAT_IEEE_754_QUADRUPLE_128, &restored) ==
              DCP_ERROR_INVALID_ARGUMENT);

        integral.format = DCP_DECIMAL_FORMAT_IEEE_754_OCTUPLE_256;
        CHECK(DCP_DecimalInitFromIntegral(&value, &integral) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_DecimalWrite(output, &value) == DCP_ERROR_UNSUPPORTED);
        DCP_DestroyBitOutput(output);
        CHECK(DCP_DecimalIntegralFromBits(&decoded, DCP_DECIMAL_FORMAT_IEEE_754_OCTUPLE_256, 0UL) ==
              DCP_ERROR_UNSUPPORTED);
        CHECK(DCP_DecimalIntegralFromBits(&decoded, DCP_DECIMAL_FORMAT_IEEE_754_QUADRUPLE_128,
                                          0UL) == DCP_ERROR_UNSUPPORTED);

        byteCount = 0;
        CHECK(bitsToBytes("10101010", bytes, sizeof(bytes), &byteCount) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitInput(&input, bytes, byteCount) == DCP_OK);
        CHECK(DCP_DecimalRead(input, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64, &restored) ==
              DCP_ERROR_TRUNCATED_INPUT);
        DCP_DestroyBitInput(input);
    }

    {
        DCP_Decimal value;
        DCP_Decimal restored;
        DCP_DecimalIntegral integral;
        DCP_BitOutput *output;
        double converted;

        DCP_DecimalInit(&value);
        CHECK(value.integral.format == DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64);
        CHECK(value.integral.isNegative == DCP_FALSE);
        CHECK(value.integral.exponentValue == 0);
        CHECK(value.integral.mantissaValue == 0);
        CHECK(DCP_DecimalToDouble(&value, &converted) == DCP_OK);
        CHECK(converted == 0.0);

        integral.isNegative = DCP_FALSE;
        integral.exponentValue = 32;
        integral.mantissaValue = 0;
        integral.format = DCP_DECIMAL_FORMAT_IEEE_754_HALF_16;
        CHECK(DCP_DecimalInitFromIntegral(&value, &integral) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_DecimalWrite(output, &value) == DCP_ERROR_OVERFLOW);
        DCP_DestroyBitOutput(output);

        integral.exponentValue = 0;
        integral.mantissaValue = 1024;
        CHECK(DCP_DecimalInitFromIntegral(&value, &integral) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_DecimalWrite(output, &value) == DCP_ERROR_OVERFLOW);
        DCP_DestroyBitOutput(output);

        integral.format = (DCP_DecimalFormat)99;
        CHECK(DCP_DecimalInitFromIntegral(&value, &integral) == DCP_OK);
        CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
        CHECK(DCP_DecimalWrite(output, &value) == DCP_ERROR_INVALID_ARGUMENT);
        DCP_DestroyBitOutput(output);

        CHECK(DCP_DecimalInitFromIntegral(DCP_NULL, &integral) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_DecimalInitFromIntegral(&value, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_DecimalInitFromDouble(DCP_NULL, 0.0) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_DecimalInitFromFloat(DCP_NULL, 0.0f) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_DecimalToDouble(DCP_NULL, &converted) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_DecimalToDouble(&value, DCP_NULL) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_DecimalWrite(DCP_NULL, &value) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_DecimalRead(DCP_NULL, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64, &restored) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_DecimalRead(DCP_NULL, (DCP_DecimalFormat)99, &restored) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_DecimalIntegralFromBits(DCP_NULL, DCP_DECIMAL_FORMAT_BFLOAT_16, 0) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_DecimalIntegralFromBits(&integral, (DCP_DecimalFormat)99, 0) ==
              DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_DecimalIntegralFromDouble(DCP_NULL, 0.0) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_DecimalIntegralFromFloat(DCP_NULL, 0.0f) == DCP_ERROR_INVALID_ARGUMENT);
        CHECK(DCP_DecimalIntegralEquals(DCP_NULL, &integral) == DCP_FALSE);
        CHECK(DCP_DecimalEquals(DCP_NULL, &value) == DCP_FALSE);
        DCP_DecimalInit(DCP_NULL);
    }
}

int main(void)
{
    testBigUnsigned();
    testBigInteger();
    testBigDecimal();
    testDecimal();
    if (gFailures != 0)
    {
        printf("%d failure(s)\n", gFailures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
