#include "dcp/dcp.h"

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

static void checkGammaGolden(dcpU64 value, const char *bits)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;
    dcpU32 size;
    DCP_Status status;

    CHECK(DCP_EliasGammaSize(value, &size) == DCP_OK);
    CHECK(size == (dcpU32)strlen(bits));
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_EliasGammaWrite(output, value) == DCP_OK);
    CHECK(outputMatchesBits(output, bits));
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    status = DCP_EliasGammaRead(input, &restored);
    CHECK(status == DCP_OK);
    CHECK(restored == value);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void checkDeltaGolden(dcpU64 value, const char *bits)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;
    dcpU32 size;

    CHECK(DCP_EliasDeltaSize(value, &size) == DCP_OK);
    CHECK(size == (dcpU32)strlen(bits));
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_EliasDeltaWrite(output, value) == DCP_OK);
    CHECK(outputMatchesBits(output, bits));
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_EliasDeltaRead(input, &restored) == DCP_OK);
    CHECK(restored == value);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void checkOmegaGolden(dcpU64 value, const char *bits)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;
    dcpU32 size;

    CHECK(DCP_EliasOmegaSize(value, &size) == DCP_OK);
    CHECK(size == (dcpU32)strlen(bits));
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_EliasOmegaWrite(output, value) == DCP_OK);
    CHECK(outputMatchesBits(output, bits));
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_EliasOmegaRead(input, &restored) == DCP_OK);
    CHECK(restored == value);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void checkGolombGolden(dcpU64 value, dcpU64 parameter, const char *bits)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;
    dcpU32 size;

    CHECK(DCP_GolombIntegerSize(value, parameter, &size) == DCP_OK);
    CHECK(size == (dcpU32)strlen(bits));
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_GolombIntegerWrite(output, parameter, value) == DCP_OK);
    CHECK(outputMatchesBits(output, bits));
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_GolombIntegerRead(input, parameter, &restored) == DCP_OK);
    CHECK(restored == value);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void checkGammaGolombGolden(dcpU64 value, dcpU64 parameter, const char *bits)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;
    dcpU32 size;

    CHECK(DCP_GammaGolombIntegerSize(value, parameter, &size) == DCP_OK);
    CHECK(size == (dcpU32)strlen(bits));
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_GammaGolombIntegerWrite(output, parameter, value) == DCP_OK);
    CHECK(outputMatchesBits(output, bits));
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_GammaGolombIntegerRead(input, parameter, &restored) == DCP_OK);
    CHECK(restored == value);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void checkRiceGolden(dcpU64 value, dcpU32 parameter, const char *bits)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;
    dcpU32 size;

    CHECK(DCP_RiceIntegerSize(value, parameter, &size) == DCP_OK);
    CHECK(size == (dcpU32)strlen(bits));
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_RiceIntegerWrite(output, parameter, value) == DCP_OK);
    CHECK(outputMatchesBits(output, bits));
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_RiceIntegerRead(input, parameter, &restored) == DCP_OK);
    CHECK(restored == value);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void checkExponentialGolden(dcpU64 value, dcpU32 parameter, const char *bits)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;
    dcpU32 size;

    CHECK(DCP_ExponentialGolombIntegerSize(value, parameter, &size) == DCP_OK);
    CHECK(size == (dcpU32)strlen(bits));
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ExponentialGolombIntegerWrite(output, parameter, value) == DCP_OK);
    CHECK(outputMatchesBits(output, bits));
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_ExponentialGolombIntegerRead(input, parameter, &restored) == DCP_OK);
    CHECK(restored == value);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void testBooleanAndFixedWidth(void)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpBool booleanValue;
    dcpU64 unsignedValue;
    dcpI64 signedValue;

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BooleanWrite(output, DCP_TRUE) == DCP_OK);
    CHECK(DCP_BooleanWrite(output, DCP_FALSE) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 4, 0xA) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 8, 0x55) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(
              output, 64, (((dcpU64)0x01234567UL << 32) | (dcpU64)0x89ABCDEFUL)) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_BooleanRead(input, &booleanValue) == DCP_OK);
    CHECK(booleanValue == DCP_TRUE);
    CHECK(DCP_BooleanRead(input, &booleanValue) == DCP_OK);
    CHECK(booleanValue == DCP_FALSE);
    CHECK(DCP_UnsignedIntegerRead(input, 4, &unsignedValue) == DCP_OK);
    CHECK(unsignedValue == 0xA);
    CHECK(DCP_UnsignedIntegerRead(input, 8, &unsignedValue) == DCP_OK);
    CHECK(unsignedValue == 0x55);
    CHECK(DCP_UnsignedIntegerRead(input, 64, &unsignedValue) == DCP_OK);
    CHECK(unsignedValue == (((dcpU64)0x01234567UL << 32) | (dcpU64)0x89ABCDEFUL));
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_IntegerWrite(output, 4, -7) == DCP_OK);
    CHECK(DCP_IntegerWrite(output, 4, 7) == DCP_OK);
    CHECK(DCP_IntegerWrite(output, 4, 0) == DCP_OK);
    CHECK(DCP_IntegerWrite(output, 4, 8) == DCP_ERROR_OVERFLOW);
    CHECK(DCP_UnsignedIntegerWrite(output, 4, 16) == DCP_ERROR_OVERFLOW);
    CHECK(DCP_IntegerWrite(output, 1, 0) == DCP_OK);
    CHECK(DCP_IntegerWrite(output, 1, -1) == DCP_ERROR_OVERFLOW);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_IntegerRead(input, 4, &signedValue) == DCP_OK);
    CHECK(signedValue == -7);
    CHECK(DCP_IntegerRead(input, 4, &signedValue) == DCP_OK);
    CHECK(signedValue == 7);
    CHECK(DCP_IntegerRead(input, 4, &signedValue) == DCP_OK);
    CHECK(signedValue == 0);
    CHECK(DCP_IntegerRead(input, 1, &signedValue) == DCP_OK);
    CHECK(signedValue == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 0, 0) == DCP_OK);
    CHECK(DCP_UnsignedIntegerWrite(output, 0, 1) == DCP_ERROR_OVERFLOW);
    CHECK(DCP_UnsignedIntegerWrite(output, 65, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_IntegerWrite(output, 0, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_IntegerWrite(output, 65, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_UnsignedIntegerWrite(output, 64, DCP_U64_MAX) == DCP_OK);
    DCP_DestroyBitOutput(output);
}

static void testUnary(void)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU32 value;
    dcpU32 size;

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_UnaryIntegerWrite(output, 0) == DCP_OK);
    CHECK(DCP_UnaryIntegerWrite(output, 4) == DCP_OK);
    CHECK(DCP_UnaryIntegerWrite(output, 2) == DCP_OK);
    CHECK(DCP_UnaryIntegerWrite(output, DCP_UNARY_INTEGER_MAXIMUM_REASONABLE_VALUE + 1) ==
          DCP_ERROR_OVERFLOW);
    CHECK(outputMatchesBits(output, "011110110"));
    CHECK(DCP_UnaryIntegerSize(4, &size) == DCP_OK);
    CHECK(size == 5);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_UnaryIntegerRead(input, &value) == DCP_OK);
    CHECK(value == 0);
    CHECK(DCP_UnaryIntegerRead(input, &value) == DCP_OK);
    CHECK(value == 4);
    CHECK(DCP_UnaryIntegerRead(input, &value) == DCP_OK);
    CHECK(value == 2);
    CHECK(DCP_UnaryIntegerRead(input, &value) == DCP_OK);
    CHECK(value == 0);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void testElias(void)
{
    dcpU64 value;
    dcpU32 index;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;
    dcpU64 maxValue;
    dcpU32 size;

    checkGammaGolden(0, "1");
    checkGammaGolden(1, "010");
    checkGammaGolden(2, "011");
    checkGammaGolden(3, "00100");
    checkGammaGolden(4, "00101");
    checkGammaGolden(5, "00110");
    checkGammaGolden(6, "00111");
    checkGammaGolden(7, "0001000");
    checkGammaGolden(8, "0001001");
    checkGammaGolden(15, "000010000");

    checkDeltaGolden(0, "1");
    checkDeltaGolden(1, "0100");
    checkDeltaGolden(2, "0101");
    checkDeltaGolden(3, "01100");
    checkDeltaGolden(4, "01101");
    checkDeltaGolden(5, "01110");
    checkDeltaGolden(6, "01111");
    checkDeltaGolden(7, "00100000");
    checkDeltaGolden(8, "00100001");

    checkOmegaGolden(0, "0");
    checkOmegaGolden(1, "100");
    checkOmegaGolden(2, "110");
    checkOmegaGolden(3, "101000");
    checkOmegaGolden(4, "101010");
    checkOmegaGolden(5, "101100");
    checkOmegaGolden(6, "101110");
    checkOmegaGolden(7, "1110000");
    checkOmegaGolden(8, "1110010");

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    for (index = 0; index <= 200; index++)
    {
        value = (dcpU64)index * 37 + 1;
        CHECK(DCP_EliasGammaWrite(output, value) == DCP_OK);
        CHECK(DCP_EliasDeltaWrite(output, value) == DCP_OK);
        CHECK(DCP_EliasOmegaWrite(output, value) == DCP_OK);
    }
    CHECK(DCP_EliasGammaWrite(output, DCP_U64_MAX) == DCP_OK);
    CHECK(DCP_EliasDeltaWrite(output, DCP_U64_MAX) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    for (index = 0; index <= 200; index++)
    {
        value = (dcpU64)index * 37 + 1;
        CHECK(DCP_EliasGammaRead(input, &restored) == DCP_OK);
        CHECK(restored == value);
        CHECK(DCP_EliasDeltaRead(input, &restored) == DCP_OK);
        CHECK(restored == value);
        CHECK(DCP_EliasOmegaRead(input, &restored) == DCP_OK);
        CHECK(restored == value);
    }
    CHECK(DCP_EliasGammaRead(input, &restored) == DCP_OK);
    CHECK(restored == DCP_U64_MAX);
    CHECK(DCP_EliasDeltaRead(input, &restored) == DCP_OK);
    CHECK(restored == DCP_U64_MAX);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_EliasGammaSize(DCP_U64_MAX, &size) == DCP_OK);
    CHECK(size == 129);
    CHECK(DCP_EliasDeltaSize(DCP_U64_MAX, &size) == DCP_OK);
    CHECK(size == 77);
    maxValue = DCP_U64_MAX - 1;
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_EliasOmegaWrite(output, DCP_U64_MAX) == DCP_ERROR_OVERFLOW);
    CHECK(DCP_EliasOmegaWrite(output, maxValue) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_EliasOmegaRead(input, &restored) == DCP_OK);
    CHECK(restored == maxValue);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void testGolombFamily(void)
{
    dcpU32 index;
    dcpU32 parameter;
    dcpU32 k;
    dcpU64 restored;
    dcpU64 value;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU32 size;
    dcpU32 nextParameter;

    checkGolombGolden(0, 3, "00");
    checkGolombGolden(1, 3, "010");
    checkGolombGolden(2, 3, "011");
    checkGolombGolden(3, 3, "100");
    checkGolombGolden(4, 3, "1010");
    checkGolombGolden(5, 3, "1011");
    checkGolombGolden(0, 4, "000");
    checkGolombGolden(1, 4, "001");
    checkGolombGolden(3, 4, "011");
    checkGolombGolden(4, 4, "1000");
    checkGolombGolden(12, 4, "111000");

    checkGammaGolombGolden(0, 3, "10");
    checkGammaGolombGolden(1, 3, "110");
    checkGammaGolombGolden(2, 3, "111");
    checkGammaGolombGolden(3, 3, "0100");
    checkGammaGolombGolden(4, 3, "01010");
    checkGammaGolombGolden(5, 3, "01011");

    checkExponentialGolden(0, 0, "1");
    checkExponentialGolden(1, 0, "010");
    checkExponentialGolden(2, 0, "011");
    checkExponentialGolden(0, 1, "10");
    checkExponentialGolden(1, 1, "11");
    checkExponentialGolden(2, 1, "0100");
    checkExponentialGolden(3, 1, "0101");
    checkExponentialGolden(4, 1, "0110");
    checkExponentialGolden(6, 1, "001000");
    checkExponentialGolden(7, 1, "001001");

    checkRiceGolden(0, 0, "0");
    checkRiceGolden(1, 0, "10");
    checkRiceGolden(2, 0, "110");
    checkRiceGolden(0, 2, "000");
    checkRiceGolden(1, 2, "001");
    checkRiceGolden(2, 2, "010");
    checkRiceGolden(3, 2, "011");
    checkRiceGolden(4, 2, "1000");
    checkRiceGolden(5, 2, "1001");
    checkRiceGolden(8, 2, "11000");

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    for (index = 0; index <= 100; index++)
    {
        value = (dcpU64)index * 13;
        for (parameter = 1; parameter <= 8; parameter++)
        {
            CHECK(DCP_GolombIntegerWrite(output, parameter, value) == DCP_OK);
            CHECK(DCP_GammaGolombIntegerWrite(output, parameter, value) == DCP_OK);
            CHECK(DCP_GolombIntegerSize(value, parameter, &size) == DCP_OK);
            CHECK(size > 0);
            CHECK(DCP_GammaGolombIntegerSize(value, parameter, &size) == DCP_OK);
            CHECK(size > 0);
        }
        for (k = 0; k <= 4; k++)
        {
            CHECK(DCP_RiceIntegerWrite(output, k, value) == DCP_OK);
            CHECK(DCP_ExponentialGolombIntegerWrite(output, k, value) == DCP_OK);
            CHECK(DCP_AdaptiveRiceIntegerWrite(output, k, value, &nextParameter) == DCP_OK);
            CHECK(nextParameter <= 60 || k > 60);
            CHECK(DCP_RiceIntegerSize(value, k, &size) == DCP_OK);
            CHECK(size > 0);
            CHECK(DCP_ExponentialGolombIntegerSize(value, k, &size) == DCP_OK);
            CHECK(size > 0);
            CHECK(DCP_AdaptiveRiceIntegerSize(value, k, &size) == DCP_OK);
            CHECK(size > 0);
        }
    }
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    for (index = 0; index <= 100; index++)
    {
        value = (dcpU64)index * 13;
        for (parameter = 1; parameter <= 8; parameter++)
        {
            CHECK(DCP_GolombIntegerRead(input, parameter, &restored) == DCP_OK);
            CHECK(restored == value);
            CHECK(DCP_GammaGolombIntegerRead(input, parameter, &restored) == DCP_OK);
            CHECK(restored == value);
        }
        for (k = 0; k <= 4; k++)
        {
            CHECK(DCP_RiceIntegerRead(input, k, &restored) == DCP_OK);
            CHECK(restored == value);
            CHECK(DCP_ExponentialGolombIntegerRead(input, k, &restored) == DCP_OK);
            CHECK(restored == value);
            CHECK(DCP_AdaptiveRiceIntegerRead(input, k, &restored, &nextParameter) == DCP_OK);
            CHECK(restored == value);
        }
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_GolombIntegerWrite(output, 0, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_GammaGolombIntegerWrite(output, 0, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RiceIntegerWrite(output, 64, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ExponentialGolombIntegerWrite(output, 64, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_AdaptiveRiceIntegerWrite(output, 64, 0, &nextParameter) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_GolombIntegerSize(0, 0, &size) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_DestroyBitOutput(output);
}

static void testAdaptiveRiceSequence(void)
{
    static const dcpU64 values[] = {0, 1, 2, 7, 8, 0, 0};
    static const dcpU32 expectedNext[] = {0, 0, 0, 1, 1, 0, 0};
    static const char *expectedCodes[] = {"1", "010", "011", "0001000", "001010", "10", "1"};
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU32 k;
    dcpU32 index;
    dcpU32 nextParameter;
    dcpU64 restored;

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    k = 0;
    for (index = 0; index < 7; index++)
    {
        DCP_BitOutput *single;
        CHECK(DCP_CreateByteArrayBitOutput(&single, DCP_NULL) == DCP_OK);
        CHECK(DCP_AdaptiveRiceIntegerWrite(single, k, values[index], &nextParameter) == DCP_OK);
        CHECK(nextParameter == expectedNext[index]);
        CHECK(outputMatchesBits(single, expectedCodes[index]));
        DCP_DestroyBitOutput(single);
        CHECK(DCP_AdaptiveRiceIntegerWrite(output, k, values[index], &nextParameter) == DCP_OK);
        k = nextParameter;
    }
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    k = 0;
    for (index = 0; index < 7; index++)
    {
        CHECK(DCP_AdaptiveRiceIntegerRead(input, k, &restored, &nextParameter) == DCP_OK);
        CHECK(restored == values[index]);
        CHECK(nextParameter == expectedNext[index]);
        k = nextParameter;
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void testZigZagAndVarint(void)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 unsignedValue;
    dcpI64 signedValue;

    CHECK(DCP_ZigZagEncode32(0) == 0);
    CHECK(DCP_ZigZagEncode32(-1) == 1);
    CHECK(DCP_ZigZagEncode32(1) == 2);
    CHECK(DCP_ZigZagEncode32(-2) == 3);
    CHECK(DCP_ZigZagDecode32(3) == -2);
    CHECK(DCP_ZigZagEncode64(0) == 0);
    CHECK(DCP_ZigZagEncode64(-1) == 1);
    CHECK(DCP_ZigZagEncode64(1) == 2);
    CHECK(DCP_ZigZagDecode64(2) == 1);
    CHECK(DCP_ZigZagDecode64(1) == -1);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_Base128VarintWriteUnsigned(output, 0) == DCP_OK);
    CHECK(DCP_Base128VarintWriteUnsigned(output, 127) == DCP_OK);
    CHECK(DCP_Base128VarintWriteUnsigned(output, 128) == DCP_OK);
    CHECK(DCP_Base128VarintWriteUnsigned(output, 300) == DCP_OK);
    CHECK(DCP_Base128VarintWriteUnsigned(output, 16384) == DCP_OK);
    CHECK(DCP_Base128VarintWriteUnsigned(output, DCP_U64_MAX) == DCP_OK);
    CHECK(DCP_Base128VarintWriteSigned(output, -1) == DCP_OK);
    CHECK(DCP_Base128VarintWriteSigned(output, 0) == DCP_OK);
    CHECK(DCP_Base128VarintWriteSigned(output, 1) == DCP_OK);
    CHECK(DCP_Base128VarintWriteSigned(output, -2) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_Base128VarintReadUnsigned(input, &unsignedValue) == DCP_OK);
    CHECK(unsignedValue == 0);
    CHECK(DCP_Base128VarintReadUnsigned(input, &unsignedValue) == DCP_OK);
    CHECK(unsignedValue == 127);
    CHECK(DCP_Base128VarintReadUnsigned(input, &unsignedValue) == DCP_OK);
    CHECK(unsignedValue == 128);
    CHECK(DCP_Base128VarintReadUnsigned(input, &unsignedValue) == DCP_OK);
    CHECK(unsignedValue == 300);
    CHECK(DCP_Base128VarintReadUnsigned(input, &unsignedValue) == DCP_OK);
    CHECK(unsignedValue == 16384);
    CHECK(DCP_Base128VarintReadUnsigned(input, &unsignedValue) == DCP_OK);
    CHECK(unsignedValue == DCP_U64_MAX);
    CHECK(DCP_Base128VarintReadSigned(input, &signedValue) == DCP_OK);
    CHECK(signedValue == -1);
    CHECK(DCP_Base128VarintReadSigned(input, &signedValue) == DCP_OK);
    CHECK(signedValue == 0);
    CHECK(DCP_Base128VarintReadSigned(input, &signedValue) == DCP_OK);
    CHECK(signedValue == 1);
    CHECK(DCP_Base128VarintReadSigned(input, &signedValue) == DCP_OK);
    CHECK(signedValue == -2);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    {
        static const dcpU8 malformed[] = {0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
                                          0x80, 0x80, 0x80, 0x80, 0x01};
        CHECK(DCP_CreateByteArrayBitInput(&input, malformed, sizeof(malformed)) == DCP_OK);
        CHECK(DCP_Base128VarintReadUnsigned(input, &unsignedValue) == DCP_ERROR_OVERFLOW);
        DCP_DestroyBitInput(input);
    }
    {
        static const dcpU8 overflowLast[] = {0x80, 0x80, 0x80, 0x80, 0x80,
                                             0x80, 0x80, 0x80, 0x80, 0x02};
        CHECK(DCP_CreateByteArrayBitInput(&input, overflowLast, sizeof(overflowLast)) == DCP_OK);
        CHECK(DCP_Base128VarintReadUnsigned(input, &unsignedValue) == DCP_ERROR_OVERFLOW);
        DCP_DestroyBitInput(input);
    }
}

int main(void)
{
    testBooleanAndFixedWidth();
    testUnary();
    testElias();
    testGolombFamily();
    testAdaptiveRiceSequence();
    testZigZagAndVarint();

    if (gFailures != 0)
    {
        printf("%d primitive test(s) failed\n", gFailures);
        return 1;
    }
    printf("all primitive tests passed\n");
    return 0;
}
