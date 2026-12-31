#include "dcp/gfx/splatt.h"

#include "dcp/sig/dwt.h"

struct DCP_SplatAttributeAtlas
{
    const DCP_Allocator *allocator;
    dcpSize width;
    dcpSize height;
    dcpSize channels;
    dcpSize pixels;
    float **planes;
    float *data;
};

DCP_Status DCP_SplatAttributeAtlasCreate(dcpSize width, dcpSize height, dcpSize channels,
                                         const float *const *planes, const DCP_Allocator *allocator,
                                         DCP_SplatAttributeAtlas **out)
{
    const DCP_Allocator *selected;
    DCP_SplatAttributeAtlas *atlas;
    dcpSize pixels;
    dcpSize total;
    dcpSize channel;
    dcpSize index;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (width == 0 || height == 0 || channels == 0 || planes == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (width > ((dcpSize)-1) / height)
    {
        return DCP_ERROR_OVERFLOW;
    }
    pixels = width * height;
    if (pixels > ((dcpSize)-1) / sizeof(float))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (channels > ((dcpSize)-1) / pixels || channels > ((dcpSize)-1) / sizeof(float *))
    {
        return DCP_ERROR_OVERFLOW;
    }
    total = channels * pixels;
    if (total > ((dcpSize)-1) / sizeof(float))
    {
        return DCP_ERROR_OVERFLOW;
    }
    for (channel = 0; channel < channels; channel++)
    {
        if (planes[channel] == DCP_NULL)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    selected = allocator != DCP_NULL ? allocator : DCP_DefaultAllocator();
    atlas = (DCP_SplatAttributeAtlas *)DCP_AllocatorAllocate(
        selected, (dcpSize)sizeof(DCP_SplatAttributeAtlas));
    if (atlas == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    atlas->planes = (float **)DCP_AllocatorAllocate(selected, channels * sizeof(float *));
    atlas->data = (float *)DCP_AllocatorAllocate(selected, total * sizeof(float));
    if (atlas->planes == DCP_NULL || atlas->data == DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, atlas->planes);
        DCP_AllocatorDeallocate(selected, atlas->data);
        DCP_AllocatorDeallocate(selected, atlas);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    atlas->allocator = selected;
    atlas->width = width;
    atlas->height = height;
    atlas->channels = channels;
    atlas->pixels = pixels;
    for (channel = 0; channel < channels; channel++)
    {
        atlas->planes[channel] = atlas->data + channel * pixels;
        for (index = 0; index < pixels; index++)
        {
            atlas->data[channel * pixels + index] = planes[channel][index];
        }
    }
    *out = atlas;
    return DCP_OK;
}

DCP_Status DCP_SplatAttributeAtlasFromSplats(const DCP_GaussianSplat *const *splats, dcpSize count,
                                             const DCP_Allocator *allocator,
                                             DCP_SplatAttributeAtlas **out)
{
    const DCP_Allocator *selected;
    dcpSize minimum;
    dcpSize width;
    dcpSize height;
    dcpSize pixels;
    dcpSize total;
    dcpSize index;
    dcpSize harmonicCount;
    dcpSize harmonic;
    dcpU32 axis;
    float *temp;
    const float **view;
    const DCP_GaussianSplat *splat;
    float position[3];
    float scale[3];
    float opacity;
    float *harmonics;
    DCP_Status status;
    DCP_Status getStatus;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (splats == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < count; index++)
    {
        if (splats[index] == DCP_NULL)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    minimum = count > 1 ? count : 1;
    width = 1;
    while (width <= ((dcpSize)-1) / width && width * width < minimum)
    {
        width <<= 1;
    }
    height = count == 0 ? 1 : (count - 1) / width + 1;
    if (height == 0)
    {
        height = 1;
    }
    if (width > ((dcpSize)-1) / height)
    {
        return DCP_ERROR_OVERFLOW;
    }
    pixels = width * height;
    if (pixels > ((dcpSize)-1) / 10 || pixels * 10 > ((dcpSize)-1) / sizeof(float))
    {
        return DCP_ERROR_OVERFLOW;
    }
    total = pixels * 10;
    selected = allocator != DCP_NULL ? allocator : DCP_DefaultAllocator();
    temp = (float *)DCP_AllocatorAllocate(selected, total * sizeof(float));
    view = (const float **)DCP_AllocatorAllocate(selected, 10 * sizeof(const float *));
    if (temp == DCP_NULL || view == DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, temp);
        DCP_AllocatorDeallocate(selected, view);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < total; index++)
    {
        temp[index] = 0.0f;
    }
    for (index = 0; index < 10; index++)
    {
        view[index] = temp + index * pixels;
    }
    for (index = 0; index < count; index++)
    {
        splat = splats[index];
        status = DCP_GaussianSplatGetPosition(splat, position);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(selected, temp);
            DCP_AllocatorDeallocate(selected, view);
            return status;
        }
        status = DCP_GaussianSplatGetScale(splat, scale);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(selected, temp);
            DCP_AllocatorDeallocate(selected, view);
            return status;
        }
        status = DCP_GaussianSplatGetOpacity(splat, &opacity);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(selected, temp);
            DCP_AllocatorDeallocate(selected, view);
            return status;
        }
        for (axis = 0; axis < 3; axis++)
        {
            temp[axis * pixels + index] = position[axis];
            temp[(3 + axis) * pixels + index] = scale[axis];
        }
        temp[6 * pixels + index] = opacity;
        harmonicCount = DCP_GaussianSplatHarmonicCount(splat);
        if (harmonicCount > 0)
        {
            if (harmonicCount > ((dcpSize)-1) / sizeof(float))
            {
                DCP_AllocatorDeallocate(selected, temp);
                DCP_AllocatorDeallocate(selected, view);
                return DCP_ERROR_OVERFLOW;
            }
            harmonics = (float *)DCP_AllocatorAllocate(selected, harmonicCount * sizeof(float));
            if (harmonics == DCP_NULL)
            {
                DCP_AllocatorDeallocate(selected, temp);
                DCP_AllocatorDeallocate(selected, view);
                return DCP_ERROR_OUT_OF_MEMORY;
            }
            status = DCP_GaussianSplatGetSphericalHarmonics(splat, harmonics, harmonicCount);
            if (status != DCP_OK)
            {
                DCP_AllocatorDeallocate(selected, harmonics);
                DCP_AllocatorDeallocate(selected, temp);
                DCP_AllocatorDeallocate(selected, view);
                return status;
            }
            for (harmonic = 0; harmonic < 3 && harmonic < harmonicCount; harmonic++)
            {
                temp[(7 + harmonic) * pixels + index] = harmonics[harmonic];
            }
            DCP_AllocatorDeallocate(selected, harmonics);
        }
    }
    getStatus = DCP_SplatAttributeAtlasCreate(width, height, 10, view, selected, out);
    DCP_AllocatorDeallocate(selected, temp);
    DCP_AllocatorDeallocate(selected, view);
    return getStatus;
}

DCP_Status DCP_SplatAttributeAtlasDestroy(DCP_SplatAttributeAtlas *atlas)
{
    if (atlas == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    DCP_AllocatorDeallocate(atlas->allocator, atlas->planes);
    DCP_AllocatorDeallocate(atlas->allocator, atlas->data);
    DCP_AllocatorDeallocate(atlas->allocator, atlas);
    return DCP_OK;
}

dcpSize DCP_SplatAttributeAtlasWidth(const DCP_SplatAttributeAtlas *atlas)
{
    return atlas != DCP_NULL ? atlas->width : 0;
}

dcpSize DCP_SplatAttributeAtlasHeight(const DCP_SplatAttributeAtlas *atlas)
{
    return atlas != DCP_NULL ? atlas->height : 0;
}

dcpSize DCP_SplatAttributeAtlasChannels(const DCP_SplatAttributeAtlas *atlas)
{
    return atlas != DCP_NULL ? atlas->channels : 0;
}

DCP_Status DCP_SplatAttributeAtlasGetPlane(const DCP_SplatAttributeAtlas *atlas, dcpSize channel,
                                           float *plane, dcpSize capacity)
{
    dcpSize index;

    if (atlas == DCP_NULL || plane == DCP_NULL || channel >= atlas->channels)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (capacity < atlas->pixels)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < atlas->pixels; index++)
    {
        plane[index] = atlas->planes[channel][index];
    }
    return DCP_OK;
}

static DCP_Status dcpAtlasTransform(const DCP_SplatAttributeAtlas *atlas, dcpBool forward,
                                    const DCP_Allocator *allocator, DCP_SplatAttributeAtlas **out)
{
    const DCP_Allocator *selected;
    float *buffer;
    const float **view;
    double *dinput;
    double *doutput;
    dcpSize total;
    dcpSize channel;
    dcpSize index;
    DCP_Status status;

    if (atlas == DCP_NULL || out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (atlas->channels > ((dcpSize)-1) / atlas->pixels ||
        atlas->channels > ((dcpSize)-1) / sizeof(float *))
    {
        return DCP_ERROR_OVERFLOW;
    }
    total = atlas->channels * atlas->pixels;
    if (total > ((dcpSize)-1) / sizeof(float))
    {
        return DCP_ERROR_OVERFLOW;
    }
    selected = allocator != DCP_NULL ? allocator : DCP_DefaultAllocator();
    buffer = (float *)DCP_AllocatorAllocate(selected, total * sizeof(float));
    view = (const float **)DCP_AllocatorAllocate(selected, atlas->channels * sizeof(const float *));
    dinput = DCP_NULL;
    doutput = DCP_NULL;
    if ((atlas->pixels & 1) == 0 && atlas->pixels > 0)
    {
        if (atlas->pixels > ((dcpSize)-1) / sizeof(double))
        {
            DCP_AllocatorDeallocate(selected, buffer);
            DCP_AllocatorDeallocate(selected, view);
            return DCP_ERROR_OVERFLOW;
        }
        dinput = (double *)DCP_AllocatorAllocate(selected, atlas->pixels * sizeof(double));
        doutput = (double *)DCP_AllocatorAllocate(selected, atlas->pixels * sizeof(double));
    }
    if (buffer == DCP_NULL || view == DCP_NULL ||
        (((atlas->pixels & 1) == 0) && (dinput == DCP_NULL || doutput == DCP_NULL)))
    {
        DCP_AllocatorDeallocate(selected, buffer);
        DCP_AllocatorDeallocate(selected, view);
        DCP_AllocatorDeallocate(selected, dinput);
        DCP_AllocatorDeallocate(selected, doutput);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (channel = 0; channel < atlas->channels; channel++)
    {
        view[channel] = buffer + channel * atlas->pixels;
        if ((atlas->pixels & 1) != 0)
        {
            for (index = 0; index < atlas->pixels; index++)
            {
                buffer[channel * atlas->pixels + index] = atlas->planes[channel][index];
            }
        }
        else
        {
            for (index = 0; index < atlas->pixels; index++)
            {
                dinput[index] = (double)atlas->planes[channel][index];
            }
            if (forward)
            {
                status = DCP_DiscreteWaveletTransformLift53Forward(dinput, doutput, atlas->pixels);
            }
            else
            {
                status = DCP_DiscreteWaveletTransformLift53Inverse(dinput, doutput, atlas->pixels);
            }
            if (status != DCP_OK)
            {
                DCP_AllocatorDeallocate(selected, buffer);
                DCP_AllocatorDeallocate(selected, view);
                DCP_AllocatorDeallocate(selected, dinput);
                DCP_AllocatorDeallocate(selected, doutput);
                return status;
            }
            for (index = 0; index < atlas->pixels; index++)
            {
                buffer[channel * atlas->pixels + index] = (float)doutput[index];
            }
        }
    }
    status = DCP_SplatAttributeAtlasCreate(atlas->width, atlas->height, atlas->channels, view,
                                           selected, out);
    DCP_AllocatorDeallocate(selected, buffer);
    DCP_AllocatorDeallocate(selected, view);
    DCP_AllocatorDeallocate(selected, dinput);
    DCP_AllocatorDeallocate(selected, doutput);
    return status;
}

DCP_Status DCP_SplatAttributeAtlasWaveletForward(const DCP_SplatAttributeAtlas *atlas,
                                                 const DCP_Allocator *allocator,
                                                 DCP_SplatAttributeAtlas **out)
{
    return dcpAtlasTransform(atlas, DCP_TRUE, allocator, out);
}

DCP_Status DCP_SplatAttributeAtlasWaveletInverse(const DCP_SplatAttributeAtlas *atlas,
                                                 const DCP_Allocator *allocator,
                                                 DCP_SplatAttributeAtlas **out)
{
    return dcpAtlasTransform(atlas, DCP_FALSE, allocator, out);
}
