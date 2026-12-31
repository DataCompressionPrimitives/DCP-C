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

static void checkFibonacci(dcpU64 value, const char *bits)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;
    dcpU32 size;

    CHECK(DCP_FibonacciSize(value, &size) == DCP_OK);
    CHECK(size == (dcpU32)strlen(bits));
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_FibonacciWrite(output, value) == DCP_OK);
    CHECK(outputMatchesBits(output, bits));
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_FibonacciRead(input, &restored) == DCP_OK);
    CHECK(restored == value);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void checkEvenRodeh(dcpU64 value, const char *bits)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;
    dcpU32 size;

    CHECK(DCP_EvenRodehSize(value, &size) == DCP_OK);
    CHECK(size == (dcpU32)strlen(bits));
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_EvenRodehWrite(output, value) == DCP_OK);
    CHECK(outputMatchesBits(output, bits));
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_EvenRodehRead(input, &restored) == DCP_OK);
    CHECK(restored == value);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void checkLevenstein(dcpU64 value, const char *bits)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;
    dcpU32 size;

    CHECK(DCP_LevensteinSize(value, &size) == DCP_OK);
    CHECK(size == (dcpU32)strlen(bits));
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_LevensteinWrite(output, value) == DCP_OK);
    CHECK(outputMatchesBits(output, bits));
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_LevensteinRead(input, &restored) == DCP_OK);
    CHECK(restored == value);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void checkComma(dcpU64 value, dcpU32 chunk, const char *bits)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;
    dcpU32 size;

    CHECK(DCP_CommaSize(value, chunk, &size) == DCP_OK);
    CHECK(size == (dcpU32)strlen(bits));
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_CommaWrite(output, chunk, value) == DCP_OK);
    CHECK(outputMatchesBits(output, bits));
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_CommaRead(input, chunk, &restored) == DCP_OK);
    CHECK(restored == value);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void checkTaboo(dcpU64 value, dcpU32 bits, dcpU64 pattern, const char *expected)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;
    dcpU32 size;

    CHECK(DCP_TabooSize(value, bits, pattern, &size) == DCP_OK);
    CHECK(size == (dcpU32)strlen(expected));
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_TabooWrite(output, bits, pattern, value) == DCP_OK);
    CHECK(outputMatchesBits(output, expected));
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_TabooRead(input, bits, pattern, &restored) == DCP_OK);
    CHECK(restored == value);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void checkEscape(dcpU64 value, const dcpU32 *blocks, dcpU32 blockCount, const char *expected)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;
    dcpU32 size;

    CHECK(DCP_EscapeSize(value, blocks, blockCount, &size) == DCP_OK);
    CHECK(size == (dcpU32)strlen(expected));
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_EscapeWrite(output, blocks, blockCount, value) == DCP_OK);
    CHECK(outputMatchesBits(output, expected));
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_EscapeRead(input, blocks, blockCount, &restored) == DCP_OK);
    CHECK(restored == value);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void checkStartStop(dcpU64 value, const dcpU32 *steps, dcpU32 count, const char *expected)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;
    dcpU32 size;

    CHECK(DCP_StartStopSize(value, steps, count, &size) == DCP_OK);
    CHECK(size == (dcpU32)strlen(expected));
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_StartStopWrite(output, steps, count, value) == DCP_OK);
    CHECK(outputMatchesBits(output, expected));
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_StartStopRead(input, steps, count, &restored) == DCP_OK);
    CHECK(restored == value);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void checkBoldi(dcpU64 value, dcpU32 parameter, const char *expected)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;
    dcpU32 size;

    CHECK(DCP_BoldiVignaSize(value, parameter, &size) == DCP_OK);
    CHECK(size == (dcpU32)strlen(expected));
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BoldiVignaWrite(output, parameter, value) == DCP_OK);
    CHECK(outputMatchesBits(output, expected));
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_BoldiVignaRead(input, parameter, &restored) == DCP_OK);
    CHECK(restored == value);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void testFibonacci(void)
{
    dcpU32 index;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;

    checkFibonacci(0, "11");
    checkFibonacci(1, "011");
    checkFibonacci(2, "0011");
    checkFibonacci(3, "1011");
    checkFibonacci(4, "00011");
    checkFibonacci(5, "10011");
    checkFibonacci(6, "01011");
    checkFibonacci(7, "000011");
    checkFibonacci(8, "100011");

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    for (index = 0; index <= 2000; index++)
    {
        CHECK(DCP_FibonacciWrite(output, (dcpU64)index) == DCP_OK);
    }
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    for (index = 0; index <= 2000; index++)
    {
        CHECK(DCP_FibonacciRead(input, &restored) == DCP_OK);
        CHECK(restored == (dcpU64)index);
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    CHECK(DCP_FibonacciWrite(DCP_NULL, 0) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testEvenRodehLevenstein(void)
{
    dcpU32 index;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;

    checkEvenRodeh(0, "000");
    checkEvenRodeh(1, "001");
    checkEvenRodeh(2, "010");
    checkEvenRodeh(3, "011");
    checkEvenRodeh(4, "1000");
    checkEvenRodeh(5, "1010");
    checkEvenRodeh(6, "1100");
    checkEvenRodeh(7, "1110");
    checkEvenRodeh(8, "10010000");
    checkEvenRodeh(9, "10010010");
    checkEvenRodeh(16, "101100000");

    checkLevenstein(0, "0");
    checkLevenstein(1, "10");
    checkLevenstein(2, "1100");
    checkLevenstein(3, "1101");
    checkLevenstein(4, "1110000");
    checkLevenstein(5, "1110001");
    checkLevenstein(6, "1110010");
    checkLevenstein(7, "1110011");

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    for (index = 0; index <= 2000; index++)
    {
        CHECK(DCP_EvenRodehWrite(output, (dcpU64)index) == DCP_OK);
        CHECK(DCP_LevensteinWrite(output, (dcpU64)index) == DCP_OK);
    }
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    for (index = 0; index <= 2000; index++)
    {
        CHECK(DCP_EvenRodehRead(input, &restored) == DCP_OK);
        CHECK(restored == (dcpU64)index);
        CHECK(DCP_LevensteinRead(input, &restored) == DCP_OK);
        CHECK(restored == (dcpU64)index);
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void testCommaEscape(void)
{
    static const dcpU32 blocks37[] = {3, 7};
    static const dcpU32 block1[] = {1};
    static const dcpU32 blocks111[] = {1, 1, 1};
    static const dcpU32 blocks8832[] = {8, 8, 32};
    dcpU32 index;
    dcpU32 chunk;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;

    checkComma(0, 2, "11");
    checkComma(1, 2, "0111");
    checkComma(2, 2, "1011");
    checkComma(3, 2, "010011");
    checkComma(4, 2, "010111");
    checkComma(8, 2, "101011");
    checkComma(9, 2, "01000011");
    checkComma(64, 2, "1001000111");
    checkComma(0, 1, "1");
    checkComma(1, 1, "01");
    checkComma(2, 1, "001");
    checkComma(0, 8, "11111111");
    checkComma(1, 8, "0000000111111111");

    checkEscape(0, blocks37, 2, "000");
    checkEscape(6, blocks37, 2, "110");
    checkEscape(7, blocks37, 2, "1110000000");
    checkEscape(8, blocks37, 2, "1110000001");
    checkEscape(134, blocks37, 2, "1111111111");
    checkEscape(0, block1, 1, "0");
    checkEscape(1, blocks111, 3, "10");
    checkEscape(3, blocks111, 3, "111");

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    for (index = 0; index <= 500; index++)
    {
        for (chunk = 1; chunk <= 8; chunk++)
        {
            CHECK(DCP_CommaWrite(output, chunk, (dcpU64)index) == DCP_OK);
        }
    }
    for (index = 0; index <= 500; index++)
    {
        CHECK(DCP_EscapeWrite(output, blocks8832, 3, (dcpU64)index) == DCP_OK);
    }
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    for (index = 0; index <= 500; index++)
    {
        for (chunk = 1; chunk <= 8; chunk++)
        {
            CHECK(DCP_CommaRead(input, chunk, &restored) == DCP_OK);
            CHECK(restored == (dcpU64)index);
        }
    }
    for (index = 0; index <= 500; index++)
    {
        CHECK(DCP_EscapeRead(input, blocks8832, 3, &restored) == DCP_OK);
        CHECK(restored == (dcpU64)index);
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void testTaboo(void)
{
    dcpU32 value;
    dcpU32 pattern;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;

    checkTaboo(0, 2, 2, "10");
    checkTaboo(1, 2, 2, "0010");
    checkTaboo(2, 2, 2, "0110");
    checkTaboo(3, 2, 2, "1110");
    checkTaboo(4, 2, 2, "000010");
    checkTaboo(0, 2, 3, "11");
    checkTaboo(1, 2, 3, "0011");
    checkTaboo(2, 2, 3, "0111");
    checkTaboo(3, 2, 3, "1011");
    checkTaboo(4, 2, 3, "000011");
    checkTaboo(0, 2, 0, "00");
    checkTaboo(1, 2, 0, "0100");
    checkTaboo(2, 2, 0, "1000");
    checkTaboo(3, 1, 1, "0001");
    checkTaboo(3, 1, 0, "1110");

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    for (value = 0; value <= 100; value++)
    {
        for (pattern = 1; pattern <= 6; pattern++)
        {
            CHECK(DCP_TabooWrite(output, 3, (dcpU64)pattern, (dcpU64)value) == DCP_OK);
        }
    }
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    for (value = 0; value <= 100; value++)
    {
        for (pattern = 1; pattern <= 6; pattern++)
        {
            CHECK(DCP_TabooRead(input, 3, (dcpU64)pattern, &restored) == DCP_OK);
            CHECK(restored == (dcpU64)value);
        }
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void testStartStopAndBoldi(void)
{
    static const dcpU32 steps23[] = {2, 3};
    static const dcpU32 steps222[] = {2, 2, 2};
    static const dcpU32 steps2[] = {2};
    static const dcpU32 steps3[] = {3};
    dcpU32 index;
    dcpU32 k;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 restored;

    checkStartStop(0, steps23, 2, "100");
    checkStartStop(3, steps23, 2, "111");
    checkStartStop(4, steps23, 2, "000000");
    checkStartStop(35, steps23, 2, "011111");
    checkStartStop(5, steps222, 3, "010001");
    checkStartStop(20, steps222, 3, "00000000");
    checkStartStop(2, steps2, 1, "10");

    checkBoldi(0, 2, "10");
    checkBoldi(1, 2, "110");
    checkBoldi(2, 2, "111");
    checkBoldi(3, 2, "01000");
    checkBoldi(4, 2, "01001");
    checkBoldi(5, 2, "01010");
    checkBoldi(6, 2, "01011");
    checkBoldi(7, 2, "011000");
    checkBoldi(8, 2, "011001");
    checkBoldi(0, 3, "100");
    checkBoldi(1, 3, "1010");
    checkBoldi(2, 3, "1011");
    checkBoldi(3, 3, "1100");

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    for (index = 0; index <= 83; index++)
    {
        CHECK(DCP_StartStopWrite(output, steps222, 3, (dcpU64)index) == DCP_OK);
    }
    for (index = 0; index <= 200; index++)
    {
        for (k = 1; k <= 15; k++)
        {
            CHECK(DCP_BoldiVignaWrite(output, k, (dcpU64)index) == DCP_OK);
        }
    }
    CHECK(DCP_StartStopWrite(output, steps3, 1, 7) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    for (index = 0; index <= 83; index++)
    {
        CHECK(DCP_StartStopRead(input, steps222, 3, &restored) == DCP_OK);
        CHECK(restored == (dcpU64)index);
    }
    for (index = 0; index <= 200; index++)
    {
        for (k = 1; k <= 15; k++)
        {
            CHECK(DCP_BoldiVignaRead(input, k, &restored) == DCP_OK);
            CHECK(restored == (dcpU64)index);
        }
    }
    CHECK(DCP_StartStopRead(input, steps3, 1, &restored) == DCP_OK);
    CHECK(restored == 7);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CommaWrite(DCP_NULL, 0, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_BoldiVignaWrite(DCP_NULL, 0, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_EscapeWrite(DCP_NULL, steps23, 0, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_StartStopWrite(DCP_NULL, steps23, 0, 0) == DCP_ERROR_INVALID_ARGUMENT);
}

int main(void)
{
    testFibonacci();
    testEvenRodehLevenstein();
    testCommaEscape();
    testTaboo();
    testStartStopAndBoldi();

    if (gFailures != 0)
    {
        printf("%d extra primitive test(s) failed\n", gFailures);
        return 1;
    }
    printf("all extra primitive tests passed\n");
    return 0;
}
