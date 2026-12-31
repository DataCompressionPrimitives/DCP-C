#include "dcp/media/semrvq.h"

#include "mathutil.h"

struct DCP_SemanticAudioRvqFrame
{
    const DCP_Allocator *allocator;
    dcpI32 dimension;
    dcpI32 semanticIndex;
    dcpSize scaleCount;
    dcpSize *stageCounts;
    dcpI32 **tokens;
};

DCP_Status DCP_ProgressiveHintInit(DCP_ProgressiveHint *hint, dcpI64 logicalUnitCount,
                                   dcpI64 maxBitsToRead, dcpI32 maxQualityLayer)
{
    if (hint == DCP_NULL || logicalUnitCount < 0 || maxBitsToRead < -1 || maxQualityLayer < -1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    hint->logicalUnitCount = logicalUnitCount;
    hint->maxBitsToRead = maxBitsToRead;
    hint->maxQualityLayer = maxQualityLayer;
    return DCP_OK;
}

dcpBool DCP_ProgressiveHintHasMaxBitsToRead(const DCP_ProgressiveHint *hint)
{
    return hint != DCP_NULL && hint->maxBitsToRead >= 0 ? DCP_TRUE : DCP_FALSE;
}

dcpBool DCP_ProgressiveHintHasMaxQualityLayer(const DCP_ProgressiveHint *hint)
{
    return hint != DCP_NULL && hint->maxQualityLayer >= 0 ? DCP_TRUE : DCP_FALSE;
}

DCP_Status DCP_ProgressiveHintAllowsQualityLayer(const DCP_ProgressiveHint *hint,
                                                 dcpI32 qualityLayer, dcpBool *allowed)
{
    if (hint == DCP_NULL || allowed == DCP_NULL || qualityLayer < 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (hint->maxQualityLayer < 0 || qualityLayer <= hint->maxQualityLayer)
    {
        *allowed = DCP_TRUE;
    }
    else
    {
        *allowed = DCP_FALSE;
    }
    return DCP_OK;
}

DCP_Status DCP_ProgressiveHintBitLimitReached(const DCP_ProgressiveHint *hint, dcpI64 bitsRead,
                                              dcpBool *reached)
{
    if (hint == DCP_NULL || reached == DCP_NULL || bitsRead < 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (hint->maxBitsToRead >= 0 && bitsRead >= hint->maxBitsToRead)
    {
        *reached = DCP_TRUE;
    }
    else
    {
        *reached = DCP_FALSE;
    }
    return DCP_OK;
}

DCP_Status DCP_ProgressiveHintRemainingBits(const DCP_ProgressiveHint *hint, dcpI64 bitsRead,
                                            dcpI64 *remainingBits)
{
    dcpI64 remaining;

    if (hint == DCP_NULL || remainingBits == DCP_NULL || bitsRead < 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (hint->maxBitsToRead < 0)
    {
        *remainingBits = DCP_PROGRESSIVE_UNBOUNDED_BITS;
        return DCP_OK;
    }
    remaining = hint->maxBitsToRead - bitsRead;
    *remainingBits = remaining > 0 ? remaining : 0;
    return DCP_OK;
}

static dcpSize dcpSemanticAllowedScaleCount(dcpSize scaleCount, const DCP_ProgressiveHint *hint)
{
    dcpSize allowed;
    dcpSize scale;
    dcpBool allowedLayer;

    if (hint == DCP_NULL)
    {
        return scaleCount;
    }
    allowed = 0;
    for (scale = 0; scale < scaleCount; scale++)
    {
        allowedLayer = DCP_FALSE;
        if (DCP_ProgressiveHintAllowsQualityLayer(hint, (dcpI32)(scale + 1U), &allowedLayer) !=
            DCP_OK)
        {
            break;
        }
        if (allowedLayer == 0)
        {
            break;
        }
        allowed++;
    }
    return allowed;
}

static dcpBool dcpSemanticCodebookValid(dcpSize dimension,
                                        const DCP_SemanticAudioRvqCodebook *codebook)
{
    dcpSize entry;
    dcpSize axis;
    const float *candidate;

    if (codebook == DCP_NULL || codebook->values == DCP_NULL || codebook->entryCount == 0 ||
        codebook->dimension != dimension || dimension == 0)
    {
        return DCP_FALSE;
    }
    if (codebook->entryCount > ((dcpSize)-1) / dimension)
    {
        return DCP_FALSE;
    }
    for (entry = 0; entry < codebook->entryCount; entry++)
    {
        candidate = codebook->values + entry * dimension;
        for (axis = 0; axis < dimension; axis++)
        {
            if (!dcpMediaFloatFinite(candidate[axis]))
            {
                return DCP_FALSE;
            }
        }
    }
    return DCP_TRUE;
}

static dcpBool dcpSemanticStageValid(dcpSize dimension, const DCP_FactorizedRvqCodebook *stage)
{
    dcpSize entry;
    dcpSize axis;
    const float *candidate;

    if (stage == DCP_NULL || stage->values == DCP_NULL || stage->entryCount == 0 ||
        stage->dimension != dimension)
    {
        return DCP_FALSE;
    }
    if (stage->entryCount > ((dcpSize)-1) / dimension)
    {
        return DCP_FALSE;
    }
    for (entry = 0; entry < stage->entryCount; entry++)
    {
        candidate = stage->values + entry * dimension;
        for (axis = 0; axis < dimension; axis++)
        {
            if (!dcpMediaFloatFinite(candidate[axis]))
            {
                return DCP_FALSE;
            }
        }
    }
    return DCP_TRUE;
}

static dcpBool dcpSemanticScaleCodebooksValid(dcpSize dimension,
                                              const DCP_SemanticAudioRvqScale *scaleCodebooks,
                                              dcpSize scaleCount)
{
    dcpSize scale;
    dcpSize stage;
    const DCP_SemanticAudioRvqScale *scaleCodebook;

    if (scaleCodebooks == DCP_NULL)
    {
        return DCP_FALSE;
    }
    for (scale = 0; scale < scaleCount; scale++)
    {
        scaleCodebook = &scaleCodebooks[scale];
        if (scaleCodebook->stages == DCP_NULL || scaleCodebook->stageCount == 0)
        {
            return DCP_FALSE;
        }
        for (stage = 0; stage < scaleCodebook->stageCount; stage++)
        {
            if (!dcpSemanticStageValid(dimension, &scaleCodebook->stages[stage]))
            {
                return DCP_FALSE;
            }
        }
    }
    return DCP_TRUE;
}

static dcpBool dcpSemanticFrameVocabularyValid(dcpSize dimension, dcpI32 semanticIndex,
                                               dcpSize scaleCount)
{
    if (dimension == 0 || dimension > 65535U)
    {
        return DCP_FALSE;
    }
    if (semanticIndex < 0 || (dcpU32)semanticIndex > DCP_SEMANTIC_AUDIO_MAXIMUM_INDEX)
    {
        return DCP_FALSE;
    }
    if (scaleCount > (dcpSize)DCP_SEMANTIC_AUDIO_MAXIMUM_COUNT)
    {
        return DCP_FALSE;
    }
    return DCP_TRUE;
}

static void dcpSemanticFrameRelease(DCP_SemanticAudioRvqFrame *frame, dcpBool freeStruct)
{
    dcpSize scale;
    const DCP_Allocator *allocator;

    if (frame == DCP_NULL)
    {
        return;
    }
    allocator = frame->allocator;
    if (frame->tokens != DCP_NULL)
    {
        for (scale = 0; scale < frame->scaleCount; scale++)
        {
            if (frame->tokens[scale] != DCP_NULL)
            {
                DCP_AllocatorDeallocate(allocator, frame->tokens[scale]);
            }
        }
        DCP_AllocatorDeallocate(allocator, frame->tokens);
    }
    if (frame->stageCounts != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, frame->stageCounts);
    }
    if (freeStruct != 0)
    {
        DCP_AllocatorDeallocate(allocator, frame);
    }
    else
    {
        frame->tokens = DCP_NULL;
        frame->stageCounts = DCP_NULL;
        frame->scaleCount = 0;
    }
}

static DCP_Status dcpSemanticFrameAllocate(dcpSize dimension, dcpI32 semanticIndex,
                                           dcpSize scaleCount, const DCP_Allocator *allocator,
                                           DCP_SemanticAudioRvqFrame **out)
{
    const DCP_Allocator *selected;
    DCP_SemanticAudioRvqFrame *frame;
    dcpSize scale;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    frame = (DCP_SemanticAudioRvqFrame *)DCP_AllocatorAllocate(selected,
                                                               sizeof(DCP_SemanticAudioRvqFrame));
    if (frame == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    frame->allocator = selected;
    frame->dimension = (dcpI32)dimension;
    frame->semanticIndex = semanticIndex;
    frame->scaleCount = scaleCount;
    frame->stageCounts = DCP_NULL;
    frame->tokens = DCP_NULL;
    if (scaleCount != 0)
    {
        if (scaleCount > ((dcpSize)-1) / sizeof(dcpSize) ||
            scaleCount > ((dcpSize)-1) / sizeof(dcpI32 *))
        {
            DCP_AllocatorDeallocate(selected, frame);
            return DCP_ERROR_OVERFLOW;
        }
        frame->stageCounts =
            (dcpSize *)DCP_AllocatorAllocate(selected, scaleCount * sizeof(dcpSize));
        frame->tokens = (dcpI32 **)DCP_AllocatorAllocate(selected, scaleCount * sizeof(dcpI32 *));
        if (frame->stageCounts == DCP_NULL || frame->tokens == DCP_NULL)
        {
            if (frame->stageCounts != DCP_NULL)
            {
                DCP_AllocatorDeallocate(selected, frame->stageCounts);
            }
            if (frame->tokens != DCP_NULL)
            {
                DCP_AllocatorDeallocate(selected, frame->tokens);
            }
            DCP_AllocatorDeallocate(selected, frame);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        for (scale = 0; scale < scaleCount; scale++)
        {
            frame->stageCounts[scale] = 0;
            frame->tokens[scale] = DCP_NULL;
        }
    }
    *out = frame;
    return DCP_OK;
}

DCP_Status DCP_SemanticAudioRvqFrameCreate(DCP_SemanticAudioRvqFrame **out, dcpI32 dimension,
                                           dcpI32 semanticIndex, const dcpI32 *const *scaleTokens,
                                           const dcpSize *scaleTokenCounts, dcpSize scaleCount,
                                           const DCP_Allocator *allocator)
{
    DCP_SemanticAudioRvqFrame *frame;
    DCP_Status status;
    dcpSize scale;
    dcpSize stage;
    dcpSize stageCount;
    dcpI32 token;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (!dcpSemanticFrameVocabularyValid(dimension < 0 ? 0U : (dcpSize)dimension, semanticIndex,
                                         scaleCount))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (dimension < 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (scaleCount != 0 && (scaleTokens == DCP_NULL || scaleTokenCounts == DCP_NULL))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (scale = 0; scale < scaleCount; scale++)
    {
        stageCount = scaleTokenCounts[scale];
        if (stageCount > (dcpSize)DCP_SEMANTIC_AUDIO_MAXIMUM_COUNT)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        if (scaleTokens[scale] == DCP_NULL)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        for (stage = 0; stage < stageCount; stage++)
        {
            token = scaleTokens[scale][stage];
            if (token != DCP_FACTORIZED_RVQ_SKIP &&
                (token < 0 || (dcpU32)token > DCP_SEMANTIC_AUDIO_MAXIMUM_INDEX))
            {
                return DCP_ERROR_INVALID_ARGUMENT;
            }
        }
    }
    status =
        dcpSemanticFrameAllocate((dcpSize)dimension, semanticIndex, scaleCount, allocator, &frame);
    if (status != DCP_OK)
    {
        return status;
    }
    for (scale = 0; scale < scaleCount; scale++)
    {
        stageCount = scaleTokenCounts[scale];
        frame->stageCounts[scale] = stageCount;
        if (stageCount != 0)
        {
            if (stageCount > ((dcpSize)-1) / sizeof(dcpI32))
            {
                DCP_SemanticAudioRvqFrameDestroy(frame);
                return DCP_ERROR_OVERFLOW;
            }
            frame->tokens[scale] =
                (dcpI32 *)DCP_AllocatorAllocate(frame->allocator, stageCount * sizeof(dcpI32));
            if (frame->tokens[scale] == DCP_NULL)
            {
                DCP_SemanticAudioRvqFrameDestroy(frame);
                return DCP_ERROR_OUT_OF_MEMORY;
            }
            for (stage = 0; stage < stageCount; stage++)
            {
                frame->tokens[scale][stage] = scaleTokens[scale][stage];
            }
        }
    }
    *out = frame;
    return DCP_OK;
}

void DCP_SemanticAudioRvqFrameDestroy(DCP_SemanticAudioRvqFrame *frame)
{
    dcpSemanticFrameRelease(frame, DCP_TRUE);
}

dcpI32 DCP_SemanticAudioRvqFrameDimension(const DCP_SemanticAudioRvqFrame *frame)
{
    return frame == DCP_NULL ? 0 : frame->dimension;
}

dcpI32 DCP_SemanticAudioRvqFrameSemanticIndex(const DCP_SemanticAudioRvqFrame *frame)
{
    return frame == DCP_NULL ? 0 : frame->semanticIndex;
}

dcpSize DCP_SemanticAudioRvqFrameScaleCount(const DCP_SemanticAudioRvqFrame *frame)
{
    return frame == DCP_NULL ? 0 : frame->scaleCount;
}

dcpSize DCP_SemanticAudioRvqFrameStageCount(const DCP_SemanticAudioRvqFrame *frame, dcpSize scale)
{
    if (frame == DCP_NULL || scale >= frame->scaleCount)
    {
        return 0;
    }
    return frame->stageCounts[scale];
}

DCP_Status DCP_SemanticAudioRvqFrameGetToken(const DCP_SemanticAudioRvqFrame *frame, dcpSize scale,
                                             dcpSize stage, dcpI32 *outToken)
{
    if (frame == DCP_NULL || outToken == DCP_NULL || scale >= frame->scaleCount ||
        stage >= frame->stageCounts[scale])
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *outToken = frame->tokens[scale][stage];
    return DCP_OK;
}

DCP_Status DCP_SemanticAudioRvqQuantizeFrame(const float *vector, dcpSize dimension,
                                             const DCP_SemanticAudioRvqCodebook *semanticCodebook,
                                             const DCP_SemanticAudioRvqScale *scaleCodebooks,
                                             dcpSize scaleCount, DCP_SemanticAudioRvqFrame **out,
                                             const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_Status status;
    dcpSize index;
    dcpSize axis;
    dcpSize scale;
    dcpSize entry;
    dcpI32 best;
    double bestDistance;
    double distance;
    double difference;
    const float *semanticEntry;
    const float *candidate;
    float *residual;
    float *reconstruction;
    DCP_SemanticAudioRvqFrame *frame;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (vector == DCP_NULL || dimension == 0 || dimension > 65535U)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < dimension; index++)
    {
        if (!dcpMediaFloatFinite(vector[index]))
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    if (!dcpSemanticCodebookValid(dimension, semanticCodebook) ||
        !dcpSemanticScaleCodebooksValid(dimension, scaleCodebooks, scaleCount))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (scaleCount > (dcpSize)DCP_SEMANTIC_AUDIO_MAXIMUM_COUNT)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (scale = 0; scale < scaleCount; scale++)
    {
        if (scaleCodebooks[scale].stageCount > (dcpSize)DCP_SEMANTIC_AUDIO_MAXIMUM_COUNT)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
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
    if (dimension > ((dcpSize)-1) / sizeof(float))
    {
        return DCP_ERROR_OVERFLOW;
    }
    residual = (float *)DCP_AllocatorAllocate(selected, dimension * sizeof(float));
    if (residual == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    reconstruction = (float *)DCP_AllocatorAllocate(selected, dimension * sizeof(float));
    if (reconstruction == DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, residual);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    best = 0;
    bestDistance = 0.0;
    for (entry = 0; entry < semanticCodebook->entryCount; entry++)
    {
        candidate = semanticCodebook->values + entry * dimension;
        distance = 0.0;
        for (axis = 0; axis < dimension; axis++)
        {
            difference = (double)vector[axis] - (double)candidate[axis];
            distance += difference * difference;
        }
        if (entry == 0 || distance < bestDistance)
        {
            bestDistance = distance;
            best = (dcpI32)entry;
            if (entry == 0)
            {
                bestDistance = distance;
            }
        }
    }
    if (best < 0 || (dcpU32)best > DCP_SEMANTIC_AUDIO_MAXIMUM_INDEX)
    {
        DCP_AllocatorDeallocate(selected, residual);
        DCP_AllocatorDeallocate(selected, reconstruction);
        return DCP_ERROR_OVERFLOW;
    }
    status = dcpSemanticFrameAllocate(dimension, best, scaleCount, selected, &frame);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(selected, residual);
        DCP_AllocatorDeallocate(selected, reconstruction);
        return status;
    }
    semanticEntry = semanticCodebook->values + (dcpSize)best * dimension;
    for (axis = 0; axis < dimension; axis++)
    {
        residual[axis] = vector[axis] - semanticEntry[axis];
    }
    for (scale = 0; scale < scaleCount; scale++)
    {
        dcpSize stageCount;

        stageCount = scaleCodebooks[scale].stageCount;
        frame->stageCounts[scale] = stageCount;
        frame->tokens[scale] =
            (dcpI32 *)DCP_AllocatorAllocate(selected, stageCount * sizeof(dcpI32));
        if (frame->tokens[scale] == DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, residual);
            DCP_AllocatorDeallocate(selected, reconstruction);
            DCP_SemanticAudioRvqFrameDestroy(frame);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        status =
            DCP_FactorizedRvqQuantize(residual, dimension, scaleCodebooks[scale].stages, stageCount,
                                      frame->tokens[scale], reconstruction, selected);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(selected, residual);
            DCP_AllocatorDeallocate(selected, reconstruction);
            DCP_SemanticAudioRvqFrameDestroy(frame);
            return status;
        }
        for (axis = 0; axis < dimension; axis++)
        {
            residual[axis] -= reconstruction[axis];
        }
    }
    DCP_AllocatorDeallocate(selected, residual);
    DCP_AllocatorDeallocate(selected, reconstruction);
    *out = frame;
    return DCP_OK;
}

static dcpBool dcpSemanticFrameAndCodebooksValid(
    const DCP_SemanticAudioRvqFrame *frame, const DCP_SemanticAudioRvqCodebook *semanticCodebook,
    const DCP_SemanticAudioRvqScale *scaleCodebooks, dcpSize scaleCount)
{
    dcpSize dimension;
    dcpSize scale;

    if (frame == DCP_NULL)
    {
        return DCP_FALSE;
    }
    dimension = (dcpSize)frame->dimension;
    if (!dcpSemanticCodebookValid(dimension, semanticCodebook) ||
        !dcpSemanticScaleCodebooksValid(dimension, scaleCodebooks, scaleCount))
    {
        return DCP_FALSE;
    }
    if (frame->scaleCount > scaleCount)
    {
        return DCP_FALSE;
    }
    if ((dcpSize)frame->semanticIndex >= semanticCodebook->entryCount)
    {
        return DCP_FALSE;
    }
    for (scale = 0; scale < frame->scaleCount; scale++)
    {
        if (frame->stageCounts[scale] != scaleCodebooks[scale].stageCount)
        {
            return DCP_FALSE;
        }
    }
    return DCP_TRUE;
}

static DCP_Status dcpSemanticProgressiveUpTo(const DCP_SemanticAudioRvqFrame *frame,
                                             const DCP_SemanticAudioRvqCodebook *semanticCodebook,
                                             const DCP_SemanticAudioRvqScale *scaleCodebooks,
                                             dcpSize scaleLimit, float *prefixes,
                                             dcpSize prefixCapacity, dcpSize *prefixCount,
                                             const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpSize dimension;
    dcpSize scale;
    dcpSize axis;
    dcpSize required;
    DCP_Status status;
    float *decoded;
    const float *semanticEntry;
    float *previous;
    float *current;

    if (prefixCount == DCP_NULL || prefixes == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dimension = (dcpSize)frame->dimension;
    if (scaleLimit > frame->scaleCount)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (scaleLimit + 1U > ((dcpSize)-1) / dimension)
    {
        return DCP_ERROR_OVERFLOW;
    }
    required = (scaleLimit + 1U) * dimension;
    if (prefixCapacity < required)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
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
    decoded = (float *)DCP_AllocatorAllocate(selected, dimension * sizeof(float));
    if (decoded == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    semanticEntry = semanticCodebook->values + (dcpSize)frame->semanticIndex * dimension;
    for (axis = 0; axis < dimension; axis++)
    {
        prefixes[axis] = semanticEntry[axis];
    }
    for (scale = 0; scale < scaleLimit; scale++)
    {
        status = DCP_FactorizedRvqReconstruct(frame->tokens[scale], frame->stageCounts[scale],
                                              scaleCodebooks[scale].stages,
                                              scaleCodebooks[scale].stageCount, decoded, dimension);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(selected, decoded);
            return status;
        }
        previous = prefixes + scale * dimension;
        current = prefixes + (scale + 1U) * dimension;
        for (axis = 0; axis < dimension; axis++)
        {
            current[axis] = previous[axis] + decoded[axis];
        }
    }
    DCP_AllocatorDeallocate(selected, decoded);
    *prefixCount = scaleLimit + 1U;
    return DCP_OK;
}

DCP_Status DCP_SemanticAudioRvqProgressiveReconstruction(
    const DCP_SemanticAudioRvqFrame *frame, const DCP_SemanticAudioRvqCodebook *semanticCodebook,
    const DCP_SemanticAudioRvqScale *scaleCodebooks, dcpSize scaleCount, float *prefixes,
    dcpSize prefixCapacity, dcpSize *prefixCount, const DCP_Allocator *allocator)
{
    if (!dcpSemanticFrameAndCodebooksValid(frame, semanticCodebook, scaleCodebooks, scaleCount))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpSemanticProgressiveUpTo(frame, semanticCodebook, scaleCodebooks, frame->scaleCount,
                                      prefixes, prefixCapacity, prefixCount, allocator);
}

DCP_Status DCP_SemanticAudioRvqProgressiveReconstructionWithHint(
    const DCP_SemanticAudioRvqFrame *frame, const DCP_SemanticAudioRvqCodebook *semanticCodebook,
    const DCP_SemanticAudioRvqScale *scaleCodebooks, dcpSize scaleCount,
    const DCP_ProgressiveHint *hint, float *prefixes, dcpSize prefixCapacity, dcpSize *prefixCount,
    const DCP_Allocator *allocator)
{
    dcpSize scaleLimit;

    if (hint == DCP_NULL ||
        !dcpSemanticFrameAndCodebooksValid(frame, semanticCodebook, scaleCodebooks, scaleCount))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    scaleLimit = dcpSemanticAllowedScaleCount(frame->scaleCount, hint);
    return dcpSemanticProgressiveUpTo(frame, semanticCodebook, scaleCodebooks, scaleLimit, prefixes,
                                      prefixCapacity, prefixCount, allocator);
}

static DCP_Status dcpSemanticReconstruct(const DCP_SemanticAudioRvqFrame *frame,
                                         const DCP_SemanticAudioRvqCodebook *semanticCodebook,
                                         const DCP_SemanticAudioRvqScale *scaleCodebooks,
                                         dcpSize scaleCount, const DCP_ProgressiveHint *hint,
                                         float *values, dcpSize valuesCapacity,
                                         const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpSize scaleLimit;
    dcpSize dimension;
    dcpSize required;
    dcpSize count;
    float *prefixes;
    DCP_Status status;

    if (values == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpSemanticFrameAndCodebooksValid(frame, semanticCodebook, scaleCodebooks, scaleCount))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dimension = (dcpSize)frame->dimension;
    if (valuesCapacity < dimension)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    scaleLimit = hint == DCP_NULL ? frame->scaleCount
                                  : dcpSemanticAllowedScaleCount(frame->scaleCount, hint);
    if (scaleLimit + 1U > ((dcpSize)-1) / dimension)
    {
        return DCP_ERROR_OVERFLOW;
    }
    required = (scaleLimit + 1U) * dimension;
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (required > ((dcpSize)-1) / sizeof(float))
    {
        return DCP_ERROR_OVERFLOW;
    }
    prefixes = (float *)DCP_AllocatorAllocate(selected, required * sizeof(float));
    if (prefixes == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = dcpSemanticProgressiveUpTo(frame, semanticCodebook, scaleCodebooks, scaleLimit,
                                        prefixes, required, &count, selected);
    if (status == DCP_OK)
    {
        dcpSize axis;

        for (axis = 0; axis < dimension; axis++)
        {
            values[axis] = prefixes[scaleLimit * dimension + axis];
        }
    }
    DCP_AllocatorDeallocate(selected, prefixes);
    return status;
}

DCP_Status DCP_SemanticAudioRvqReconstruct(const DCP_SemanticAudioRvqFrame *frame,
                                           const DCP_SemanticAudioRvqCodebook *semanticCodebook,
                                           const DCP_SemanticAudioRvqScale *scaleCodebooks,
                                           dcpSize scaleCount, float *values,
                                           dcpSize valuesCapacity, const DCP_Allocator *allocator)
{
    if (values == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpSemanticReconstruct(frame, semanticCodebook, scaleCodebooks, scaleCount, DCP_NULL,
                                  values, valuesCapacity, allocator);
}

DCP_Status DCP_SemanticAudioRvqReconstructWithHint(
    const DCP_SemanticAudioRvqFrame *frame, const DCP_SemanticAudioRvqCodebook *semanticCodebook,
    const DCP_SemanticAudioRvqScale *scaleCodebooks, dcpSize scaleCount,
    const DCP_ProgressiveHint *hint, float *values, dcpSize valuesCapacity,
    const DCP_Allocator *allocator)
{
    if (hint == DCP_NULL || values == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpSemanticReconstruct(frame, semanticCodebook, scaleCodebooks, scaleCount, hint, values,
                                  valuesCapacity, allocator);
}

static DCP_Status dcpSemanticWriteUpTo(DCP_BitOutput *output,
                                       const DCP_SemanticAudioRvqFrame *frame, dcpSize scaleLimit)
{
    DCP_Status status;
    dcpSize scale;
    dcpSize stage;
    dcpI32 token;
    dcpU32 value;

    status = DCP_BitOutputWriteBits(output, 16U, (dcpU32)frame->dimension);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteBits(output, 16U, (dcpU32)frame->semanticIndex);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteBits(output, 8U, (dcpU32)scaleLimit);
    if (status != DCP_OK)
    {
        return status;
    }
    for (scale = 0; scale < scaleLimit; scale++)
    {
        status = DCP_BitOutputWriteBits(output, 8U, (dcpU32)frame->stageCounts[scale]);
        if (status != DCP_OK)
        {
            return status;
        }
        for (stage = 0; stage < frame->stageCounts[scale]; stage++)
        {
            token = frame->tokens[scale][stage];
            value =
                token == DCP_FACTORIZED_RVQ_SKIP ? DCP_SEMANTIC_AUDIO_SKIP_TOKEN : (dcpU32)token;
            status = DCP_BitOutputWriteBits(output, 16U, value);
            if (status != DCP_OK)
            {
                return status;
            }
        }
    }
    return DCP_OK;
}

DCP_Status DCP_SemanticAudioRvqWriteFrame(DCP_BitOutput *output,
                                          const DCP_SemanticAudioRvqFrame *frame)
{
    if (output == DCP_NULL || frame == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpSemanticWriteUpTo(output, frame, frame->scaleCount);
}

DCP_Status DCP_SemanticAudioRvqWriteFrameWithHint(DCP_BitOutput *output,
                                                  const DCP_SemanticAudioRvqFrame *frame,
                                                  const DCP_ProgressiveHint *hint)
{
    if (hint == DCP_NULL || frame == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpSemanticWriteUpTo(output, frame,
                                dcpSemanticAllowedScaleCount(frame->scaleCount, hint));
}

static DCP_Status dcpSemanticReadUpTo(DCP_BitInput *input, const DCP_ProgressiveHint *hint,
                                      DCP_SemanticAudioRvqFrame **out,
                                      const DCP_Allocator *allocator)
{
    dcpU32 value;
    dcpU32 dimensionValue;
    dcpU32 semanticValue;
    dcpU32 scaleCountValue;
    dcpSize scaleLimit;
    dcpSize scale;
    dcpSize stage;
    dcpSize stageCount;
    dcpI32 token;
    DCP_Status status;
    DCP_SemanticAudioRvqFrame *frame;

    if (input == DCP_NULL || out == DCP_NULL || (hint == DCP_NULL && out == DCP_NULL))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = DCP_BitInputReadBits(input, 16U, &dimensionValue);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBits(input, 16U, &semanticValue);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBits(input, 8U, &scaleCountValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if (dimensionValue == 0 || dimensionValue > 65535U ||
        semanticValue > DCP_SEMANTIC_AUDIO_MAXIMUM_INDEX)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    scaleLimit = hint == DCP_NULL ? (dcpSize)scaleCountValue
                                  : dcpSemanticAllowedScaleCount((dcpSize)scaleCountValue, hint);
    status = dcpSemanticFrameAllocate((dcpSize)dimensionValue, (dcpI32)semanticValue, scaleLimit,
                                      allocator, &frame);
    if (status != DCP_OK)
    {
        return status;
    }
    for (scale = 0; scale < scaleLimit; scale++)
    {
        status = DCP_BitInputReadBits(input, 8U, &value);
        if (status != DCP_OK)
        {
            DCP_SemanticAudioRvqFrameDestroy(frame);
            return status;
        }
        stageCount = (dcpSize)value;
        frame->stageCounts[scale] = stageCount;
        if (stageCount != 0)
        {
            frame->tokens[scale] =
                (dcpI32 *)DCP_AllocatorAllocate(frame->allocator, stageCount * sizeof(dcpI32));
            if (frame->tokens[scale] == DCP_NULL)
            {
                DCP_SemanticAudioRvqFrameDestroy(frame);
                return DCP_ERROR_OUT_OF_MEMORY;
            }
        }
        for (stage = 0; stage < stageCount; stage++)
        {
            status = DCP_BitInputReadBits(input, 16U, &value);
            if (status != DCP_OK)
            {
                DCP_SemanticAudioRvqFrameDestroy(frame);
                return status;
            }
            if (value == DCP_SEMANTIC_AUDIO_SKIP_TOKEN)
            {
                token = DCP_FACTORIZED_RVQ_SKIP;
            }
            else if (value > DCP_SEMANTIC_AUDIO_MAXIMUM_INDEX)
            {
                DCP_SemanticAudioRvqFrameDestroy(frame);
                return DCP_ERROR_MALFORMED_INPUT;
            }
            else
            {
                token = (dcpI32)value;
            }
            frame->tokens[scale][stage] = token;
        }
    }
    *out = frame;
    return DCP_OK;
}

DCP_Status DCP_SemanticAudioRvqReadFrame(DCP_BitInput *input, DCP_SemanticAudioRvqFrame **out,
                                         const DCP_Allocator *allocator)
{
    return dcpSemanticReadUpTo(input, DCP_NULL, out, allocator);
}

DCP_Status DCP_SemanticAudioRvqReadFrameWithHint(DCP_BitInput *input,
                                                 const DCP_ProgressiveHint *hint,
                                                 DCP_SemanticAudioRvqFrame **out,
                                                 const DCP_Allocator *allocator)
{
    if (hint == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return dcpSemanticReadUpTo(input, hint, out, allocator);
}
