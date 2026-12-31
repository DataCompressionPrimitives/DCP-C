#include "dcp/media/lattmp.h"

#define DCP_LATENT_TEMPORAL_SCALE 8U

static dcpI32 dcpLatentTemporalRoundDiv8(dcpI64 sum)
{
    dcpI64 adjusted;

    adjusted = sum + 4;
    if (adjusted >= 0)
    {
        return (dcpI32)(adjusted / 8);
    }
    return (dcpI32)(-(((-adjusted) + 7) / 8));
}

DCP_Status DCP_LatentTemporalConditionerDownsample8(const dcpI16 *frames, dcpSize frameSamples,
                                                    dcpSize frameLength, dcpI32 *latent,
                                                    dcpSize latentCapacity)
{
    dcpSize groupSamples;
    dcpSize outputSamples;
    dcpSize outputFrames;
    dcpSize frame;
    dcpSize pixel;
    dcpSize sample;
    dcpI64 sum;

    if (frames == DCP_NULL || latent == DCP_NULL || frameLength == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (frameLength > ((dcpSize)-1) / DCP_LATENT_TEMPORAL_SCALE)
    {
        return DCP_ERROR_OVERFLOW;
    }
    groupSamples = frameLength * DCP_LATENT_TEMPORAL_SCALE;
    if (frameSamples == 0 || frameSamples % groupSamples != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    outputSamples = frameSamples / DCP_LATENT_TEMPORAL_SCALE;
    if (latentCapacity < outputSamples)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    outputFrames = frameSamples / groupSamples;
    for (frame = 0; frame < outputFrames; frame++)
    {
        for (pixel = 0; pixel < frameLength; pixel++)
        {
            sum = 0;
            for (sample = 0; sample < DCP_LATENT_TEMPORAL_SCALE; sample++)
            {
                sum += (dcpI64)
                    frames[(frame * DCP_LATENT_TEMPORAL_SCALE + sample) * frameLength + pixel];
            }
            latent[frame * frameLength + pixel] = dcpLatentTemporalRoundDiv8(sum);
        }
    }
    return DCP_OK;
}

DCP_Status DCP_LatentTemporalConditionerUpsample8(const dcpI32 *latent, dcpSize latentLength,
                                                  dcpSize outputFrameCount, dcpSize frameLength,
                                                  dcpI16 *frames, dcpSize framesCapacity)
{
    dcpSize latentFrames;
    dcpSize required;
    dcpSize frame;
    dcpSize pixel;
    dcpSize latentFrame;
    dcpI32 value;

    if (latent == DCP_NULL || frameLength == 0 || (frames == DCP_NULL && outputFrameCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (latentLength % frameLength != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    latentFrames = latentLength / frameLength;
    if (latentFrames == 0 && outputFrameCount > 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (frameLength != 0 && outputFrameCount > ((dcpSize)-1) / frameLength)
    {
        return DCP_ERROR_OVERFLOW;
    }
    required = outputFrameCount * frameLength;
    if (framesCapacity < required)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (frame = 0; frame < outputFrameCount; frame++)
    {
        latentFrame = frame / DCP_LATENT_TEMPORAL_SCALE;
        if (latentFrame >= latentFrames)
        {
            latentFrame = latentFrames - 1;
        }
        for (pixel = 0; pixel < frameLength; pixel++)
        {
            value = latent[latentFrame * frameLength + pixel];
            if (value < -32768)
            {
                value = -32768;
            }
            if (value > 32767)
            {
                value = 32767;
            }
            frames[frame * frameLength + pixel] = (dcpI16)value;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_LatentTemporalConditionerBlendRefresh(const dcpI16 *inter, const dcpI16 *intra,
                                                     dcpSize sampleCount, dcpSize blockSize,
                                                     const dcpU8 *refreshedBlocks,
                                                     dcpSize refreshedBlockCount, dcpI16 *result,
                                                     dcpSize resultCapacity)
{
    dcpSize block;
    dcpSize start;
    dcpSize index;
    const dcpI16 *source;

    if (inter == DCP_NULL || intra == DCP_NULL || refreshedBlocks == DCP_NULL ||
        result == DCP_NULL || blockSize == 0 || sampleCount % blockSize != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (refreshedBlockCount != sampleCount / blockSize)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (resultCapacity < sampleCount)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (block = 0; block < refreshedBlockCount; block++)
    {
        start = block * blockSize;
        source = refreshedBlocks[block] != 0 ? intra : inter;
        for (index = 0; index < blockSize; index++)
        {
            result[start + index] = source[start + index];
        }
    }
    return DCP_OK;
}
