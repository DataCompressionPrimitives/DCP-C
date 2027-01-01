#include <dcp/dcp.h>

#include "exmetric.h"
#include "exstream.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define MP3_FRAME_SIZE 576U

static const dcpU8 mp3Magic[7] = {'D', 'C', 'P', 'M', 'P', '3', 1};

static DCP_Status mp3RangeEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                                 void *userData)
{
    (void)userData;
    return DCP_RangeEncode(output, input, length);
}

static DCP_Status mp3RangeDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                                 void *userData)
{
    (void)userData;
    return DCP_RangeDecode(input, output, length);
}

static double mp3RoundHalfUp(double value)
{
    return floor(value + 0.5);
}

static dcpI16 mp3ClampSample(double value)
{
    double rounded;

    rounded = mp3RoundHalfUp(value);
    if (rounded < -32768.0)
    {
        return (dcpI16)-32768;
    }
    if (rounded > 32767.0)
    {
        return (dcpI16)32767;
    }
    return (dcpI16)rounded;
}

static dcpI8 mp3SignedByte(dcpU8 value)
{
    if (value >= 128U)
    {
        return (dcpI8)((int)value - 256);
    }
    return (dcpI8)value;
}

static DCP_Status mp3SampleAudio(dcpI16 *samples, dcpSize sampleCount, double sampleRate,
                                 const DCP_Allocator *allocator)
{
    double *fundamental;
    double *secondHarmonic;
    double *thirdHarmonic;
    dcpSize index;
    double envelope;
    double value;
    DCP_Status status;

    fundamental = (double *)DCP_AllocatorAllocate(allocator, sampleCount * sizeof(double));
    secondHarmonic = (double *)DCP_AllocatorAllocate(allocator, sampleCount * sizeof(double));
    thirdHarmonic = (double *)DCP_AllocatorAllocate(allocator, sampleCount * sizeof(double));
    if (fundamental == DCP_NULL || secondHarmonic == DCP_NULL || thirdHarmonic == DCP_NULL)
    {
        if (fundamental != DCP_NULL)
        {
            DCP_AllocatorDeallocate(allocator, fundamental);
        }
        if (secondHarmonic != DCP_NULL)
        {
            DCP_AllocatorDeallocate(allocator, secondHarmonic);
        }
        if (thirdHarmonic != DCP_NULL)
        {
            DCP_AllocatorDeallocate(allocator, thirdHarmonic);
        }
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_WaveGeneratorSine(sampleCount, 220.0, sampleRate, 0.55, fundamental);
    if (status == DCP_OK)
    {
        status = DCP_WaveGeneratorSine(sampleCount, 440.0, sampleRate, 0.25, secondHarmonic);
    }
    if (status == DCP_OK)
    {
        status = DCP_WaveGeneratorSine(sampleCount, 880.0, sampleRate, 0.12, thirdHarmonic);
    }
    if (status == DCP_OK)
    {
        for (index = 0; index < sampleCount; index++)
        {
            envelope = 0.25 + 0.75 * exp(-3.0 * (double)index / sampleRate);
            value = envelope * (fundamental[index] + secondHarmonic[index] + thirdHarmonic[index]);
            samples[index] = mp3ClampSample(value * 22000.0);
        }
    }
    DCP_AllocatorDeallocate(allocator, fundamental);
    DCP_AllocatorDeallocate(allocator, secondHarmonic);
    DCP_AllocatorDeallocate(allocator, thirdHarmonic);
    return status;
}

static DCP_Status mp3CopyOutput(EX_Buffer *out, DCP_BitOutput *output,
                                const DCP_Allocator *allocator)
{
    dcpSize length;
    dcpU8 *copy;

    length = DCP_BitOutputSize(output);
    out->data = DCP_NULL;
    out->length = 0;
    if (length == 0)
    {
        return DCP_OK;
    }
    copy = (dcpU8 *)DCP_AllocatorAllocate(allocator, length);
    if (copy == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    memcpy(copy, DCP_BitOutputData(output), length);
    out->data = copy;
    out->length = length;
    return DCP_OK;
}

static DCP_Status mp3Encode(EX_Buffer *out, const dcpI16 *samples, dcpSize sampleCount,
                            const DCP_Allocator *allocator)
{
    static double samplesInFrame[MP3_FRAME_SIZE];
    static double normalized[MP3_FRAME_SIZE];
    static dcpI32 quantizedValues[MP3_FRAME_SIZE];
    static dcpU8 quantized[MP3_FRAME_SIZE];
    DCP_BitOutput *output;
    dcpSize frameCount;
    dcpSize frame;
    dcpSize n;
    dcpSize sampleIndex;
    double peak;
    double value;
    double step;
    float stepFloat;
    dcpU32 stepBits;
    EX_Buffer compressed;
    DCP_Status status;

    if (out == DCP_NULL || samples == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (sizeof(float) != 4U)
    {
        return DCP_ERROR_UNSUPPORTED;
    }
    out->data = DCP_NULL;
    out->length = 0;
    output = DCP_NULL;
    compressed.data = DCP_NULL;
    compressed.length = 0;
    frameCount = (sampleCount + MP3_FRAME_SIZE - 1U) / MP3_FRAME_SIZE;
    status = DCP_CreateByteArrayBitOutput(&output, allocator);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBytes(output, mp3Magic, (dcpSize)sizeof(mp3Magic));
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerWrite(output, 32U, (dcpU64)sampleCount);
    }
    for (frame = 0; status == DCP_OK && frame < frameCount; frame++)
    {
        for (n = 0; n < MP3_FRAME_SIZE; n++)
        {
            sampleIndex = frame * MP3_FRAME_SIZE + n;
            samplesInFrame[n] = sampleIndex < sampleCount ? (double)samples[sampleIndex] : 0.0;
        }
        status = DCP_DiscreteCosineTransformForward(samplesInFrame, normalized, MP3_FRAME_SIZE);
        if (status != DCP_OK)
        {
            break;
        }
        peak = 0.0;
        for (n = 0; n < MP3_FRAME_SIZE; n++)
        {
            value = fabs(normalized[n]);
            if (value > peak)
            {
                peak = value;
            }
        }
        step = peak > 0.0 ? peak / 127.0 : 1.0;
        status = DCP_ScalarQuantize(normalized, MP3_FRAME_SIZE, step, quantizedValues);
        if (status != DCP_OK)
        {
            break;
        }
        for (n = 0; n < MP3_FRAME_SIZE; n++)
        {
            value = (double)quantizedValues[n];
            if (value < -128.0 || value > 127.0)
            {
                status = DCP_ERROR_OVERFLOW;
                break;
            }
            quantized[n] = (dcpU8)((dcpU32)quantizedValues[n] & 0xFFU);
        }
        if (status != DCP_OK)
        {
            break;
        }
        status = EX_StreamEncode(&compressed, mp3RangeEncode, DCP_NULL, quantized,
                                 (dcpSize)MP3_FRAME_SIZE);
        if (status != DCP_OK)
        {
            break;
        }
        stepFloat = (float)step;
        stepBits = 0;
        memcpy(&stepBits, &stepFloat, sizeof(float));
        status = DCP_UnsignedIntegerWrite(output, 32U, (dcpU64)stepBits);
        if (status == DCP_OK)
        {
            status = DCP_UnsignedIntegerWrite(output, 32U, (dcpU64)compressed.length);
        }
        if (status == DCP_OK)
        {
            status = DCP_BitOutputWriteBytes(output, compressed.data, compressed.length);
        }
        EX_BufferFree(&compressed);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(output);
    }
    if (status == DCP_OK)
    {
        status = mp3CopyOutput(out, output, allocator);
    }
    if (output != DCP_NULL)
    {
        DCP_DestroyBitOutput(output);
    }
    EX_BufferFree(&compressed);
    if (status != DCP_OK)
    {
        out->data = DCP_NULL;
        out->length = 0;
    }
    return status;
}

static DCP_Status mp3Decode(dcpI16 **outSamples, dcpSize *outCount, const dcpU8 *encoded,
                            dcpSize encodedLength, const DCP_Allocator *allocator)
{
    static double spectrum[MP3_FRAME_SIZE];
    static double samplesOut[MP3_FRAME_SIZE];
    static dcpI8 signedQuantized[MP3_FRAME_SIZE];
    DCP_BitInput *input;
    dcpU8 magic[7];
    dcpU64 value;
    dcpSize sampleCount;
    dcpSize outputPosition;
    dcpI16 *output;
    DCP_Status status;

    if (outSamples == DCP_NULL || outCount == DCP_NULL || encoded == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (sizeof(float) != 4U)
    {
        return DCP_ERROR_UNSUPPORTED;
    }
    *outSamples = DCP_NULL;
    *outCount = 0;
    input = DCP_NULL;
    output = DCP_NULL;
    sampleCount = 0;
    status = DCP_CreateByteArrayBitInput(&input, encoded, encodedLength);
    if (status == DCP_OK)
    {
        status = DCP_BitInputReadBytes(input, magic, (dcpSize)sizeof(magic));
    }
    if (status == DCP_OK && memcmp(magic, mp3Magic, sizeof(magic)) != 0)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status == DCP_OK)
    {
        status = DCP_UnsignedIntegerRead(input, 32U, &value);
    }
    if (status == DCP_OK && value > (dcpU64)0x7FFFFFFF)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    if (status == DCP_OK)
    {
        sampleCount = (dcpSize)value;
        if (sampleCount > ((dcpSize)-1) / sizeof(dcpI16))
        {
            status = DCP_ERROR_OVERFLOW;
        }
    }
    if (status == DCP_OK && sampleCount != 0)
    {
        output = (dcpI16 *)DCP_AllocatorAllocate(allocator, sampleCount * sizeof(dcpI16));
        if (output == DCP_NULL)
        {
            status = DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    if (status == DCP_OK)
    {
        sampleCount = (dcpSize)value;
        outputPosition = 0;
        while (status == DCP_OK && outputPosition < sampleCount)
        {
            dcpU64 stepRaw;
            dcpU64 payloadRaw;
            dcpSize payloadLength;
            dcpU8 *compressed;
            dcpU32 raw32;
            float stepFloat;
            double step;
            EX_Buffer quantized;
            dcpSize n;

            compressed = DCP_NULL;
            quantized.data = DCP_NULL;
            quantized.length = 0;
            payloadLength = 0;
            raw32 = 0;
            status = DCP_UnsignedIntegerRead(input, 32U, &stepRaw);
            if (status == DCP_OK)
            {
                status = DCP_UnsignedIntegerRead(input, 32U, &payloadRaw);
            }
            if (status == DCP_OK && payloadRaw > (dcpU64)encodedLength)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
            }
            if (status == DCP_OK)
            {
                payloadLength = (dcpSize)payloadRaw;
                if (payloadLength != 0)
                {
                    compressed = (dcpU8 *)DCP_AllocatorAllocate(allocator, payloadLength);
                    if (compressed == DCP_NULL)
                    {
                        status = DCP_ERROR_OUT_OF_MEMORY;
                    }
                }
            }
            if (status == DCP_OK)
            {
                status = DCP_BitInputReadBytes(input, compressed, payloadLength);
            }
            if (status == DCP_OK)
            {
                status = EX_StreamDecode(&quantized, mp3RangeDecode, DCP_NULL, compressed,
                                         payloadLength, (dcpSize)MP3_FRAME_SIZE);
            }
            if (status == DCP_OK && quantized.length != (dcpSize)MP3_FRAME_SIZE)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
            }
            if (status == DCP_OK)
            {
                stepFloat = 0.0f;
                raw32 = (dcpU32)stepRaw;
                memcpy(&stepFloat, &raw32, sizeof(float));
                step = (double)stepFloat;
                for (n = 0; n < MP3_FRAME_SIZE; n++)
                {
                    signedQuantized[n] = mp3SignedByte(quantized.data[n]);
                }
                status = DCP_ScalarDequantizeBytes(signedQuantized, (dcpSize)MP3_FRAME_SIZE, step,
                                                   spectrum);
            }
            if (status == DCP_OK)
            {
                status = DCP_DiscreteCosineTransformInverse(spectrum, samplesOut,
                                                            (dcpSize)MP3_FRAME_SIZE);
            }
            if (status == DCP_OK)
            {
                for (n = 0; n < MP3_FRAME_SIZE && outputPosition < sampleCount; n++)
                {
                    output[outputPosition] = mp3ClampSample(samplesOut[n]);
                    outputPosition++;
                }
            }
            EX_BufferFree(&quantized);
            if (compressed != DCP_NULL)
            {
                DCP_AllocatorDeallocate(allocator, compressed);
            }
        }
        if (status == DCP_OK)
        {
            *outSamples = output;
            *outCount = sampleCount;
        }
    }
    if (status != DCP_OK && output != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, output);
    }
    if (input != DCP_NULL)
    {
        DCP_DestroyBitInput(input);
    }
    return status;
}

int main(void)
{
    const DCP_Allocator *allocator;
    dcpSize sampleCount;
    dcpI16 *original;
    dcpI16 *decoded;
    dcpSize decodedCount;
    EX_Buffer encoded;
    DCP_Status status;
    double snr;

    allocator = DCP_DefaultAllocator();
    sampleCount = (dcpSize)MP3_FRAME_SIZE * 4U;
    original = (dcpI16 *)DCP_AllocatorAllocate(allocator, sampleCount * sizeof(dcpI16));
    if (original == DCP_NULL)
    {
        return 1;
    }
    status = mp3SampleAudio(original, sampleCount, 8000.0, allocator);
    encoded.data = DCP_NULL;
    encoded.length = 0;
    if (status == DCP_OK)
    {
        status = mp3Encode(&encoded, original, sampleCount, allocator);
    }
    decoded = DCP_NULL;
    decodedCount = 0;
    if (status == DCP_OK)
    {
        status = mp3Decode(&decoded, &decodedCount, encoded.data, encoded.length, allocator);
    }
    snr = 0.0;
    if (status == DCP_OK && decodedCount == sampleCount)
    {
        snr = EX_Snr(original, decoded, sampleCount);
    }
    printf("MP3-style audio: %lu samples -> %lu bytes (raw PCM %lu bytes), SNR=%.2f dB\n",
           (unsigned long)sampleCount, (unsigned long)encoded.length,
           (unsigned long)(sampleCount * 2U), snr);
    if (decoded != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, decoded);
    }
    EX_BufferFree(&encoded);
    DCP_AllocatorDeallocate(allocator, original);
    return status == DCP_OK && decodedCount == sampleCount && snr > 20.0 ? 0 : 1;
}
