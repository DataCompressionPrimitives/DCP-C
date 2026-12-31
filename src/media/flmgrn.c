#include "dcp/media/flmgrn.h"

#include "mathutil.h"

#define DCP_FILM_GRAIN_MAXIMUM_PARAMETER 255
#define DCP_FILM_GRAIN_SAMPLE_BIAS 128

struct DCP_FilmGrainSideChannel
{
    const DCP_Allocator *allocator;
    dcpI32 intensity;
    dcpI32 correlation;
    dcpU64 seed;
};

DCP_Status DCP_FilmGrainSideChannelCreate(DCP_FilmGrainSideChannel **out, dcpI32 intensity,
                                          dcpI32 correlation, dcpU64 seed,
                                          const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_FilmGrainSideChannel *grain;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (intensity < 0 || intensity > DCP_FILM_GRAIN_MAXIMUM_PARAMETER || correlation < 0 ||
        correlation > DCP_FILM_GRAIN_MAXIMUM_PARAMETER)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    grain = (DCP_FilmGrainSideChannel *)DCP_AllocatorAllocate(selected,
                                                              sizeof(DCP_FilmGrainSideChannel));
    if (grain == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    grain->allocator = selected;
    grain->intensity = intensity;
    grain->correlation = correlation;
    grain->seed = seed;
    *out = grain;
    return DCP_OK;
}

void DCP_FilmGrainSideChannelDestroy(DCP_FilmGrainSideChannel *grain)
{
    if (grain == DCP_NULL)
    {
        return;
    }
    DCP_AllocatorDeallocate(grain->allocator, grain);
}

dcpI32 DCP_FilmGrainSideChannelIntensity(const DCP_FilmGrainSideChannel *grain)
{
    return grain == DCP_NULL ? 0 : grain->intensity;
}

dcpI32 DCP_FilmGrainSideChannelCorrelation(const DCP_FilmGrainSideChannel *grain)
{
    return grain == DCP_NULL ? 0 : grain->correlation;
}

dcpU64 DCP_FilmGrainSideChannelSeed(const DCP_FilmGrainSideChannel *grain)
{
    return grain == DCP_NULL ? 0 : grain->seed;
}

static dcpI32 dcpFilmGrainArithmeticShift8(dcpI32 value)
{
    if (value >= 0)
    {
        return value / 256;
    }
    return -(((-value) + 255) / 256);
}

DCP_Status DCP_FilmGrainSideChannelGenerate(const DCP_FilmGrainSideChannel *grain, dcpU8 *samples,
                                            dcpSize sampleCount)
{
    dcpU64 state;
    dcpI32 previous;
    dcpSize index;
    dcpI32 noise;
    dcpI32 correlated;
    dcpI32 result;

    if (grain == DCP_NULL || (samples == DCP_NULL && sampleCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    state = grain->seed == 0 ? DCP_MEDIA_MIX_GAMMA : grain->seed;
    previous = 0;
    for (index = 0; index < sampleCount; index++)
    {
        state = dcpMediaMix64(state);
        noise = (dcpI32)((state >> 56) & (dcpU64)0xFF) - 128;
        correlated = dcpFilmGrainArithmeticShift8(
            previous * grain->correlation +
            noise * (DCP_FILM_GRAIN_MAXIMUM_PARAMETER - grain->correlation));
        result = DCP_FILM_GRAIN_SAMPLE_BIAS +
                 dcpFilmGrainArithmeticShift8(correlated * grain->intensity);
        if (result < 0)
        {
            result = 0;
        }
        if (result > DCP_FILM_GRAIN_MAXIMUM_PARAMETER)
        {
            result = DCP_FILM_GRAIN_MAXIMUM_PARAMETER;
        }
        samples[index] = (dcpU8)result;
        previous = correlated;
    }
    return DCP_OK;
}
