#include "dcp/io/bytearr.h"
#include "dcp/sig/fft.h"
#include "dcp/sig/dct.h"
#include "dcp/sig/dwt.h"
#include "dcp/sig/mdct.h"
#include "dcp/sig/hadam.h"
#include "dcp/succ/rsel.h"
#include "dcp/succ/wave.h"
#include "dcp/succ/cquery.h"

#include <stdio.h>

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

static int dcpTestClose(double expected, double actual, double tolerance)
{
    double difference;

    difference = expected - actual;
    if (difference < 0.0)
    {
        difference = -difference;
    }
    return difference <= tolerance ? 1 : 0;
}

static int dcpTestArrayClose(const double *expected, const double *actual, dcpSize length,
                             double tolerance)
{
    dcpSize index;

    for (index = 0; index < length; index++)
    {
        if (!dcpTestClose(expected[index], actual[index], tolerance))
        {
            return 0;
        }
    }
    return 1;
}

static void dcpTestFillSinPlusCos(double *output, dcpSize length, double sinStep, double cosStep,
                                  double weight, double linearStep)
{
    double sinA;
    double cosA;
    double sinB;
    double cosB;
    double sinNext;
    double cosNext;
    dcpSize index;

    sinA = 0.0;
    cosA = 1.0;
    sinB = 0.0;
    cosB = 1.0;
    for (index = 0; index < length; index++)
    {
        output[index] = sinA + weight * cosB + linearStep * (double)index;
        sinNext = sinA * cosStep + cosA * sinStep;
        cosNext = cosA * cosStep - sinA * sinStep;
        sinA = sinNext;
        cosA = cosNext;
        sinNext = sinB * cosStep + cosB * sinStep;
        cosNext = cosB * cosStep - sinB * sinStep;
        sinB = sinNext;
        cosB = cosNext;
    }
}

static void testFourier(void)
{
    double real[8];
    double imaginary[8];
    double original[8];
    double samples[8];
    dcpSize index;

    for (index = 0; index < 8; index++)
    {
        real[index] = 0.0;
        imaginary[index] = 0.0;
    }
    real[0] = 1.0;
    CHECK(DCP_FastFourierTransformForward(real, imaginary, 8) == DCP_OK);
    for (index = 0; index < 8; index++)
    {
        CHECK(dcpTestClose(1.0, real[index], 1e-9));
        CHECK(dcpTestClose(0.0, imaginary[index], 1e-9));
    }
    CHECK(DCP_FastFourierTransformInverse(real, imaginary, 8) == DCP_OK);
    CHECK(dcpTestClose(1.0, real[0], 1e-9));
    CHECK(dcpTestClose(0.0, real[1], 1e-9));
    CHECK(dcpTestClose(0.0, real[7], 1e-9));
    CHECK(dcpTestClose(0.0, imaginary[0], 1e-9));

    samples[0] = 0.25;
    samples[1] = -0.5;
    samples[2] = 1.0;
    samples[3] = 0.75;
    samples[4] = -0.25;
    samples[5] = 0.5;
    samples[6] = 0.0;
    samples[7] = -1.0;
    for (index = 0; index < 8; index++)
    {
        real[index] = samples[index];
        original[index] = samples[index];
        imaginary[index] = 0.0;
    }
    CHECK(DCP_FastFourierTransformForward(real, imaginary, 8) == DCP_OK);
    CHECK(DCP_FastFourierTransformInverse(real, imaginary, 8) == DCP_OK);
    CHECK(dcpTestArrayClose(original, real, 8, 1e-9));
    for (index = 0; index < 8; index++)
    {
        CHECK(dcpTestClose(0.0, imaginary[index], 1e-9));
    }

    CHECK(DCP_FastFourierTransformForward(real, imaginary, 3) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_FastFourierTransformForward(DCP_NULL, imaginary, 8) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_FastFourierTransformInverse(real, DCP_NULL, 8) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_FastFourierTransformForward(real, imaginary, 0) == DCP_OK);
}

static void testFourierLarge(void)
{
    double real[2048];
    double imaginary[2048];
    double original[2048];
    double sinA;
    double cosA;
    double sinB;
    double cosB;
    double sinNext;
    double cosNext;
    double sinStepA;
    double cosStepA;
    double sinStepB;
    double cosStepB;
    dcpSize index;

    sinStepA = 0.01699918117849873;
    cosStepA = 0.9998555034800082;
    sinStepB = 0.3050586364434435;
    cosStepB = 0.9523335698857134;
    sinA = 0.0;
    cosA = 1.0;
    sinB = 0.0;
    cosB = 1.0;
    for (index = 0; index < 2048; index++)
    {
        original[index] = sinA + 0.25 * cosB;
        real[index] = original[index];
        imaginary[index] = 0.0;
        sinNext = sinA * cosStepA + cosA * sinStepA;
        cosNext = cosA * cosStepA - sinA * sinStepA;
        sinA = sinNext;
        cosA = cosNext;
        sinNext = sinB * cosStepB + cosB * sinStepB;
        cosNext = cosB * cosStepB - sinB * sinStepB;
        sinB = sinNext;
        cosB = cosNext;
    }
    CHECK(DCP_FastFourierTransformForward(real, imaginary, 2048) == DCP_OK);
    CHECK(DCP_FastFourierTransformInverse(real, imaginary, 2048) == DCP_OK);
    CHECK(dcpTestArrayClose(original, real, 2048, 1e-9));
    for (index = 0; index < 2048; index++)
    {
        if (!dcpTestClose(0.0, imaginary[index], 1e-9))
        {
            CHECK(0);
            break;
        }
    }
}

static void testDct(void)
{
    double flat[4];
    double spectrum[4];
    double restored[4];
    double signal[16];
    double coefficients[16];
    double reconstructed[16];
    double originalSignal[16];
    double block[64];
    double coeff2d[64];
    double restoredBlock[64];
    dcpSize index;

    flat[0] = 2.0;
    flat[1] = 2.0;
    flat[2] = 2.0;
    flat[3] = 2.0;
    CHECK(DCP_DiscreteCosineTransformForward(flat, spectrum, 4) == DCP_OK);
    CHECK(dcpTestClose(4.0, spectrum[0], 1e-9));
    for (index = 1; index < 4; index++)
    {
        CHECK(dcpTestClose(0.0, spectrum[index], 1e-9));
    }
    CHECK(DCP_DiscreteCosineTransformInverse(spectrum, restored, 4) == DCP_OK);
    CHECK(dcpTestArrayClose(flat, restored, 4, 1e-9));

    signal[0] = 0.0;
    signal[1] = 0.39552020666133958;
    signal[2] = 0.76464247339503544;
    signal[3] = 1.0833269096274833;
    signal[4] = 1.3320390859672262;
    signal[5] = 1.4974949866040546;
    signal[6] = 1.5738476308781952;
    signal[7] = 1.5632093666488738;
    signal[8] = 1.4754631805511509;
    signal[9] = 1.3273798802338301;
    signal[10] = 1.1411200080598671;
    signal[11] = 0.94225430585675185;
    signal[12] = 0.7574795567051481;
    signal[13] = 0.61223384081602628;
    signal[14] = 0.52842422758641194;
    signal[15] = 0.52246988233490299;
    CHECK(DCP_DiscreteCosineTransformForward(signal, coefficients, 16) == DCP_OK);
    CHECK(DCP_DiscreteCosineTransformInverse(coefficients, reconstructed, 16) == DCP_OK);
    CHECK(dcpTestArrayClose(signal, reconstructed, 16, 1e-9));

    for (index = 0; index < 16; index++)
    {
        originalSignal[index] = signal[index];
    }
    CHECK(DCP_DiscreteCosineTransformForward(originalSignal, originalSignal, 16) == DCP_OK);
    CHECK(DCP_DiscreteCosineTransformInverse(originalSignal, originalSignal, 16) == DCP_OK);
    CHECK(dcpTestArrayClose(signal, originalSignal, 16, 1e-9));

    for (index = 0; index < 64; index++)
    {
        block[index] = (double)((int)(index % 17) - 8);
    }
    CHECK(DCP_DiscreteCosineTransformForward2D(block, coeff2d, 8) == DCP_OK);
    CHECK(DCP_DiscreteCosineTransformInverse2D(coeff2d, restoredBlock, 8) == DCP_OK);
    CHECK(dcpTestArrayClose(block, restoredBlock, 64, 1e-9));

    CHECK(DCP_DiscreteCosineTransformForward(DCP_NULL, spectrum, 4) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DiscreteCosineTransformInverse(spectrum, DCP_NULL, 4) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DiscreteCosineTransformForward(flat, spectrum, 0) == DCP_OK);
    CHECK(DCP_DiscreteCosineTransformForward2D(block, coeff2d, 0) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DiscreteCosineTransformForward2D(block, coeff2d, ((dcpSize)-1)) ==
          DCP_ERROR_OVERFLOW);
}

static void testWavelet(void)
{
    double signals[4][64];
    double input[64];
    double transformed[64];
    double restored[64];
    dcpSize lengths[4];
    dcpSize signalIndex;
    dcpSize index;
    static const double sample8[8] = {1.0, -2.0, 3.5, 0.25, -1.5, 4.0, 2.0, -0.75};
    static const dcpI32 ints[8] = {1, -2, 3, 7, -5, 0, 12, -8};
    dcpI32 intInput[8];
    dcpI32 intTransformed[8];
    dcpI32 intRestored[8];

    lengths[0] = 2;
    lengths[1] = 8;
    lengths[2] = 64;
    lengths[3] = 18;
    for (index = 0; index < 64; index++)
    {
        signals[0][index] = 0.0;
    }
    for (index = 0; index < 8; index++)
    {
        signals[1][index] = sample8[index];
    }
    dcpTestFillSinPlusCos(signals[2], 64, 0.20845989984609956, 0.9780309147241483, 0.0, 0.1);
    for (index = 0; index < 18; index++)
    {
        signals[3][index] = (double)((int)(index % 5) - 2);
    }
    for (signalIndex = 0; signalIndex < 4; signalIndex++)
    {
        dcpSize length;
        length = lengths[signalIndex];
        for (index = 0; index < length; index++)
        {
            input[index] = signals[signalIndex][index];
        }
        CHECK(DCP_DiscreteWaveletTransformHaarForward(input, transformed, length) == DCP_OK);
        CHECK(DCP_DiscreteWaveletTransformHaarInverse(transformed, restored, length) == DCP_OK);
        CHECK(dcpTestArrayClose(input, restored, length, 1e-12));
        CHECK(DCP_DiscreteWaveletTransformLift53Forward(input, transformed, length) == DCP_OK);
        CHECK(DCP_DiscreteWaveletTransformLift53Inverse(transformed, restored, length) == DCP_OK);
        CHECK(dcpTestArrayClose(input, restored, length, 1e-10));
        CHECK(DCP_DiscreteWaveletTransformLift97Forward(input, transformed, length) == DCP_OK);
        CHECK(DCP_DiscreteWaveletTransformLift97Inverse(transformed, restored, length) == DCP_OK);
        CHECK(dcpTestArrayClose(input, restored, length, 1e-9));
    }
    CHECK(DCP_DiscreteWaveletTransformHaarForward(input, transformed, 3) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DiscreteWaveletTransformHaarForward(DCP_NULL, transformed, 8) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DiscreteWaveletTransformHaarForward(input, DCP_NULL, 8) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_DiscreteWaveletTransformHaarForward(input, transformed, 0) == DCP_OK);

    for (index = 0; index < 8; index++)
    {
        intInput[index] = ints[index];
    }
    CHECK(DCP_DiscreteWaveletTransformHaarForwardInt(intInput, intTransformed, 8) == DCP_OK);
    CHECK(DCP_DiscreteWaveletTransformHaarInverseInt(intTransformed, intRestored, 8) == DCP_OK);
    for (index = 0; index < 8; index++)
    {
        CHECK(intRestored[index] == intInput[index]);
    }
    CHECK(DCP_DiscreteWaveletTransformLift53ForwardInt(intInput, intTransformed, 8) == DCP_OK);
    CHECK(DCP_DiscreteWaveletTransformLift53InverseInt(intTransformed, intRestored, 8) == DCP_OK);
    for (index = 0; index < 8; index++)
    {
        CHECK(intRestored[index] == intInput[index]);
    }
    CHECK(DCP_DiscreteWaveletTransformHaarForwardInt(intInput, intTransformed, 7) ==
          DCP_ERROR_INVALID_ARGUMENT);
}

static void testMdct(void)
{
    double frame[32];
    double frameCopy[32];
    double spectrum[16];
    double spectrumFast[16];
    double inverseFrame[32];
    double inverseFastFrame[32];
    double window[32];
    double overlapSignal[96];
    double reconstructed[128];
    double frameBuffer[32];
    double inverseBuffer[32];
    double nonPowerFrame[12];
    double nonPowerDirect[6];
    double nonPowerFast[6];
    dcpSize index;
    dcpSize start;

    dcpTestFillSinPlusCos(frame, 32, 0.18885889497650057, 0.9820042351172703, 0.3, 0.0);
    for (index = 0; index < 32; index++)
    {
        frameCopy[index] = frame[index];
    }
    CHECK(DCP_ModifiedDiscreteCosineTransformForward(frame, 32, spectrum) == DCP_OK);
    CHECK(DCP_ModifiedDiscreteCosineTransformForwardFast(frameCopy, 32, spectrumFast) == DCP_OK);
    for (index = 0; index < 16; index++)
    {
        CHECK(dcpTestClose(spectrum[index], spectrumFast[index], 1e-8));
    }
    CHECK(DCP_ModifiedDiscreteCosineTransformInverse(spectrum, 16, inverseFrame) == DCP_OK);
    CHECK(DCP_ModifiedDiscreteCosineTransformInverseFast(spectrumFast, 16, inverseFastFrame) ==
          DCP_OK);
    for (index = 0; index < 32; index++)
    {
        CHECK(dcpTestClose(inverseFrame[index], inverseFastFrame[index], 1e-8));
    }

    for (index = 0; index < 12; index++)
    {
        nonPowerFrame[index] = (double)index;
    }
    CHECK(DCP_ModifiedDiscreteCosineTransformForward(nonPowerFrame, 12, nonPowerDirect) == DCP_OK);
    CHECK(DCP_ModifiedDiscreteCosineTransformForwardFast(nonPowerFrame, 12, nonPowerFast) ==
          DCP_OK);
    for (index = 0; index < 6; index++)
    {
        CHECK(dcpTestClose(nonPowerDirect[index], nonPowerFast[index], 1e-9));
    }

    CHECK(DCP_ModifiedDiscreteCosineTransformSineWindow(window, 32) == DCP_OK);
    for (index = 0; index < 128; index++)
    {
        reconstructed[index] = 0.0;
    }
    dcpTestFillSinPlusCos(overlapSignal, 96, 0.16918234906699603, 0.9855847669095608, 0.5, 0.0);
    for (start = 0; start + 32 <= 96; start += 16)
    {
        for (index = 0; index < 32; index++)
        {
            frameBuffer[index] = overlapSignal[start + index] * window[index];
        }
        CHECK(DCP_ModifiedDiscreteCosineTransformForward(frameBuffer, 32, spectrum) == DCP_OK);
        CHECK(DCP_ModifiedDiscreteCosineTransformInverse(spectrum, 16, inverseBuffer) == DCP_OK);
        for (index = 0; index < 32; index++)
        {
            reconstructed[start + index] += inverseBuffer[index] * window[index];
        }
    }
    for (index = 32; index < 64; index++)
    {
        if (!dcpTestClose(overlapSignal[index], reconstructed[index], 1e-9))
        {
            CHECK(0);
            break;
        }
    }

    CHECK(DCP_ModifiedDiscreteCosineTransformForward(frame, 3, spectrum) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ModifiedDiscreteCosineTransformForward(frame, 0, spectrum) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ModifiedDiscreteCosineTransformForward(DCP_NULL, 4, spectrum) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ModifiedDiscreteCosineTransformInverse(spectrum, 0, inverseFrame) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_ModifiedDiscreteCosineTransformSineWindow(window, 0) == DCP_ERROR_INVALID_ARGUMENT);
}

static void testHadamard(void)
{
    double input[8];
    double transformed[8];
    double restored[8];
    double vectorIn[4];
    double vectorOut[4];
    double normIn;
    double normOut;
    dcpSize index;

    vectorIn[0] = 1.0;
    vectorIn[1] = 2.0;
    vectorIn[2] = 3.0;
    vectorIn[3] = 4.0;
    CHECK(DCP_HadamardTransformForward(vectorIn, vectorOut, 4) == DCP_OK);
    CHECK(dcpTestClose(5.0, vectorOut[0], 1e-9));
    CHECK(dcpTestClose(-1.0, vectorOut[1], 1e-9));
    CHECK(dcpTestClose(-2.0, vectorOut[2], 1e-9));
    CHECK(dcpTestClose(0.0, vectorOut[3], 1e-9));

    for (index = 0; index < 8; index++)
    {
        input[index] = (double)index - 3.5;
    }
    normIn = 0.0;
    for (index = 0; index < 8; index++)
    {
        normIn += input[index] * input[index];
    }
    CHECK(DCP_HadamardTransformForward(input, transformed, 8) == DCP_OK);
    normOut = 0.0;
    for (index = 0; index < 8; index++)
    {
        normOut += transformed[index] * transformed[index];
    }
    CHECK(dcpTestClose(normIn, normOut, 1e-9));
    CHECK(DCP_HadamardTransformInverse(transformed, restored, 8) == DCP_OK);
    CHECK(dcpTestArrayClose(input, restored, 8, 1e-9));

    CHECK(DCP_HadamardTransformForward(input, restored, 3) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_HadamardTransformForward(DCP_NULL, restored, 8) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_HadamardTransformForward(input, restored, 0) == DCP_OK);
}

static void testRankSelect(void)
{
    static const dcpU8 bitValues[9] = {1, 0, 1, 1, 0, 0, 1, 0, 1};
    DCP_RankSelectBitVector *vector;
    DCP_RankSelectBitVector *readBack;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize ones;
    dcpSize occurrence1;
    dcpSize occurrence0;
    dcpSize position;
    dcpSize index;
    dcpSize rank;
    dcpBool bit;
    dcpU8 largeBits[130];
    dcpSize lastOne;
    dcpSize lastZero;
    dcpSize expected;
    DCP_RankSelectBitVector *large;
    DCP_RankSelectBitVector *largeRead;
    static const dcpU8 badBits[3] = {0, 2, 1};
    static const dcpU8 emptyBits[1] = {0};

    CHECK(DCP_RankSelectBitVectorCreate(&vector, bitValues, 9, DCP_NULL) == DCP_OK);
    CHECK(DCP_RankSelectBitVectorLength(vector) == 9);
    CHECK(DCP_RankSelectBitVectorCardinality(vector) == 5);
    ones = 0;
    for (position = 0; position <= 9; position++)
    {
        CHECK(DCP_RankSelectBitVectorRank1(vector, position, &rank) == DCP_OK);
        CHECK(rank == ones);
        CHECK(DCP_RankSelectBitVectorRank0(vector, position, &rank) == DCP_OK);
        CHECK(rank == position - ones);
        if (position < 9 && bitValues[position] != 0)
        {
            ones++;
        }
    }
    occurrence1 = 0;
    occurrence0 = 0;
    for (index = 0; index < 9; index++)
    {
        CHECK(DCP_RankSelectBitVectorGet(vector, index, &bit) == DCP_OK);
        CHECK((bit != 0 ? 1 : 0) == (int)bitValues[index]);
        if (bitValues[index] != 0)
        {
            occurrence1++;
            CHECK(DCP_RankSelectBitVectorSelect1(vector, occurrence1, &rank) == DCP_OK);
            CHECK(rank == index);
        }
        else
        {
            occurrence0++;
            CHECK(DCP_RankSelectBitVectorSelect0(vector, occurrence0, &rank) == DCP_OK);
            CHECK(rank == index);
        }
    }
    CHECK(DCP_RankSelectBitVectorSelect1(vector, 0, &rank) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RankSelectBitVectorSelect1(vector, 6, &rank) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RankSelectBitVectorSelect0(vector, 5, &rank) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RankSelectBitVectorRank1(vector, 10, &rank) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RankSelectBitVectorRank0(vector, 10, &rank) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RankSelectBitVectorGet(vector, 9, &bit) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RankSelectBitVectorRank1(DCP_NULL, 0, &rank) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RankSelectBitVectorGet(DCP_NULL, 0, &bit) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RankSelectBitVectorCreate(&readBack, badBits, 3, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RankSelectBitVectorCreate(&readBack, DCP_NULL, 3, DCP_NULL) ==
          DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_RankSelectBitVectorWrite(output, vector) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    readBack = DCP_NULL;
    CHECK(DCP_RankSelectBitVectorRead(&readBack, input, DCP_NULL) == DCP_OK);
    CHECK(DCP_RankSelectBitVectorLength(readBack) == 9);
    CHECK(DCP_RankSelectBitVectorCardinality(readBack) == 5);
    CHECK(DCP_RankSelectBitVectorRank1(readBack, 7, &rank) == DCP_OK);
    CHECK(rank == 4);
    CHECK(DCP_RankSelectBitVectorSelect1(readBack, 4, &rank) == DCP_OK);
    CHECK(rank == 6);
    DCP_RankSelectBitVectorDestroy(readBack);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 8, 2) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_RankSelectBitVectorRead(&readBack, input, DCP_NULL) == DCP_ERROR_MALFORMED_INPUT);
    CHECK(readBack == DCP_NULL);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 8, 1) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_RankSelectBitVectorRead(&readBack, input, DCP_NULL) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    ones = 0;
    lastOne = 0;
    lastZero = 0;
    for (index = 0; index < 130; index++)
    {
        largeBits[index] = (dcpU8)(((index % 3) == 0 || (index % 7) == 0) ? 1 : 0);
        if (largeBits[index] != 0)
        {
            ones++;
            lastOne = index;
        }
        else
        {
            lastZero = index;
        }
    }
    CHECK(DCP_RankSelectBitVectorCreate(&large, largeBits, 130, DCP_NULL) == DCP_OK);
    CHECK(DCP_RankSelectBitVectorLength(large) == 130);
    CHECK(DCP_RankSelectBitVectorCardinality(large) == ones);
    expected = 0;
    for (index = 0; index < 64; index++)
    {
        if (largeBits[index] != 0)
        {
            expected++;
        }
    }
    CHECK(DCP_RankSelectBitVectorRank1(large, 64, &rank) == DCP_OK);
    CHECK(rank == expected);
    if (largeBits[64] != 0)
    {
        expected++;
    }
    CHECK(DCP_RankSelectBitVectorRank1(large, 65, &rank) == DCP_OK);
    CHECK(rank == expected);
    CHECK(DCP_RankSelectBitVectorSelect1(large, ones, &rank) == DCP_OK);
    CHECK(rank == lastOne);
    CHECK(DCP_RankSelectBitVectorSelect0(large, 130 - ones, &rank) == DCP_OK);
    CHECK(rank == lastZero);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_RankSelectBitVectorWrite(output, large) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_RankSelectBitVectorRead(&largeRead, input, DCP_NULL) == DCP_OK);
    CHECK(DCP_RankSelectBitVectorLength(largeRead) == 130);
    CHECK(DCP_RankSelectBitVectorCardinality(largeRead) == ones);
    CHECK(DCP_RankSelectBitVectorSelect1(largeRead, 35, &rank) == DCP_OK);
    CHECK(DCP_RankSelectBitVectorSelect1(large, 35, &rank) == DCP_OK);
    DCP_RankSelectBitVectorDestroy(largeRead);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    DCP_RankSelectBitVectorDestroy(large);
    DCP_RankSelectBitVectorDestroy(vector);

    CHECK(DCP_RankSelectBitVectorCreate(&vector, emptyBits, 0, DCP_NULL) == DCP_OK);
    CHECK(DCP_RankSelectBitVectorLength(vector) == 0);
    CHECK(DCP_RankSelectBitVectorCardinality(vector) == 0);
    CHECK(DCP_RankSelectBitVectorRank1(vector, 0, &rank) == DCP_OK);
    CHECK(rank == 0);
    CHECK(DCP_RankSelectBitVectorRank0(vector, 0, &rank) == DCP_OK);
    CHECK(rank == 0);
    CHECK(DCP_RankSelectBitVectorSelect1(vector, 1, &rank) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RankSelectBitVectorSelect0(vector, 1, &rank) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_RankSelectBitVectorGet(vector, 0, &bit) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_RankSelectBitVectorWrite(output, vector) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_RankSelectBitVectorRead(&readBack, input, DCP_NULL) == DCP_OK);
    CHECK(DCP_RankSelectBitVectorLength(readBack) == 0);
    DCP_RankSelectBitVectorDestroy(readBack);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    DCP_RankSelectBitVectorDestroy(vector);
}

static void testWaveletTreeQueries(void)
{
    static const dcpU32 values[12] = {1, 0, 2, 1, 3, 1, 0, 2, 4, 1, 4, 0};
    static const dcpU32 suiteValues[8] = {3, 1, 4, 1, 5, 9, 2, 6};
    static const dcpU32 emptyValues[1] = {0};
    DCP_WaveletTree *tree;
    DCP_WaveletTree *empty;
    DCP_WaveletTree *suite;
    DCP_WaveletTree *readBack;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpSize index;
    dcpSize position;
    dcpSize expected;
    dcpSize count;
    dcpSize rank;
    dcpSize matches;
    dcpSize positions[8];
    dcpU32 value;
    dcpBool contains;

    CHECK(DCP_WaveletTreeCreate(&tree, values, 12, DCP_NULL) == DCP_OK);
    CHECK(DCP_WaveletTreeSize(tree) == 12);
    CHECK(DCP_WaveletTreeMaxValue(tree) == 4);
    for (index = 0; index < 12; index++)
    {
        CHECK(DCP_WaveletTreeAccess(tree, index, &value) == DCP_OK);
        CHECK(value == values[index]);
    }
    for (value = 0; value <= 4; value++)
    {
        for (position = 0; position <= 12; position++)
        {
            expected = 0;
            for (index = 0; index < position; index++)
            {
                if (values[index] == value)
                {
                    expected++;
                }
            }
            CHECK(DCP_WaveletTreeRank(tree, value, position, &rank) == DCP_OK);
            CHECK(rank == expected);
        }
    }
    CHECK(DCP_WaveletTreeCountValue(tree, 1, 0, 12, &count) == DCP_OK);
    CHECK(count == 4);
    CHECK(DCP_WaveletTreeCountValue(tree, 1, 2, 8, &count) == DCP_OK);
    CHECK(count == 2);
    CHECK(DCP_WaveletTreeRank(tree, 99, 12, &rank) == DCP_OK);
    CHECK(rank == 0);
    CHECK(DCP_WaveletTreeAccess(tree, 12, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_WaveletTreeRank(tree, 0, 13, &rank) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_WaveletTreeWrite(output, tree) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_WaveletTreeRead(&readBack, input, DCP_NULL) == DCP_OK);
    CHECK(DCP_WaveletTreeSize(readBack) == 12);
    CHECK(DCP_WaveletTreeMaxValue(readBack) == 4);
    for (index = 0; index < 12; index++)
    {
        CHECK(DCP_WaveletTreeAccess(readBack, index, &value) == DCP_OK);
        CHECK(value == values[index]);
    }
    CHECK(DCP_WaveletTreeQuantile(readBack, 0, 12, 5, &value) == DCP_OK);
    CHECK(value == 1);
    DCP_WaveletTreeDestroy(readBack);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_WaveletTreeCreate(&empty, emptyValues, 0, DCP_NULL) == DCP_OK);
    CHECK(DCP_WaveletTreeSize(empty) == 0);
    CHECK(DCP_WaveletTreeMaxValue(empty) == 0);
    CHECK(DCP_WaveletTreeRank(empty, 0, 0, &rank) == DCP_OK);
    CHECK(rank == 0);
    CHECK(DCP_WaveletTreeAccess(empty, 0, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_WaveletTreeRangeCount(empty, 0, 5, 0, 0, &count) == DCP_OK);
    CHECK(count == 0);
    CHECK(DCP_WaveletTreeQuantile(empty, 0, 0, 0, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_WaveletTreeWrite(output, empty) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_WaveletTreeRead(&readBack, input, DCP_NULL) == DCP_OK);
    CHECK(DCP_WaveletTreeSize(readBack) == 0);
    DCP_WaveletTreeDestroy(readBack);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_WaveletTreeCreate(&suite, suiteValues, 8, DCP_NULL) == DCP_OK);
    CHECK(DCP_WaveletTreeRangeCount(suite, 1, 2, 0, 8, &count) == DCP_OK);
    CHECK(count == 3);
    CHECK(DCP_WaveletTreeRangeCount(suite, 1, 4, 0, 8, &count) == DCP_OK);
    CHECK(count == 5);
    CHECK(DCP_WaveletTreeRangeCount(suite, 2, 5, 2, 7, &count) == DCP_OK);
    CHECK(count == 3);
    CHECK(DCP_WaveletTreeQuantile(suite, 0, 8, 0, &value) == DCP_OK);
    CHECK(value == 1);
    CHECK(DCP_WaveletTreeQuantile(suite, 0, 8, 2, &value) == DCP_OK);
    CHECK(value == 2);
    CHECK(DCP_WaveletTreeQuantile(suite, 0, 8, 7, &value) == DCP_OK);
    CHECK(value == 9);
    CHECK(DCP_WaveletTreeQuantile(suite, 2, 5, 2, &value) == DCP_OK);
    CHECK(value == 5);

    CHECK(DCP_CompressedQueryRangeCount(suite, 1, 2, 0, 8, &count) == DCP_OK);
    CHECK(count == 3);
    CHECK(DCP_CompressedQueryQuantile(suite, 0, 8, 7, &value) == DCP_OK);
    CHECK(value == 9);
    CHECK(DCP_CompressedQueryEqualityCount(suite, 1, 0, 8, &count) == DCP_OK);
    CHECK(count == 2);
    matches = 0;
    CHECK(DCP_CompressedQueryEqualityFilter(suite, 1, positions, 8, &matches) == DCP_OK);
    CHECK(matches == 2);
    CHECK(positions[0] == 1);
    CHECK(positions[1] == 3);
    CHECK(DCP_CompressedQueryEqualityFilter(suite, 99, positions, 8, &matches) == DCP_OK);
    CHECK(matches == 0);
    CHECK(DCP_CompressedQueryEqualityFilter(suite, 1, positions, 1, &matches) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(matches == 2);
    CHECK(DCP_CompressedQueryEqualityFilter(suite, 1, DCP_NULL, 0, &matches) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(DCP_WaveletTreeRangeCount(suite, 20, 30, 0, 8, &count) == DCP_OK);
    CHECK(count == 0);
    CHECK(DCP_WaveletTreeRangeCount(suite, 0, 0, 0, 0, &count) == DCP_OK);
    CHECK(count == 0);
    CHECK(DCP_CompressedQueryRangeCount(empty, 0, 5, 0, 0, &count) == DCP_OK);
    CHECK(count == 0);
    CHECK(DCP_CompressedQueryQuantile(empty, 0, 0, 0, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_WaveletTreeQuantile(suite, 0, 8, 8, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_WaveletTreeRangeCount(suite, 3, 2, 0, 8, &count) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_WaveletTreeRangeCount(suite, 0, 5, 2, 9, &count) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_WaveletTreeRangeCount(suite, 0, 5, 4, 2, &count) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CompressedQueryRangeCount(DCP_NULL, 0, 1, 0, 0, &count) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CompressedQueryQuantile(DCP_NULL, 0, 0, 0, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CompressedQueryEqualityCount(DCP_NULL, 0, 0, 0, &count) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CompressedQueryEqualityFilter(DCP_NULL, 0, positions, 8, &matches) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CompressedQueryContainsBitmap(DCP_NULL, 0, &contains) == DCP_ERROR_INVALID_ARGUMENT);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 8, 2) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_WaveletTreeRead(&readBack, input, DCP_NULL) == DCP_ERROR_MALFORMED_INPUT);
    CHECK(readBack == DCP_NULL);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 8, 1) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 0) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 1) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_WaveletTreeRead(&readBack, input, DCP_NULL) == DCP_ERROR_MALFORMED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitOutputWriteBits64(output, 8, 1) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_WaveletTreeRead(&readBack, input, DCP_NULL) == DCP_ERROR_TRUNCATED_INPUT);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    DCP_WaveletTreeDestroy(suite);
    DCP_WaveletTreeDestroy(empty);
    DCP_WaveletTreeDestroy(tree);
}

static void testWaveletLarge(void)
{
    dcpU32 values[130];
    dcpSize index;
    dcpSize count;
    dcpSize rank;
    dcpU32 value;
    DCP_WaveletTree *tree;
    DCP_WaveletTree *readBack;
    DCP_BitOutput *output;
    DCP_BitInput *input;

    for (index = 0; index < 130; index++)
    {
        values[index] = (dcpU32)((index * 37) % 17);
    }
    CHECK(DCP_WaveletTreeCreate(&tree, values, 130, DCP_NULL) == DCP_OK);
    CHECK(DCP_WaveletTreeSize(tree) == 130);
    CHECK(DCP_WaveletTreeMaxValue(tree) == 16);
    for (index = 0; index < 130; index++)
    {
        CHECK(DCP_WaveletTreeAccess(tree, index, &value) == DCP_OK);
        CHECK(value == values[index]);
    }
    CHECK(DCP_WaveletTreeRank(tree, 3, 130, &rank) == DCP_OK);
    count = 0;
    for (index = 0; index < 130; index++)
    {
        if (values[index] == 3)
        {
            count++;
        }
    }
    CHECK(rank == count);
    CHECK(DCP_WaveletTreeQuantile(tree, 0, 130, 0, &value) == DCP_OK);
    CHECK(value == 0);
    CHECK(DCP_WaveletTreeQuantile(tree, 0, 130, 129, &value) == DCP_OK);
    CHECK(value == 16);
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_WaveletTreeWrite(output, tree) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_WaveletTreeRead(&readBack, input, DCP_NULL) == DCP_OK);
    CHECK(DCP_WaveletTreeSize(readBack) == 130);
    CHECK(DCP_WaveletTreeRank(readBack, 3, 130, &rank) == DCP_OK);
    CHECK(rank == count);
    DCP_WaveletTreeDestroy(readBack);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    DCP_WaveletTreeDestroy(tree);
}

static void testRankSelectQueries(void)
{
    static const dcpU8 bits[6] = {1, 0, 1, 1, 0, 1};
    DCP_RankSelectBitVector *vector;
    dcpSize count;
    dcpSize positions[6];
    dcpBool contains;

    CHECK(DCP_RankSelectBitVectorCreate(&vector, bits, 6, DCP_NULL) == DCP_OK);
    CHECK(DCP_CompressedQueryRangeCountOnes(vector, 0, 3, &count) == DCP_OK);
    CHECK(count == 2);
    CHECK(DCP_CompressedQueryRangeCountZeros(vector, 0, 3, &count) == DCP_OK);
    CHECK(count == 1);
    CHECK(DCP_CompressedQueryRangeCountOnes(vector, 2, 6, &count) == DCP_OK);
    CHECK(count == 3);
    CHECK(DCP_CompressedQueryRangeCountZeros(vector, 2, 6, &count) == DCP_OK);
    CHECK(count == 1);
    CHECK(DCP_CompressedQueryBitEqualityFilter(vector, DCP_TRUE, positions, 6, &count) == DCP_OK);
    CHECK(count == 4);
    CHECK(positions[0] == 0 && positions[1] == 2 && positions[2] == 3 && positions[3] == 5);
    CHECK(DCP_CompressedQueryBitEqualityFilter(vector, DCP_FALSE, positions, 6, &count) == DCP_OK);
    CHECK(count == 2);
    CHECK(positions[0] == 1 && positions[1] == 4);
    CHECK(DCP_CompressedQueryBitEqualityFilter(vector, DCP_TRUE, positions, 2, &count) ==
          DCP_ERROR_BUFFER_TOO_SMALL);
    CHECK(count == 4);
    CHECK(DCP_CompressedQueryRangeCountOnes(DCP_NULL, 0, 0, &count) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CompressedQueryRangeCountZeros(DCP_NULL, 0, 0, &count) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CompressedQueryBitEqualityFilter(DCP_NULL, DCP_TRUE, positions, 6, &count) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CompressedQueryRangeCountOnes(vector, 2, 9, &count) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CompressedQueryRangeCountZeros(vector, 4, 2, &count) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CompressedQueryRangeCountOnes(vector, 1, 4, &count) == DCP_OK);
    CHECK(count == 2);
    CHECK(DCP_CompressedQueryRangeCountZeros(vector, 0, 6, &count) == DCP_OK);
    CHECK(count == 2);
    CHECK(DCP_CompressedQueryContainsBitmap(DCP_NULL, 0, &contains) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_RankSelectBitVectorDestroy(vector);
}

static void testRoaringQueries(void)
{
    static const dcpU32 values[6] = {5, 1, 9, 3, 7, 100000};
    DCP_RoaringBitmap *bitmap;
    dcpSize count;
    dcpU32 value;
    dcpBool contains;
    dcpSize index;

    CHECK(DCP_RoaringBitmapCreate(&bitmap, DCP_NULL) == DCP_OK);
    for (index = 0; index < 6; index++)
    {
        CHECK(DCP_RoaringBitmapAdd(bitmap, values[index]) == DCP_OK);
    }
    CHECK(DCP_CompressedQueryRangeCountBitmap(bitmap, 1, 5, &count) == DCP_OK);
    CHECK(count == 3);
    CHECK(DCP_CompressedQueryRangeCountBitmap(bitmap, 6, 6, &count) == DCP_OK);
    CHECK(count == 0);
    CHECK(DCP_CompressedQueryQuantileBitmap(bitmap, 0, &value) == DCP_OK);
    CHECK(value == 1);
    CHECK(DCP_CompressedQueryQuantileBitmap(bitmap, 2, &value) == DCP_OK);
    CHECK(value == 5);
    CHECK(DCP_CompressedQueryQuantileBitmap(bitmap, 5, &value) == DCP_OK);
    CHECK(value == 100000);
    CHECK(DCP_CompressedQueryContainsBitmap(bitmap, 9, &contains) == DCP_OK);
    CHECK(contains != 0);
    CHECK(DCP_CompressedQueryContainsBitmap(bitmap, 10, &contains) == DCP_OK);
    CHECK(contains == 0);
    CHECK(DCP_CompressedQueryRangeCountBitmap(DCP_NULL, 0, 1, &count) ==
          DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CompressedQueryRangeCountBitmap(bitmap, 5, 1, &count) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CompressedQueryQuantileBitmap(DCP_NULL, 0, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CompressedQueryQuantileBitmap(bitmap, 6, &value) == DCP_ERROR_INVALID_ARGUMENT);
    CHECK(DCP_CompressedQueryContainsBitmap(DCP_NULL, 0, &contains) == DCP_ERROR_INVALID_ARGUMENT);
    DCP_RoaringBitmapDestroy(bitmap);
}

int main(void)
{
    testFourier();
    testFourierLarge();
    testDct();
    testWavelet();
    testMdct();
    testHadamard();
    testRankSelect();
    testWaveletTreeQueries();
    testWaveletLarge();
    testRankSelectQueries();
    testRoaringQueries();
    if (gFailures == 0)
    {
        printf("all sig/succ tests passed\n");
        return 0;
    }
    printf("%d sig/succ test(s) failed\n", gFailures);
    return 1;
}
