/*!
 * @file dcp/media/semrvq.h
 * @brief Semantic audio residual vector quantization.
 * @ingroup dcp_media
 */

#ifndef DCP_MEDIA_SEMRVQ_H
#define DCP_MEDIA_SEMRVQ_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"
#include "facrvq.h"

DCP_BEGIN_EXTERN_C

#define DCP_PROGRESSIVE_UNBOUNDED_BITS ((dcpI64) - 1)
#define DCP_PROGRESSIVE_UNBOUNDED_QUALITY_LAYER (-1)
#define DCP_SEMANTIC_AUDIO_SKIP_TOKEN 65535U
#define DCP_SEMANTIC_AUDIO_MAXIMUM_INDEX 65534U
#define DCP_SEMANTIC_AUDIO_MAXIMUM_COUNT 255U

typedef struct DCP_ProgressiveHint
{
    dcpI64 logicalUnitCount;
    dcpI64 maxBitsToRead;
    dcpI32 maxQualityLayer;
} DCP_ProgressiveHint;

DCP_Status DCP_ProgressiveHintInit(DCP_ProgressiveHint *hint, dcpI64 logicalUnitCount,
                                   dcpI64 maxBitsToRead, dcpI32 maxQualityLayer);
dcpBool DCP_ProgressiveHintHasMaxBitsToRead(const DCP_ProgressiveHint *hint);
dcpBool DCP_ProgressiveHintHasMaxQualityLayer(const DCP_ProgressiveHint *hint);
DCP_Status DCP_ProgressiveHintAllowsQualityLayer(const DCP_ProgressiveHint *hint,
                                                 dcpI32 qualityLayer, dcpBool *allowed);
DCP_Status DCP_ProgressiveHintBitLimitReached(const DCP_ProgressiveHint *hint, dcpI64 bitsRead,
                                              dcpBool *reached);
DCP_Status DCP_ProgressiveHintRemainingBits(const DCP_ProgressiveHint *hint, dcpI64 bitsRead,
                                            dcpI64 *remainingBits);

typedef struct DCP_SemanticAudioRvqFrame DCP_SemanticAudioRvqFrame;

typedef struct DCP_SemanticAudioRvqCodebook
{
    const float *values;
    dcpSize entryCount;
    dcpSize dimension;
} DCP_SemanticAudioRvqCodebook;

typedef struct DCP_SemanticAudioRvqScale
{
    const DCP_FactorizedRvqCodebook *stages;
    dcpSize stageCount;
} DCP_SemanticAudioRvqScale;

DCP_Status DCP_SemanticAudioRvqFrameCreate(DCP_SemanticAudioRvqFrame **out, dcpI32 dimension,
                                           dcpI32 semanticIndex, const dcpI32 *const *scaleTokens,
                                           const dcpSize *scaleTokenCounts, dcpSize scaleCount,
                                           const DCP_Allocator *allocator);
void DCP_SemanticAudioRvqFrameDestroy(DCP_SemanticAudioRvqFrame *frame);
dcpI32 DCP_SemanticAudioRvqFrameDimension(const DCP_SemanticAudioRvqFrame *frame);
dcpI32 DCP_SemanticAudioRvqFrameSemanticIndex(const DCP_SemanticAudioRvqFrame *frame);
dcpSize DCP_SemanticAudioRvqFrameScaleCount(const DCP_SemanticAudioRvqFrame *frame);
dcpSize DCP_SemanticAudioRvqFrameStageCount(const DCP_SemanticAudioRvqFrame *frame, dcpSize scale);
DCP_Status DCP_SemanticAudioRvqFrameGetToken(const DCP_SemanticAudioRvqFrame *frame, dcpSize scale,
                                             dcpSize stage, dcpI32 *outToken);

DCP_Status DCP_SemanticAudioRvqQuantizeFrame(const float *vector, dcpSize dimension,
                                             const DCP_SemanticAudioRvqCodebook *semanticCodebook,
                                             const DCP_SemanticAudioRvqScale *scaleCodebooks,
                                             dcpSize scaleCount, DCP_SemanticAudioRvqFrame **out,
                                             const DCP_Allocator *allocator);

DCP_Status DCP_SemanticAudioRvqProgressiveReconstruction(
    const DCP_SemanticAudioRvqFrame *frame, const DCP_SemanticAudioRvqCodebook *semanticCodebook,
    const DCP_SemanticAudioRvqScale *scaleCodebooks, dcpSize scaleCount, float *prefixes,
    dcpSize prefixCapacity, dcpSize *prefixCount, const DCP_Allocator *allocator);
DCP_Status DCP_SemanticAudioRvqProgressiveReconstructionWithHint(
    const DCP_SemanticAudioRvqFrame *frame, const DCP_SemanticAudioRvqCodebook *semanticCodebook,
    const DCP_SemanticAudioRvqScale *scaleCodebooks, dcpSize scaleCount,
    const DCP_ProgressiveHint *hint, float *prefixes, dcpSize prefixCapacity, dcpSize *prefixCount,
    const DCP_Allocator *allocator);
DCP_Status DCP_SemanticAudioRvqReconstruct(const DCP_SemanticAudioRvqFrame *frame,
                                           const DCP_SemanticAudioRvqCodebook *semanticCodebook,
                                           const DCP_SemanticAudioRvqScale *scaleCodebooks,
                                           dcpSize scaleCount, float *values,
                                           dcpSize valuesCapacity, const DCP_Allocator *allocator);
DCP_Status DCP_SemanticAudioRvqReconstructWithHint(
    const DCP_SemanticAudioRvqFrame *frame, const DCP_SemanticAudioRvqCodebook *semanticCodebook,
    const DCP_SemanticAudioRvqScale *scaleCodebooks, dcpSize scaleCount,
    const DCP_ProgressiveHint *hint, float *values, dcpSize valuesCapacity,
    const DCP_Allocator *allocator);

DCP_Status DCP_SemanticAudioRvqWriteFrame(DCP_BitOutput *output,
                                          const DCP_SemanticAudioRvqFrame *frame);
DCP_Status DCP_SemanticAudioRvqWriteFrameWithHint(DCP_BitOutput *output,
                                                  const DCP_SemanticAudioRvqFrame *frame,
                                                  const DCP_ProgressiveHint *hint);
DCP_Status DCP_SemanticAudioRvqReadFrame(DCP_BitInput *input, DCP_SemanticAudioRvqFrame **out,
                                         const DCP_Allocator *allocator);
DCP_Status DCP_SemanticAudioRvqReadFrameWithHint(DCP_BitInput *input,
                                                 const DCP_ProgressiveHint *hint,
                                                 DCP_SemanticAudioRvqFrame **out,
                                                 const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
