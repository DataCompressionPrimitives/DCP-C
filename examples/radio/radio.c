#include "dcp/dcp.h"
#include "dcp/media/media.h"
#include "dcp/sig/dct.h"
#include "dcp/spec/wavegen.h"

#include <stdio.h>
#include <string.h>

#define RADIO_PI 3.14159265358979323846

static double radioFloor(double value)
{
    dcpI64 truncated;

    if (value >= 0.0)
    {
        return (double)(dcpI64)value;
    }
    truncated = (dcpI64)value;
    if ((double)truncated == value)
    {
        return (double)truncated;
    }
    return (double)(truncated - 1);
}

static dcpI64 radioRoundI64(double value)
{
    double shifted;
    dcpI64 truncated;

    if (!(value == value))
    {
        return 0;
    }
    shifted = value + 0.5;
    if (shifted >= 9223372036854775808.0)
    {
        return DCP_I64_MAX;
    }
    if (shifted <= -9223372036854775808.0)
    {
        return DCP_I64_MIN;
    }
    truncated = (dcpI64)shifted;
    if (shifted >= 0.0)
    {
        return truncated;
    }
    if ((double)truncated == shifted)
    {
        return truncated;
    }
    return truncated - 1;
}

static void radioSinCos(double x, double *sine, double *cosine)
{
    static const double halfPi1 = 1.57079632673412561417e+00;
    static const double halfPi2 = 6.07710050650619224932e-11;
    static const double halfPi3 = 2.02226624879595063154e-21;
    double qd;
    double r;
    double r2;
    double s;
    double c;
    double resultSin;
    double resultCos;
    dcpI64 q;
    dcpI64 quadrant;

    qd = x / (halfPi1 + halfPi2 + halfPi3);
    if (qd >= 0.0)
    {
        qd = qd + 0.5;
    }
    else
    {
        qd = qd - 0.5;
    }
    q = (dcpI64)qd;
    r = x - (double)q * halfPi1;
    r = r - (double)q * halfPi2;
    r = r - (double)q * halfPi3;
    r2 = r * r;
    s = r * (1.0 +
             r2 * (-1.0 / 6.0 +
                   r2 * (1.0 / 120.0 + r2 * (-1.0 / 5040.0 +
                                             r2 * (1.0 / 362880.0 +
                                                   r2 * (-1.0 / 39916800.0 +
                                                         r2 * (1.0 / 6227020800.0 +
                                                               r2 * (-1.0 / 1307674368000.0))))))));
    c = 1.0 + r2 * (-1.0 / 2.0 +
                    r2 * (1.0 / 24.0 +
                          r2 * (-1.0 / 720.0 +
                                r2 * (1.0 / 40320.0 + r2 * (-1.0 / 3628800.0 +
                                                            r2 * (1.0 / 479001600.0 +
                                                                  r2 * (-1.0 / 87178291200.0)))))));
    quadrant = q % 4;
    if (quadrant < 0)
    {
        quadrant += 4;
    }
    if (quadrant == 0)
    {
        resultSin = s;
        resultCos = c;
    }
    else if (quadrant == 1)
    {
        resultSin = c;
        resultCos = -s;
    }
    else if (quadrant == 2)
    {
        resultSin = -s;
        resultCos = -c;
    }
    else
    {
        resultSin = -c;
        resultCos = s;
    }
    *sine = resultSin;
    *cosine = resultCos;
}

static double radioSin(double x)
{
    double s;
    double c;

    s = 0.0;
    c = 0.0;
    radioSinCos(x, &s, &c);
    return s;
}

static double radioCos(double x)
{
    double s;
    double c;

    s = 0.0;
    c = 0.0;
    radioSinCos(x, &s, &c);
    return c;
}

static double radioSqrt(double x)
{
    double y;
    dcpU32 iteration;

    if (x <= 0.0)
    {
        return 0.0;
    }
    y = x > 1.0 ? x : 1.0;
    for (iteration = 0; iteration < 80; iteration++)
    {
        y = 0.5 * (y + x / y);
    }
    return y;
}

static double radioLog(double value)
{
    dcpU64 bits;
    int exponent;
    double mantissa;
    double t;
    double t2;
    double term;
    double sum;
    dcpU32 exponentField;
    dcpU32 index;

    if (!(value > 0.0))
    {
        return 0.0;
    }
    if (value == 1.0)
    {
        return 0.0;
    }
    exponent = 0;
    bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    exponentField = (dcpU32)((bits >> 52) & (dcpU64)0x7FFU);
    exponent += (int)exponentField - 1023;
    bits = (bits & ((((dcpU64)0x000FFFFFU) << 32) | (dcpU64)0xFFFFFFFFU)) | (((dcpU64)1023U) << 52);
    memcpy(&mantissa, &bits, sizeof(mantissa));
    if (mantissa > 1.4142135623730951)
    {
        mantissa *= 0.5;
        exponent += 1;
    }
    t = (mantissa - 1.0) / (mantissa + 1.0);
    t2 = t * t;
    term = t;
    sum = t;
    for (index = 3; index <= 31; index += 2)
    {
        term *= t2;
        sum += term / (double)index;
    }
    return 2.0 * sum + (double)exponent * 0.693147180559945309417232121458176568;
}

static double radioExp(double value)
{
    double r;
    double term;
    double sum;
    double scale;
    dcpI32 k;
    dcpU32 index;
    dcpU32 count;

    k = (dcpI32)radioFloor(value / 0.693147180559945309417232121458176568 + 0.5);
    r = value - (double)k * 0.693147180369123816490 - (double)k * 1.90821492927058770002e-10;
    term = 1.0;
    sum = 1.0;
    for (index = 1; index <= 24; index++)
    {
        term *= r / (double)index;
        sum += term;
    }
    scale = 1.0;
    if (k > 0)
    {
        for (count = 0; count < (dcpU32)k; count++)
        {
            scale *= 2.0;
        }
    }
    else if (k < 0)
    {
        for (count = 0; count < (dcpU32)(-k); count++)
        {
            scale *= 0.5;
        }
    }
    return sum * scale;
}

static double radioRelativeError(const float *expected, const float *actual, dcpSize count)
{
    double errorSquared;
    double signalSquared;
    double difference;
    dcpSize index;

    errorSquared = 0.0;
    signalSquared = 0.0;
    for (index = 0; index < count; index++)
    {
        difference = (double)expected[index] - (double)actual[index];
        errorSquared += difference * difference;
        signalSquared += (double)expected[index] * (double)expected[index];
    }
    if (signalSquared == 0.0)
    {
        return 0.0;
    }
    return radioSqrt(errorSquared / signalSquared);
}

static double radioSnr(const dcpI16 *original, const dcpI16 *reconstructed, dcpSize count)
{
    double signal;
    double noise;
    double difference;
    dcpSize index;

    signal = 0.0;
    noise = 0.0;
    for (index = 0; index < count; index++)
    {
        signal += (double)original[index] * (double)original[index];
        difference = (double)original[index] - (double)reconstructed[index];
        noise += difference * difference;
    }
    if (noise == 0.0)
    {
        return 999.0;
    }
    return 10.0 * (radioLog(signal / noise) / 2.30258509299404568402);
}

static DCP_Status radioSampleAudio(dcpI32 sampleRate, dcpSize sampleCount, dcpI16 *samples)
{
    const DCP_Allocator *allocator;
    double *fundamental;
    double *secondHarmonic;
    double *thirdHarmonic;
    double envelope;
    double value;
    dcpSize index;
    DCP_Status status;

    allocator = DCP_DefaultAllocator();
    fundamental = (double *)DCP_AllocatorAllocate(allocator, sampleCount * sizeof(double));
    secondHarmonic = (double *)DCP_AllocatorAllocate(allocator, sampleCount * sizeof(double));
    thirdHarmonic = (double *)DCP_AllocatorAllocate(allocator, sampleCount * sizeof(double));
    if (fundamental == DCP_NULL || secondHarmonic == DCP_NULL || thirdHarmonic == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, fundamental);
        DCP_AllocatorDeallocate(allocator, secondHarmonic);
        DCP_AllocatorDeallocate(allocator, thirdHarmonic);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_WaveGeneratorSine(sampleCount, 220.0, (double)sampleRate, 0.55, fundamental);
    if (status == DCP_OK)
    {
        status =
            DCP_WaveGeneratorSine(sampleCount, 440.0, (double)sampleRate, 0.25, secondHarmonic);
    }
    if (status == DCP_OK)
    {
        status = DCP_WaveGeneratorSine(sampleCount, 880.0, (double)sampleRate, 0.12, thirdHarmonic);
    }
    if (status == DCP_OK)
    {
        for (index = 0; index < sampleCount; index++)
        {
            envelope = 0.25 + 0.75 * radioExp(-3.0 * (double)index / (double)sampleRate);
            value = envelope * (fundamental[index] + secondHarmonic[index] + thirdHarmonic[index]);
            samples[index] = (dcpI16)radioRoundI64(value * 22000.0);
        }
    }
    DCP_AllocatorDeallocate(allocator, fundamental);
    DCP_AllocatorDeallocate(allocator, secondHarmonic);
    DCP_AllocatorDeallocate(allocator, thirdHarmonic);
    return status;
}

int main(void)
{
    dcpI16 samples[576];
    double frame[576];
    double spectrum[576];
    float vector[2];
    float normalized[2];
    float stageValues[16];
    float reconstructed[2];
    float quantizeReconstruction[2];
    DCP_FactorizedRvqCodebook codebooks[4];
    dcpI32 rvqIndices[4];
    double rvqError;
    float coarseSemantic[4];
    float semanticVector[2];
    float semanticReconstructed[2];
    DCP_SemanticAudioRvqCodebook semanticCodebook;
    DCP_FactorizedRvqCodebook semanticStages[1];
    DCP_SemanticAudioRvqScale semanticScales[2];
    DCP_SemanticAudioRvqFrame *semanticFrame;
    DCP_SemanticAudioRvqFrame *decodedFrame;
    DCP_SemanticAudioRvqFrame *prefixFrame;
    DCP_BitOutput *semanticOutput;
    DCP_BitInput *stream;
    const dcpU8 *semanticBytes;
    dcpSize semanticByteCount;
    float decodedReconstruction[2];
    float prefixReconstruction[2];
    int semanticRoundTrip;
    double semanticRelativeError;
    double semanticLayerErrors[3];
    dcpI32 semanticPrefixUnreadBytes;
    dcpI32 layer;
    DCP_ProgressiveHint hint;
    dcpI32 direction;
    double angle;
    dcpI16 vocoderInput[256];
    dcpI16 vocoderSynthesized[256];
    dcpI16 codedSynthesized[256];
    DCP_SinusoidalVocoderFrame vocoderFrame;
    DCP_SinusoidalVocoderFrame decodedVocoderFrame;
    DCP_BitOutput *vocoderOutput;
    double vocoderSnr;
    double vocoderCodedSnr;
    char telemetry[16];
    dcpU64 aprsDecoded;
    dcpU8 payload[77];
    dcpU8 framed[91];
    dcpU8 codeword[174];
    dcpU8 corrupted[174];
    dcpBool valid;
    dcpBool corruptRejected;
    dcpBool ldpcValid;
    dcpBool ldpcCorruptRejected;
    dcpBool ft8Ok;
    dcpBool ldpcOk;
    const char *message = "CQ K1ABC";
    dcpSize messageLength;
    dcpSize bit;
    dcpSize byteIndex;
    dcpU8 fountainData[600];
    dcpU8 fountainDecoded[600];
    dcpSize fountainIndex;
    dcpSize blockSize;
    dcpSize blockCount;
    dcpSize symbolCount;
    DCP_XorFountainSymbols *symbols;
    DCP_XorFountainDecoder *decoder;
    dcpBool added;
    dcpBool complete;
    dcpBool fountainLtDecoded;
    DCP_Status status;
    dcpSize index;

    status = radioSampleAudio(8000, 576U, samples);
    if (status != DCP_OK)
    {
        printf("sample audio failed: %s\n", DCP_StatusString(status));
        return 1;
    }
    for (index = 0; index < 576U; index++)
    {
        frame[index] = (double)samples[index] / 32768.0;
    }
    status = DCP_DiscreteCosineTransformForward(frame, spectrum, 576U);
    if (status != DCP_OK)
    {
        return 1;
    }
    vector[0] = (float)spectrum[0];
    vector[1] = (float)spectrum[1];
    status = DCP_FactorizedRvqNormalize(vector, 2U, normalized);
    if (status != DCP_OK)
    {
        return 1;
    }
    for (direction = 0; direction < 8; direction++)
    {
        angle = (double)direction * RADIO_PI / 4.0;
        stageValues[direction * 2] = (float)radioCos(angle);
        stageValues[direction * 2 + 1] = (float)radioSin(angle);
    }
    for (index = 0; index < 4U; index++)
    {
        codebooks[index].values = stageValues;
        codebooks[index].entryCount = 8U;
        codebooks[index].dimension = 2U;
    }
    status = DCP_FactorizedRvqQuantize(normalized, 2U, codebooks, 4U, rvqIndices,
                                       quantizeReconstruction, DCP_NULL);
    if (status != DCP_OK)
    {
        return 1;
    }
    status = DCP_FactorizedRvqReconstruct(rvqIndices, 4U, codebooks, 4U, reconstructed, 2U);
    if (status != DCP_OK)
    {
        return 1;
    }
    rvqError = radioRelativeError(normalized, reconstructed, 2U);
    coarseSemantic[0] = 1.0f;
    coarseSemantic[1] = 0.0f;
    coarseSemantic[2] = 0.0f;
    coarseSemantic[3] = 1.0f;
    semanticVector[0] = normalized[0] * 2.0f;
    semanticVector[1] = normalized[1] * 2.0f;
    semanticStages[0].values = stageValues;
    semanticStages[0].entryCount = 8U;
    semanticStages[0].dimension = 2U;
    semanticScales[0].stages = semanticStages;
    semanticScales[0].stageCount = 1U;
    semanticScales[1].stages = semanticStages;
    semanticScales[1].stageCount = 1U;
    semanticCodebook.values = coarseSemantic;
    semanticCodebook.entryCount = 2U;
    semanticCodebook.dimension = 2U;
    semanticFrame = DCP_NULL;
    status = DCP_SemanticAudioRvqQuantizeFrame(semanticVector, 2U, &semanticCodebook,
                                               semanticScales, 2U, &semanticFrame, DCP_NULL);
    if (status != DCP_OK)
    {
        return 1;
    }
    status = DCP_SemanticAudioRvqReconstruct(semanticFrame, &semanticCodebook, semanticScales, 2U,
                                             semanticReconstructed, 2U, DCP_NULL);
    if (status != DCP_OK)
    {
        return 1;
    }
    semanticRelativeError = radioRelativeError(semanticVector, semanticReconstructed, 2U);
    semanticOutput = DCP_NULL;
    status = DCP_CreateByteArrayBitOutput(&semanticOutput, DCP_NULL);
    if (status == DCP_OK)
    {
        status = DCP_SemanticAudioRvqWriteFrame(semanticOutput, semanticFrame);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(semanticOutput);
    }
    if (status != DCP_OK)
    {
        return 1;
    }
    semanticBytes = DCP_BitOutputData(semanticOutput);
    semanticByteCount = DCP_BitOutputSize(semanticOutput);
    stream = DCP_NULL;
    decodedFrame = DCP_NULL;
    status = DCP_CreateByteArrayBitInput(&stream, semanticBytes, semanticByteCount);
    if (status == DCP_OK)
    {
        status = DCP_SemanticAudioRvqReadFrame(stream, &decodedFrame, DCP_NULL);
    }
    if (status == DCP_OK)
    {
        status = DCP_SemanticAudioRvqReconstruct(decodedFrame, &semanticCodebook, semanticScales,
                                                 2U, decodedReconstruction, 2U, DCP_NULL);
    }
    DCP_DestroyBitInput(stream);
    if (status != DCP_OK)
    {
        return 1;
    }
    semanticRoundTrip =
        memcmp(semanticReconstructed, decodedReconstruction, sizeof(float) * 2U) == 0 ? 1 : 0;
    DCP_SemanticAudioRvqFrameDestroy(decodedFrame);
    decodedFrame = DCP_NULL;
    semanticPrefixUnreadBytes = 0;
    for (layer = 0; layer <= 2; layer++)
    {
        DCP_BitStreamMetrics metrics;

        status = DCP_ProgressiveHintInit(&hint, 2, (dcpI64)-1, layer);
        if (status != DCP_OK)
        {
            return 1;
        }
        stream = DCP_NULL;
        prefixFrame = DCP_NULL;
        status = DCP_CreateByteArrayBitInput(&stream, semanticBytes, semanticByteCount);
        if (status == DCP_OK)
        {
            status = DCP_SemanticAudioRvqReadFrameWithHint(stream, &hint, &prefixFrame, DCP_NULL);
        }
        if (status == DCP_OK)
        {
            status = DCP_SemanticAudioRvqReconstructWithHint(prefixFrame, &semanticCodebook,
                                                             semanticScales, 2U, &hint,
                                                             prefixReconstruction, 2U, DCP_NULL);
        }
        if (status == DCP_OK && layer == 1)
        {
            status = DCP_BitInputGetMetrics(stream, &metrics);
            if (status == DCP_OK)
            {
                semanticPrefixUnreadBytes =
                    (dcpI32)(semanticByteCount - (dcpSize)((metrics.bitsRead + 7U) / 8U));
            }
        }
        DCP_DestroyBitInput(stream);
        if (status != DCP_OK)
        {
            DCP_SemanticAudioRvqFrameDestroy(prefixFrame);
            return 1;
        }
        semanticLayerErrors[layer] = radioRelativeError(semanticVector, prefixReconstruction, 2U);
        DCP_SemanticAudioRvqFrameDestroy(prefixFrame);
    }
    DCP_DestroyBitOutput(semanticOutput);
    DCP_SemanticAudioRvqFrameDestroy(semanticFrame);

    status = radioSampleAudio(8000, 256U, vocoderInput);
    if (status != DCP_OK)
    {
        return 1;
    }
    status = DCP_SinusoidalVocoderAnalyze(vocoderInput, 256U, 8000, 3U, &vocoderFrame, DCP_NULL);
    if (status != DCP_OK)
    {
        return 1;
    }
    status = DCP_SinusoidalVocoderSynthesize(&vocoderFrame, vocoderSynthesized, 256U);
    if (status != DCP_OK)
    {
        return 1;
    }
    vocoderSnr = radioSnr(vocoderInput, vocoderSynthesized, 256U);
    vocoderOutput = DCP_NULL;
    status = DCP_CreateByteArrayBitOutput(&vocoderOutput, DCP_NULL);
    if (status == DCP_OK)
    {
        status = DCP_SinusoidalVocoderEncodeTo(vocoderOutput, &vocoderFrame);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(vocoderOutput);
    }
    if (status != DCP_OK)
    {
        return 1;
    }
    stream = DCP_NULL;
    status = DCP_CreateByteArrayBitInput(&stream, DCP_BitOutputData(vocoderOutput),
                                         DCP_BitOutputSize(vocoderOutput));
    if (status == DCP_OK)
    {
        status = DCP_SinusoidalVocoderDecodeFrom(stream, &decodedVocoderFrame);
    }
    DCP_DestroyBitInput(stream);
    if (status == DCP_OK)
    {
        status = DCP_SinusoidalVocoderSynthesize(&decodedVocoderFrame, codedSynthesized, 256U);
    }
    DCP_DestroyBitOutput(vocoderOutput);
    if (status != DCP_OK)
    {
        return 1;
    }
    vocoderCodedSnr = radioSnr(vocoderInput, codedSynthesized, 256U);

    status = DCP_AprsBase91Encode(39123456, 4U, telemetry, sizeof(telemetry));
    if (status == DCP_OK)
    {
        status = DCP_AprsBase91Decode(telemetry, (dcpSize)strlen(telemetry), &aprsDecoded);
    }
    if (status != DCP_OK)
    {
        return 1;
    }
    messageLength = (dcpSize)strlen(message);
    for (bit = 0; bit < 77U; bit++)
    {
        byteIndex = (bit / 8U) % messageLength;
        payload[bit] = (dcpU8)(((message[byteIndex] >> (7U - (bit % 8U))) & 1) != 0 ? 1 : 0);
    }
    status = DCP_Ft8CrcAppend(payload, 77U, framed, 91U);
    if (status == DCP_OK)
    {
        status = DCP_Ft8CrcVerify(framed, 91U, &valid);
    }
    if (status == DCP_OK)
    {
        status = DCP_Ft8LdpcEncode(framed, 91U, codeword, 174U);
    }
    if (status == DCP_OK)
    {
        status = DCP_Ft8LdpcVerify(codeword, 174U, &ldpcValid);
    }
    if (status != DCP_OK)
    {
        return 1;
    }
    for (index = 0; index < 174U; index++)
    {
        corrupted[index] = codeword[index];
    }
    corrupted[173] = (dcpU8)(corrupted[173] == 0 ? 1 : 0);
    status = DCP_Ft8LdpcVerify(corrupted, 174U, &ldpcCorruptRejected);
    if (status != DCP_OK)
    {
        return 1;
    }
    ldpcCorruptRejected = ldpcCorruptRejected != 0 ? DCP_FALSE : DCP_TRUE;
    framed[0] = (dcpU8)(framed[0] == 0 ? 1 : 0);
    status = DCP_Ft8CrcVerify(framed, 91U, &corruptRejected);
    if (status != DCP_OK)
    {
        return 1;
    }
    corruptRejected = corruptRejected != 0 ? DCP_FALSE : DCP_TRUE;
    ft8Ok = (valid != 0 && corruptRejected != 0) ? DCP_TRUE : DCP_FALSE;
    ldpcOk = (ldpcValid != 0 && ldpcCorruptRejected != 0) ? DCP_TRUE : DCP_FALSE;

    for (fountainIndex = 0; fountainIndex < 600U; fountainIndex++)
    {
        fountainData[fountainIndex] = (dcpU8)((fountainIndex * 31U + 7U) & 0xFFU);
    }
    blockSize = 64U;
    blockCount = (600U + blockSize - 1U) / blockSize;
    symbolCount = blockCount * 5U;
    symbols = DCP_NULL;
    status = DCP_XorFountainEncode(fountainData, 600U, blockSize, symbolCount, 12345, &symbols,
                                   DCP_NULL);
    if (status != DCP_OK)
    {
        return 1;
    }
    decoder = DCP_NULL;
    status = DCP_XorFountainDecoderCreate(&decoder, blockCount, blockSize, DCP_NULL);
    if (status != DCP_OK)
    {
        DCP_XorFountainSymbolsDestroy(symbols);
        return 1;
    }
    for (index = blockCount; status == DCP_OK && index < symbolCount; index++)
    {
        const DCP_XorFountainSymbol *symbol;

        symbol = DCP_XorFountainSymbolsGet(symbols, index);
        status = DCP_XorFountainDecoderAddSymbol(decoder, symbol, &added);
    }
    complete = DCP_XorFountainDecoderIsComplete(decoder);
    fountainLtDecoded = DCP_FALSE;
    if (status == DCP_OK && complete != 0)
    {
        status = DCP_XorFountainDecoderDecodeData(decoder, fountainDecoded, 600U, 600U);
        if (status == DCP_OK && memcmp(fountainData, fountainDecoded, 600U) == 0)
        {
            fountainLtDecoded = DCP_TRUE;
        }
    }
    DCP_XorFountainDecoderDestroy(decoder);
    DCP_XorFountainSymbolsDestroy(symbols);
    if (status != DCP_OK)
    {
        return 1;
    }

    printf("Audio/radio: RVQ stages=%lu err=%.3f semanticScales=2 semanticErr=%.3f "
           "layers=[%.6f, %.6f, %.6f] unread=%d vocoder=%lu SNR=%.1f/%.1f dB APRS=%s(%lu) "
           "FT8=%s LDPC=%s fountain=%lu/%s\n",
           (unsigned long)4, rvqError, semanticRelativeError, semanticLayerErrors[0],
           semanticLayerErrors[1], semanticLayerErrors[2], semanticPrefixUnreadBytes,
           (unsigned long)vocoderFrame.sinusoidCount, vocoderSnr, vocoderCodedSnr, telemetry,
           (unsigned long)aprsDecoded, ft8Ok != 0 ? "true" : "false",
           ldpcOk != 0 ? "true" : "false", (unsigned long)blockCount,
           fountainLtDecoded != 0 ? "true" : "false");
    (void)semanticRoundTrip;
    return 0;
}
