#include "dcp/gfx/texblk.h"

struct DCP_TextureBlock
{
    const DCP_Allocator *allocator;
    dcpU32 endpoint0;
    dcpU32 endpoint1;
    dcpU8 selectors[16];
};

static DCP_Status dcpTexBlkCreateInternal(dcpU32 endpoint0, dcpU32 endpoint1,
                                          const dcpU8 *selectors, const DCP_Allocator *allocator,
                                          DCP_TextureBlock **out)
{
    const DCP_Allocator *selected;
    DCP_TextureBlock *block;
    dcpU32 index;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if ((endpoint0 & ~0xFFFFU) != 0 || (endpoint1 & ~0xFFFFU) != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < 16; index++)
    {
        if (selectors[index] > 3)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    selected = allocator != DCP_NULL ? allocator : DCP_DefaultAllocator();
    block = (DCP_TextureBlock *)DCP_AllocatorAllocate(selected, (dcpSize)sizeof(DCP_TextureBlock));
    if (block == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    block->allocator = selected;
    block->endpoint0 = endpoint0;
    block->endpoint1 = endpoint1;
    for (index = 0; index < 16; index++)
    {
        block->selectors[index] = selectors[index];
    }
    *out = block;
    return DCP_OK;
}

DCP_Status DCP_TextureBlockCreate(dcpU32 endpoint0, dcpU32 endpoint1, const dcpU8 *selectors,
                                  dcpSize selectorCount, const DCP_Allocator *allocator,
                                  DCP_TextureBlock **out)
{
    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (selectors == DCP_NULL || selectorCount != 16)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpTexBlkCreateInternal(endpoint0, endpoint1, selectors, allocator, out);
}

DCP_Status DCP_TextureBlockDestroy(DCP_TextureBlock *block)
{
    if (block == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    DCP_AllocatorDeallocate(block->allocator, block);
    return DCP_OK;
}

DCP_Status DCP_TextureBlockEndpoint0(const DCP_TextureBlock *block, dcpU32 *endpoint0)
{
    if (block == DCP_NULL || endpoint0 == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *endpoint0 = block->endpoint0;
    return DCP_OK;
}

DCP_Status DCP_TextureBlockEndpoint1(const DCP_TextureBlock *block, dcpU32 *endpoint1)
{
    if (block == DCP_NULL || endpoint1 == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *endpoint1 = block->endpoint1;
    return DCP_OK;
}

DCP_Status DCP_TextureBlockGetSelectors(const DCP_TextureBlock *block, dcpU8 *selectors,
                                        dcpSize capacity)
{
    dcpU32 index;

    if (block == DCP_NULL || selectors == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (capacity < 16)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < 16; index++)
    {
        selectors[index] = block->selectors[index];
    }
    return DCP_OK;
}

DCP_Status DCP_TextureBlockTranscode(const DCP_TextureBlock *block, DCP_TextureBlockFormat format,
                                     dcpU8 payload[9])
{
    dcpU32 tag;
    dcpU32 packed;
    dcpU32 index;

    if (block == DCP_NULL || payload == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    tag = (dcpU32)format;
    if (tag < 1 || tag > 3)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    payload[0] = (dcpU8)tag;
    payload[1] = (dcpU8)((block->endpoint0 >> 8) & 0xFFU);
    payload[2] = (dcpU8)(block->endpoint0 & 0xFFU);
    payload[3] = (dcpU8)((block->endpoint1 >> 8) & 0xFFU);
    payload[4] = (dcpU8)(block->endpoint1 & 0xFFU);
    packed = 0;
    for (index = 0; index < 16; index++)
    {
        packed |= (dcpU32)block->selectors[index] << (index * 2U);
    }
    payload[5] = (dcpU8)((packed >> 24) & 0xFFU);
    payload[6] = (dcpU8)((packed >> 16) & 0xFFU);
    payload[7] = (dcpU8)((packed >> 8) & 0xFFU);
    payload[8] = (dcpU8)(packed & 0xFFU);
    return DCP_OK;
}

DCP_Status DCP_TextureBlockFromTranscoded(const dcpU8 *payload, dcpSize payloadLength,
                                          const DCP_Allocator *allocator, DCP_TextureBlock **out)
{
    dcpU32 tag;
    dcpU32 endpoint0;
    dcpU32 endpoint1;
    dcpU32 packed;
    dcpU8 selectors[16];
    dcpU32 index;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (payload == DCP_NULL || payloadLength != 9)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    tag = (dcpU32)payload[0];
    if (tag < 1 || tag > 3)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    endpoint0 = ((dcpU32)payload[1] << 8) | (dcpU32)payload[2];
    endpoint1 = ((dcpU32)payload[3] << 8) | (dcpU32)payload[4];
    packed = ((dcpU32)payload[5] << 24) | ((dcpU32)payload[6] << 16) | ((dcpU32)payload[7] << 8) |
             (dcpU32)payload[8];
    for (index = 0; index < 16; index++)
    {
        selectors[index] = (dcpU8)((packed >> (index * 2U)) & 3U);
    }
    return dcpTexBlkCreateInternal(endpoint0, endpoint1, selectors, allocator, out);
}
