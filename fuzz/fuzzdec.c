#include "dcp/dcp.h"

#include <stddef.h>
#include <stdint.h>

#define FUZZ_INPUT_RUN(statement)                                                                  \
    do                                                                                             \
    {                                                                                              \
        if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) == DCP_OK)                    \
        {                                                                                          \
            statement;                                                                             \
            DCP_DestroyBitInput(input);                                                            \
        }                                                                                          \
    } while (0)

typedef struct FuzzTokenContext
{
    dcpU32 alphabetSize;
} FuzzTokenContext;

static double fuzzTokenProbability(void *userData, dcpU64 position, dcpU32 token)
{
    FuzzTokenContext *context;

    context = (FuzzTokenContext *)userData;
    (void)position;
    (void)token;
    if (context->alphabetSize == 0U)
    {
        return 0.0;
    }
    return 1.0 / (double)context->alphabetSize;
}

static void fuzzOneDecode(DCP_Status (*decode)(DCP_BitInput *, DCP_BitOutput *, dcpSize),
                          const uint8_t *data, size_t size, dcpSize hint)
{
    DCP_BitInput *input;
    DCP_BitOutput *output;

    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) != DCP_OK)
    {
        return;
    }
    if (DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK)
    {
        (void)decode(input, output, hint);
        DCP_DestroyBitOutput(output);
    }
    DCP_DestroyBitInput(input);
}

static void fuzzOneFsst(const uint8_t *data, size_t size, dcpSize hint)
{
    DCP_BitInput *input;
    DCP_BitOutput *output;

    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) != DCP_OK)
    {
        return;
    }
    if (DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK)
    {
        (void)DCP_FsstDecode(input, output, hint, DCP_NULL);
        DCP_DestroyBitOutput(output);
    }
    DCP_DestroyBitInput(input);
}

static void fuzzOneIans(const uint8_t *data, size_t size, dcpSize hint, dcpU32 lanes)
{
    DCP_BitInput *input;
    DCP_BitOutput *output;

    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) != DCP_OK)
    {
        return;
    }
    if (DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK)
    {
        (void)DCP_InterleavedAnsDecode(input, output, hint, lanes);
        DCP_DestroyBitOutput(output);
    }
    DCP_DestroyBitInput(input);
}

static void fuzzOneTans(const uint8_t *data, size_t size, dcpSize hint, DCP_TansSpreadMode mode)
{
    DCP_BitInput *input;
    DCP_BitOutput *output;

    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) != DCP_OK)
    {
        return;
    }
    if (DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK)
    {
        (void)DCP_TansDecode(input, output, hint, mode);
        DCP_DestroyBitOutput(output);
    }
    DCP_DestroyBitInput(input);
}

static void fuzzOneTokenDecode(const uint8_t *data, size_t size, dcpSize hint)
{
    DCP_BitInput *input;
    DCP_BitOutput *output;
    FuzzTokenContext context;
    DCP_TokenDistribution distribution;
    DCP_TokenArithmeticHint tokenHint;

    context.alphabetSize = 1U + (dcpU32)(data[0] % 8U);
    distribution.probability = fuzzTokenProbability;
    distribution.userData = &context;
    tokenHint.tokenCount = (dcpU64)(hint % 32U);
    tokenHint.alphabetSize = context.alphabetSize;
    tokenHint.distribution = &distribution;
    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) != DCP_OK)
    {
        return;
    }
    if (DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK)
    {
        (void)DCP_TokenArithmeticDecode(input, output, &tokenHint);
        DCP_DestroyBitOutput(output);
    }
    DCP_DestroyBitInput(input);
}

static void fuzzOneDictionaryDecode(const uint8_t *data, size_t size, dcpSize hint, int useDcz)
{
    DCP_SharedDictionaryHint dictionaryHint;
    DCP_BitInput *input;
    DCP_BitOutput *output;

    if (DCP_SharedDictionaryHintInit(&dictionaryHint, data, (dcpSize)size, (dcpU64)(hint % 128U)) !=
        DCP_OK)
    {
        return;
    }
    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) == DCP_OK)
    {
        if (DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK)
        {
            if (useDcz)
            {
                (void)DCP_DczDecode(input, output, &dictionaryHint);
            }
            else
            {
                (void)DCP_DcbDecode(input, output, &dictionaryHint);
            }
            DCP_DestroyBitOutput(output);
        }
        DCP_DestroyBitInput(input);
    }
    DCP_SharedDictionaryHintDestroy(&dictionaryHint);
}

static void fuzzOneRoaringDecode(const uint8_t *data, size_t size)
{
    DCP_BitInput *input;
    DCP_RoaringBitmap *bitmap;

    bitmap = DCP_NULL;
    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) != DCP_OK)
    {
        return;
    }
    if (DCP_RoaringBitmapRead(&bitmap, input, DCP_NULL) == DCP_OK)
    {
        DCP_RoaringBitmapDestroy(bitmap);
    }
    DCP_DestroyBitInput(input);
}

static void fuzzPrimitiveReaders(const uint8_t *data, size_t size, dcpSize hint)
{
    DCP_BitInput *input;
    dcpU8 bit;
    dcpU8 byte;
    dcpU8 bytes[16];
    dcpU32 bits32;
    dcpU64 bits64;
    dcpU32 value32;
    dcpU64 value64;
    dcpI64 valueSigned;
    dcpBool booleanValue;
    dcpU32 nextParameter;
    dcpU32 blockBits[4];
    dcpU32 stepBits[4];
    dcpI64 deltas[16];
    dcpSize count;
    dcpSize index;
    DCP_BigInteger *bigInteger;
    DCP_BigUnsignedInteger *bigUnsigned;
    DCP_BigDecimal *bigDecimal;
    DCP_Decimal decimal;

    input = DCP_NULL;
    blockBits[0] = 1U + (dcpU32)(hint % 8U);
    blockBits[1] = 1U + (dcpU32)((hint / 8U) % 8U);
    blockBits[2] = 1U + (dcpU32)((hint / 16U) % 8U);
    blockBits[3] = 1U + (dcpU32)((hint / 32U) % 8U);
    stepBits[0] = blockBits[0];
    stepBits[1] = blockBits[1];
    stepBits[2] = blockBits[2];
    stepBits[3] = blockBits[3];
    FUZZ_INPUT_RUN((void)DCP_BitInputReadBit(input, &bit));
    FUZZ_INPUT_RUN((void)DCP_BitInputReadBits(input, 1U + (dcpU32)(hint % 32U), &bits32));
    FUZZ_INPUT_RUN((void)DCP_BitInputReadBits64(input, 1U + (dcpU32)(hint % 64U), &bits64));
    FUZZ_INPUT_RUN((void)DCP_BitInputReadByte(input, &byte));
    FUZZ_INPUT_RUN((void)DCP_BitInputReadBytes(input, bytes, (hint % 16U) + 1U));
    FUZZ_INPUT_RUN((void)DCP_BitInputAlignToByte(input));
    FUZZ_INPUT_RUN((void)DCP_BooleanRead(input, &booleanValue));
    FUZZ_INPUT_RUN((void)DCP_UnsignedIntegerRead(input, (dcpU32)(hint % 65U), &value64));
    FUZZ_INPUT_RUN((void)DCP_IntegerRead(input, 1U + (dcpU32)(hint % 63U), &valueSigned));
    FUZZ_INPUT_RUN((void)DCP_UnaryIntegerRead(input, &value32));
    FUZZ_INPUT_RUN((void)DCP_EliasGammaRead(input, &value64));
    FUZZ_INPUT_RUN((void)DCP_EliasDeltaRead(input, &value64));
    FUZZ_INPUT_RUN((void)DCP_EliasOmegaRead(input, &value64));
    FUZZ_INPUT_RUN((void)DCP_FibonacciRead(input, &value64));
    FUZZ_INPUT_RUN((void)DCP_EvenRodehRead(input, &value64));
    FUZZ_INPUT_RUN((void)DCP_LevensteinRead(input, &value64));
    FUZZ_INPUT_RUN((void)DCP_GolombIntegerRead(input, 1U + (dcpU64)(hint % 16U), &value64));
    FUZZ_INPUT_RUN((void)DCP_GammaGolombIntegerRead(input, 1U + (dcpU64)(hint % 16U), &value64));
    FUZZ_INPUT_RUN((void)DCP_RiceIntegerRead(input, (dcpU32)(hint % 16U), &value64));
    FUZZ_INPUT_RUN((void)DCP_ExponentialGolombIntegerRead(input, (dcpU32)(hint % 16U), &value64));
    FUZZ_INPUT_RUN(
        (void)DCP_AdaptiveRiceIntegerRead(input, (dcpU32)(hint % 16U), &value64, &nextParameter));
    FUZZ_INPUT_RUN((void)DCP_CommaRead(input, 1U + (dcpU32)(hint % 8U), &value64));
    FUZZ_INPUT_RUN(
        (void)DCP_TabooRead(input, 1U + (dcpU32)(hint % 8U), (dcpU64)hint + 1U, &value64));
    FUZZ_INPUT_RUN((void)DCP_EscapeRead(input, blockBits, 1U + (dcpU32)(hint % 4U), &value64));
    FUZZ_INPUT_RUN((void)DCP_StartStopRead(input, stepBits, 1U + (dcpU32)(hint % 4U), &value64));
    FUZZ_INPUT_RUN((void)DCP_BoldiVignaRead(input, 1U + (dcpU32)(hint % 16U), &value64));
    FUZZ_INPUT_RUN((void)DCP_Base128VarintReadUnsigned(input, &value64));
    FUZZ_INPUT_RUN((void)DCP_Base128VarintReadSigned(input, &valueSigned));
    FUZZ_INPUT_RUN((void)DCP_DecimalRead(input, (DCP_DecimalFormat)(hint % 6U), &decimal));
    FUZZ_INPUT_RUN((void)DCP_DeltaRead(input, 1U + (dcpU32)(hint % 16U), deltas, 16U, &count));

    bigInteger = DCP_NULL;
    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) == DCP_OK)
    {
        if (DCP_BigIntegerRead(input, 1U + (dcpU32)(hint % 64U), DCP_NULL, &bigInteger) == DCP_OK)
        {
            DCP_BigIntegerDestroy(bigInteger);
        }
        DCP_DestroyBitInput(input);
    }
    bigUnsigned = DCP_NULL;
    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) == DCP_OK)
    {
        if (DCP_BigUnsignedIntegerRead(input, 1U + (dcpU32)(hint % 64U), DCP_NULL, &bigUnsigned) ==
            DCP_OK)
        {
            DCP_BigUnsignedIntegerDestroy(bigUnsigned);
        }
        DCP_DestroyBitInput(input);
    }
    bigDecimal = DCP_NULL;
    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) == DCP_OK)
    {
        if (DCP_BigDecimalRead(input, 1U + (dcpU32)(hint % 16U), 1U + (dcpU32)(hint % 8U), DCP_NULL,
                               &bigDecimal) == DCP_OK)
        {
            DCP_BigDecimalDestroy(bigDecimal);
        }
        DCP_DestroyBitInput(input);
    }
    index = 0;
    (void)index;
}

static void fuzzCoreHelpers(const uint8_t *data, size_t size, dcpSize hint)
{
    DCP_BitInput *input;
    DCP_BitOutput *output;
    DCP_Bit bit;
    DCP_BitBuffer *bitBuffer;
    DCP_BitBuffer *subBuffer;
    DCP_BitBuffer *joinedBuffer;
    char bitText[65];
    char textOutput[160];
    dcpSize bitLength;
    dcpSize textLength;
    dcpSize index;
    dcpU32 digits;
    dcpU32 bitCount;
    dcpU64 maximum;
    DCP_AdaptiveFrequencyModel *model;
    dcpU32 symbol;
    dcpU64 counts[256];
    dcpU32 frequencies[256];
    dcpU32 cumulative[256];
    dcpU64 totalCount;
    DCP_ArithmeticDecoder *decoder;
    dcpU64 value;
    dcpU64 total;
    DCP_Crc *crc;
    dcpU64 crcResult;
    dcpU8 digest[DCP_SHA256_DIGEST_SIZE];
    char digestHex[DCP_SHA256_DIGEST_SIZE * 2 + 1];
    dcpU32 raw32[16];
    dcpU64 raw64[16];
    dcpI32 intValues[16];
    dcpI64 longValues[16];
    double doubleValues[16];
    float floatValues[16];
    dcpSize count;

    bitLength = 1U + (hint % 32U);
    for (index = 0; index < bitLength; index++)
    {
        bitText[index] = ((data[index % size] & 1U) != 0U) ? '1' : '0';
    }
    bitText[bitLength] = '\0';
    if (DCP_BitFromChar(bitText[0], &bit) != DCP_OK)
    {
        bit = DCP_BitFromBool(DCP_FALSE);
    }
    (void)bit;
    bitBuffer = DCP_NULL;
    subBuffer = DCP_NULL;
    joinedBuffer = DCP_NULL;
    if (DCP_BitBufferCreateFromString(&bitBuffer, bitText, DCP_NULL) == DCP_OK)
    {
        (void)DCP_BitBufferGet(bitBuffer, (dcpSize)(hint % bitLength), &bit);
        (void)DCP_BitBufferSet(bitBuffer, (dcpSize)(hint % bitLength), DCP_BitFromInt(1));
        if (DCP_BitBufferSubBuffer(bitBuffer, 0, bitLength, &subBuffer, DCP_NULL) == DCP_OK)
        {
            (void)DCP_BitBufferAppend(bitBuffer, subBuffer, &joinedBuffer, DCP_NULL);
            DCP_BitBufferDestroy(joinedBuffer);
            DCP_BitBufferDestroy(subBuffer);
        }
        (void)DCP_BitBufferToString(bitBuffer, textOutput, sizeof(textOutput), &textLength);
        DCP_BitBufferDestroy(bitBuffer);
    }

    (void)DCP_EntropyDigitsToHold((dcpU64)hint + 1U, 2U + (dcpU64)(data[0] % 14U), &digits);
    (void)DCP_EntropyBitsToHold((dcpI64)((dcpI8)data[0]), &bitCount);
    (void)DCP_EntropyBitsToHoldU64((dcpU64)data[0] * 65537U + (dcpU64)hint, &bitCount);
    (void)DCP_EntropyMaximumValue(1U + (dcpU32)(hint % 64U), &maximum);

    model = DCP_NULL;
    if (DCP_AdaptiveFrequencyModelCreate(&model, DCP_NULL) == DCP_OK)
    {
        for (index = 0; index <= (dcpSize)(hint % 8U); index++)
        {
            (void)DCP_AdaptiveFrequencyModelUpdate(model, (dcpU32)data[index % size]);
        }
        (void)DCP_AdaptiveFrequencyModelSymbolFor(model, 0, &symbol);
        (void)DCP_AdaptiveFrequencyModelFrequency(model, (dcpU32)data[0]);
        DCP_AdaptiveFrequencyModelDestroy(model);
    }

    for (index = 0; index < 256U; index++)
    {
        counts[index] = 0;
    }
    totalCount = 0;
    for (index = 0; index < 32U; index++)
    {
        counts[data[index % size]]++;
        totalCount++;
    }
    if (DCP_AnsFrequencyNormalize(counts, (dcpSize)totalCount, frequencies) == DCP_OK)
    {
        (void)DCP_AnsFrequencyCumulative(frequencies, cumulative);
    }

    input = DCP_NULL;
    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) == DCP_OK)
    {
        decoder = DCP_NULL;
        if (DCP_ArithmeticDecoderCreate(&decoder, input, DCP_NULL) == DCP_OK)
        {
            total = 2U + (dcpU64)(hint % 8U);
            for (index = 0; index < 16U; index++)
            {
                if (DCP_ArithmeticDecoderValue(decoder, total, &value) != DCP_OK)
                {
                    break;
                }
                if (value >= total)
                {
                    break;
                }
                if (DCP_ArithmeticDecoderUpdate(decoder, value, value + 1U, total) != DCP_OK)
                {
                    break;
                }
            }
            DCP_ArithmeticDecoderDestroy(decoder);
        }
        DCP_DestroyBitInput(input);
    }

    crc = DCP_NULL;
    if (DCP_CrcCreateCrc32(&crc, DCP_NULL) == DCP_OK)
    {
        (void)DCP_CrcCompute(crc, data, (dcpSize)size, &crcResult);
        DCP_CrcDestroy(crc);
    }
    crc = DCP_NULL;
    if (DCP_CrcCreateFt8(&crc, DCP_NULL) == DCP_OK)
    {
        (void)DCP_CrcComputeBits(crc, data, (dcpSize)size, (dcpU64)size * 8U, &crcResult);
        DCP_CrcDestroy(crc);
    }
    (void)DCP_Sha256Digest(data, (dcpSize)size, digest);
    (void)DCP_Sha256Hex(digest, DCP_SHA256_DIGEST_SIZE, digestHex, sizeof(digestHex));

    input = DCP_NULL;
    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) == DCP_OK)
    {
        (void)DCP_AlpReadDoubles(input, doubleValues, 1U + (dcpSize)(hint % 8U), &count);
        DCP_DestroyBitInput(input);
    }
    input = DCP_NULL;
    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) == DCP_OK)
    {
        (void)DCP_AlpReadFloats(input, floatValues, 1U + (dcpSize)(hint % 8U), &count);
        DCP_DestroyBitInput(input);
    }
    input = DCP_NULL;
    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) == DCP_OK)
    {
        (void)DCP_ByteStreamSplitReadFloats(input, raw32, 1U + (dcpSize)(hint % 8U), &count);
        DCP_DestroyBitInput(input);
    }
    input = DCP_NULL;
    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) == DCP_OK)
    {
        (void)DCP_ByteStreamSplitReadDoubles(input, raw64, 1U + (dcpSize)(hint % 8U), &count);
        DCP_DestroyBitInput(input);
    }
    input = DCP_NULL;
    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) == DCP_OK)
    {
        (void)DCP_ForReadInts(input, intValues, 1U + (dcpSize)(hint % 8U), &count);
        DCP_DestroyBitInput(input);
    }
    input = DCP_NULL;
    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) == DCP_OK)
    {
        (void)DCP_ForReadLongs(input, longValues, 1U + (dcpSize)(hint % 8U), &count);
        DCP_DestroyBitInput(input);
    }

    output = DCP_NULL;
    if (DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK)
    {
        (void)DCP_BitOutputWriteBits(output, 1U + (dcpU32)(hint % 32U),
                                     (dcpU32)data[0] * 257U + (dcpU32)hint);
        (void)DCP_BitOutputFlushBits(output);
        DCP_DestroyBitOutput(output);
    }
    (void)raw32;
    (void)raw64;
    (void)intValues;
    (void)longValues;
    (void)doubleValues;
    (void)floatValues;
    (void)textLength;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    dcpSize hint;
    dcpSize index;
    dcpU8 buffer[256];

    if (size > 1024)
    {
        size = 1024;
    }
    if (size == 0)
    {
        return 0;
    }
    hint = (dcpSize)(data[0] % 64U);
    if (size > 1)
    {
        for (index = 0; index < 256U; index++)
        {
            buffer[index] = data[(size_t)(1U + (index % (dcpSize)(size - 1)))];
        }
    }
    (void)buffer;

    fuzzOneDecode(DCP_RunLengthDecode, data, size, hint);
    fuzzOneDecode(DCP_MoveToFrontDecode, data, size, hint);
    fuzzOneDecode(DCP_StreamDeltaDecode, data, size, hint);
    fuzzOneDecode(DCP_HuffmanDecode, data, size, hint);
    fuzzOneDecode(DCP_ShannonFanoDecode, data, size, hint);
    fuzzOneDecode(DCP_CanonicalHuffmanDecode, data, size, hint);
    fuzzOneDecode(DCP_TunstallDecode, data, size, hint);
    fuzzOneDecode(DCP_AdaptiveHuffmanDecode, data, size, hint);
    fuzzOneDecode(DCP_BurrowsWheelerDecode, data, size, hint);
    fuzzOneDecode(DCP_LzDecode, data, size, hint);
    fuzzOneDecode(DCP_LzwDecode, data, size, hint);
    fuzzOneDecode(DCP_BpeDecode, data, size, hint);
    fuzzOneDecode(DCP_ArithmeticDecode, data, size, hint);
    fuzzOneDecode(DCP_RangeDecode, data, size, hint);
    fuzzOneDecode(DCP_AnsDecode, data, size, hint);
    fuzzOneDecode(DCP_PpmDecode, data, size, hint);
    fuzzOneDecode(DCP_NgramDecode, data, size, hint);
    fuzzOneDecode(DCP_AcbDecode, data, size, hint);
    fuzzOneDecode(DCP_CabacDecode, data, size, hint);
    fuzzOneDecode(DCP_DmcDecode, data, size, hint);
    fuzzOneDecode(DCP_CtwDecode, data, size, hint);
    fuzzOneDecode(DCP_SnappyDecode, data, size, hint);
    fuzzOneDecode(DCP_ZstdDecode, data, size, hint);
    fuzzOneDecode(DCP_BrotliDecode, data, size, hint);
    fuzzOneIans(data, size, hint, 1U + (dcpU32)(hint % 8U));
    fuzzOneTans(data, size, hint, DCP_TANS_SPREAD_FAST);
    fuzzOneTans(data, size, hint, DCP_TANS_SPREAD_CONTIGUOUS);
    fuzzOneFsst(data, size, hint);
    fuzzOneTokenDecode(data, size, hint);
    fuzzOneDictionaryDecode(data, size, hint, 0);
    fuzzOneDictionaryDecode(data, size, hint, 1);
    fuzzOneRoaringDecode(data, size);
    fuzzPrimitiveReaders(data, size, hint);
    fuzzCoreHelpers(data, size, hint);
    return 0;
}
