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

static void testBitAndBuffer(void)
{
    DCP_Bit bit;
    DCP_BitBuffer *buffer;
    DCP_BitBuffer *sub;
    DCP_BitBuffer *joined;
    char text[32];
    dcpSize length;
    dcpU32 digits;
    dcpU32 bits;
    dcpU64 maximum;

    bit = DCP_BitFromInt(1);
    CHECK(DCP_BitValue(bit) == DCP_TRUE);
    CHECK(DCP_BitIntValue(bit) == 1);
    CHECK(DCP_BitCharValue(bit) == '1');
    CHECK(DCP_BitFromBool(DCP_FALSE).value == 0);
    CHECK(DCP_BitFromString("1").value == 1);
    CHECK(DCP_BitFromString("0").value == 0);
    CHECK(DCP_BitFromChar('1', &bit) == DCP_OK);
    CHECK(DCP_BitFromChar('2', &bit) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_BitBufferCreateFromString(&buffer, "1011", DCP_NULL) == DCP_OK);
    CHECK(DCP_BitBufferSizeInBits(buffer) == 4);
    CHECK(DCP_BitBufferGet(buffer, 0, &bit) == DCP_OK && DCP_BitValue(bit) == DCP_TRUE);
    CHECK(DCP_BitBufferGet(buffer, 1, &bit) == DCP_OK && DCP_BitValue(bit) == DCP_FALSE);
    CHECK(DCP_BitBufferSet(buffer, 1, DCP_BitFromInt(1)) == DCP_OK);
    CHECK(DCP_BitBufferToString(buffer, text, sizeof(text), &length) == DCP_OK);
    CHECK(length == 4 && strcmp(text, "1111") == 0);
    CHECK(DCP_BitBufferSubBuffer(buffer, 1, 3, &sub, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitBufferToString(sub, text, sizeof(text), &length) == DCP_OK);
    CHECK(strcmp(text, "11") == 0);
    CHECK(DCP_BitBufferAppend(buffer, sub, &joined, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitBufferSizeInBits(joined) == 6);
    DCP_BitBufferDestroy(joined);
    DCP_BitBufferDestroy(sub);
    DCP_BitBufferDestroy(buffer);

    CHECK(DCP_EntropyDigitsToHold(0, 10, &digits) == DCP_OK && digits == 1);
    CHECK(DCP_EntropyDigitsToHold(999, 10, &digits) == DCP_OK && digits == 3);
    CHECK(DCP_EntropyBitsToHoldU64(255, &bits) == DCP_OK && bits == 8);
    CHECK(DCP_EntropyBitsToHold(-7, &bits) == DCP_OK && bits == 4);
    CHECK(DCP_EntropyMaximumValue(8, &maximum) == DCP_OK && maximum == 255);
    CHECK(DCP_EntropyMaximumValue(64, &maximum) == DCP_OK && maximum == DCP_U64_MAX);
}

static void testEntropyModels(void)
{
    DCP_AdaptiveFrequencyModel *model;
    dcpU32 frequencies[256];
    dcpU32 cumulative[256];
    dcpU64 counts[256];
    dcpU32 symbol;
    dcpU32 value;

    CHECK(DCP_AdaptiveFrequencyModelCreate(&model, DCP_NULL) == DCP_OK);
    CHECK(DCP_AdaptiveFrequencyModelTotal(model) == 256);
    CHECK(DCP_AdaptiveFrequencyModelFrequency(model, 65) == 1);
    CHECK(DCP_AdaptiveFrequencyModelCumulative(model, 65) == 65);
    CHECK(DCP_AdaptiveFrequencyModelSymbolFor(model, 0, &symbol) == DCP_OK && symbol == 0);
    CHECK(DCP_AdaptiveFrequencyModelUpdate(model, 65) == DCP_OK);
    CHECK(DCP_AdaptiveFrequencyModelTotal(model) == 257);
    CHECK(DCP_AdaptiveFrequencyModelFrequency(model, 65) == 2);
    DCP_AdaptiveFrequencyModelDestroy(model);

    for (symbol = 0; symbol < 256U; symbol++)
    {
        counts[symbol] = 0;
    }
    counts[65] = 1;
    counts[66] = 3;
    CHECK(DCP_AnsFrequencyNormalize(counts, 4, frequencies) == DCP_OK);
    CHECK(frequencies[65] + frequencies[66] == DCP_ANS_TOTAL_FREQUENCY);
    CHECK(DCP_AnsFrequencyCumulative(frequencies, cumulative) == DCP_OK);
    CHECK(cumulative[0] == 0);
    CHECK(cumulative[255] == DCP_ANS_TOTAL_FREQUENCY - frequencies[255]);
    (void)value;
}

static void testArithmeticEngine(void)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    DCP_ArithmeticEncoder *encoder;
    DCP_ArithmeticDecoder *decoder;
    dcpU64 value;
    dcpU64 total;
    dcpU32 i;

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ArithmeticEncoderCreate(&encoder, output, DCP_NULL) == DCP_OK);
    for (i = 0; i < 64U; i++)
    {
        CHECK(DCP_ArithmeticEncoderEncode(encoder, (i & 1U) ? 1U : 0U, (i & 1U) ? 2U : 1U, 2U) ==
              DCP_OK);
    }
    CHECK(DCP_ArithmeticEncoderFinish(encoder) == DCP_OK);
    DCP_ArithmeticEncoderDestroy(encoder);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 0) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_ArithmeticDecoderCreate(&decoder, input, DCP_NULL) == DCP_OK);
    total = 2;
    for (i = 0; i < 64U; i++)
    {
        CHECK(DCP_ArithmeticDecoderValue(decoder, total, &value) == DCP_OK);
        if ((i & 1U) != 0U)
        {
            CHECK(value == 1);
            CHECK(DCP_ArithmeticDecoderUpdate(decoder, 1, 2, total) == DCP_OK);
        }
        else
        {
            CHECK(value == 0);
            CHECK(DCP_ArithmeticDecoderUpdate(decoder, 0, 1, total) == DCP_OK);
        }
    }
    DCP_ArithmeticDecoderDestroy(decoder);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

int main(void)
{
    testBitAndBuffer();
    testEntropyModels();
    testArithmeticEngine();
    if (gFailures != 0)
    {
        printf("%d core helper test(s) failed\n", gFailures);
        return 1;
    }
    printf("all core helper tests passed\n");
    return 0;
}
