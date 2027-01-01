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

/**
 * @brief Sentinel meaning no bit limit.
 */
#define DCP_PROGRESSIVE_UNBOUNDED_BITS ((dcpI64) - 1)
/**
 * @brief Sentinel meaning no quality layer limit.
 */
#define DCP_PROGRESSIVE_UNBOUNDED_QUALITY_LAYER (-1)
/**
 * @brief Token value marking a skipped semantic audio stage.
 */
#define DCP_SEMANTIC_AUDIO_SKIP_TOKEN 65535U
/**
 * @brief Largest valid semantic audio codebook index.
 */
#define DCP_SEMANTIC_AUDIO_MAXIMUM_INDEX 65534U
/**
 * @brief Largest valid semantic audio token count.
 */
#define DCP_SEMANTIC_AUDIO_MAXIMUM_COUNT 255U

/**
 * @brief Bit and quality layer limits for progressive audio decoding.
 */
typedef struct DCP_ProgressiveHint
{
    dcpI64 logicalUnitCount;
    dcpI64 maxBitsToRead;
    dcpI32 maxQualityLayer;
} DCP_ProgressiveHint;

/**
 * @brief Initializes a progressive audio hint.
 * @param hint Hint to initialize.
 * @param logicalUnitCount Number of logical units.
 * @param maxBitsToRead Maximum bits to read, or DCP_PROGRESSIVE_UNBOUNDED_BITS.
 * @param maxQualityLayer Maximum quality layer, or DCP_PROGRESSIVE_UNBOUNDED_QUALITY_LAYER.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ProgressiveHintInit(DCP_ProgressiveHint *hint, dcpI64 logicalUnitCount,
                                   dcpI64 maxBitsToRead, dcpI32 maxQualityLayer);
/**
 * @brief Returns whether a progressive hint limits bits read.
 * @param hint Hint to inspect.
 * @return DCP_TRUE when a bit limit is set.
 */
dcpBool DCP_ProgressiveHintHasMaxBitsToRead(const DCP_ProgressiveHint *hint);
/**
 * @brief Returns whether a progressive hint limits quality layers.
 * @param hint Hint to inspect.
 * @return DCP_TRUE when a quality layer limit is set.
 */
dcpBool DCP_ProgressiveHintHasMaxQualityLayer(const DCP_ProgressiveHint *hint);
/**
 * @brief Checks whether a quality layer is allowed by a hint.
 * @param hint Hint to inspect.
 * @param qualityLayer Quality layer index.
 * @param allowed Receives DCP_TRUE when allowed.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ProgressiveHintAllowsQualityLayer(const DCP_ProgressiveHint *hint,
                                                 dcpI32 qualityLayer, dcpBool *allowed);
/**
 * @brief Checks whether a bit limit has been reached.
 * @param hint Hint to inspect.
 * @param bitsRead Number of bits read so far.
 * @param reached Receives DCP_TRUE when the limit is reached.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ProgressiveHintBitLimitReached(const DCP_ProgressiveHint *hint, dcpI64 bitsRead,
                                              dcpBool *reached);
/**
 * @brief Returns the number of bits remaining under a hint.
 * @param hint Hint to inspect.
 * @param bitsRead Number of bits read so far.
 * @param remainingBits Receives the remaining bit count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ProgressiveHintRemainingBits(const DCP_ProgressiveHint *hint, dcpI64 bitsRead,
                                            dcpI64 *remainingBits);

/**
 * @brief Opaque semantic audio RVQ frame.
 */
typedef struct DCP_SemanticAudioRvqFrame DCP_SemanticAudioRvqFrame;

/**
 * @brief Codebook values for a semantic audio RVQ stage.
 */
typedef struct DCP_SemanticAudioRvqCodebook
{
    const float *values;
    dcpSize entryCount;
    dcpSize dimension;
} DCP_SemanticAudioRvqCodebook;

/**
 * @brief Array of RVQ stage codebooks for one scale.
 */
typedef struct DCP_SemanticAudioRvqScale
{
    const DCP_FactorizedRvqCodebook *stages;
    dcpSize stageCount;
} DCP_SemanticAudioRvqScale;

/**
 * @brief Creates a semantic audio RVQ frame with scale tokens.
 * @param out Receives the new frame.
 * @param dimension Vector dimension.
 * @param semanticIndex Semantic codebook index.
 * @param scaleTokens Array of token arrays per scale.
 * @param scaleTokenCounts Number of tokens per scale.
 * @param scaleCount Number of scales.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SemanticAudioRvqFrameCreate(DCP_SemanticAudioRvqFrame **out, dcpI32 dimension,
                                           dcpI32 semanticIndex, const dcpI32 *const *scaleTokens,
                                           const dcpSize *scaleTokenCounts, dcpSize scaleCount,
                                           const DCP_Allocator *allocator);
/**
 * @brief Destroys a semantic audio RVQ frame.
 * @param frame Frame to destroy.
 */
void DCP_SemanticAudioRvqFrameDestroy(DCP_SemanticAudioRvqFrame *frame);
/**
 * @brief Returns the vector dimension of a frame.
 * @param frame Frame to inspect.
 */
dcpI32 DCP_SemanticAudioRvqFrameDimension(const DCP_SemanticAudioRvqFrame *frame);
/**
 * @brief Returns the semantic codebook index of a frame.
 * @param frame Frame to inspect.
 */
dcpI32 DCP_SemanticAudioRvqFrameSemanticIndex(const DCP_SemanticAudioRvqFrame *frame);
/**
 * @brief Returns the number of scales in a frame.
 * @param frame Frame to inspect.
 */
dcpSize DCP_SemanticAudioRvqFrameScaleCount(const DCP_SemanticAudioRvqFrame *frame);
/**
 * @brief Returns the number of stages in one scale of a frame.
 * @param frame Frame to inspect.
 * @param scale Scale index.
 */
dcpSize DCP_SemanticAudioRvqFrameStageCount(const DCP_SemanticAudioRvqFrame *frame, dcpSize scale);
/**
 * @brief Returns one RVQ token from a frame scale.
 * @param frame Frame to inspect.
 * @param scale Scale index.
 * @param stage Stage index.
 * @param outToken Receives the token value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SemanticAudioRvqFrameGetToken(const DCP_SemanticAudioRvqFrame *frame, dcpSize scale,
                                             dcpSize stage, dcpI32 *outToken);

/**
 * @brief Quantizes a vector into a semantic audio RVQ frame.
 * @param vector Input vector.
 * @param dimension Vector dimension.
 * @param semanticCodebook Semantic codebook.
 * @param scaleCodebooks Array of scale codebook groups.
 * @param scaleCount Number of scales.
 * @param out Receives the new frame.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SemanticAudioRvqQuantizeFrame(const float *vector, dcpSize dimension,
                                             const DCP_SemanticAudioRvqCodebook *semanticCodebook,
                                             const DCP_SemanticAudioRvqScale *scaleCodebooks,
                                             dcpSize scaleCount, DCP_SemanticAudioRvqFrame **out,
                                             const DCP_Allocator *allocator);

/**
 * @brief Builds progressive prefix reconstructions of a frame.
 * @param frame Input frame.
 * @param semanticCodebook Semantic codebook.
 * @param scaleCodebooks Array of scale codebook groups.
 * @param scaleCount Number of scales.
 * @param prefixes Receives progressive prefix reconstructions.
 * @param prefixCapacity Capacity of the prefixes array.
 * @param prefixCount Receives the number of prefix values.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SemanticAudioRvqProgressiveReconstruction(
    const DCP_SemanticAudioRvqFrame *frame, const DCP_SemanticAudioRvqCodebook *semanticCodebook,
    const DCP_SemanticAudioRvqScale *scaleCodebooks, dcpSize scaleCount, float *prefixes,
    dcpSize prefixCapacity, dcpSize *prefixCount, const DCP_Allocator *allocator);
/**
 * @brief Builds progressive prefix reconstructions under a hint.
 * @param frame Input frame.
 * @param semanticCodebook Semantic codebook.
 * @param scaleCodebooks Array of scale codebook groups.
 * @param scaleCount Number of scales.
 * @param hint Progressive decoding hint.
 * @param prefixes Receives progressive prefix reconstructions.
 * @param prefixCapacity Capacity of the prefixes array.
 * @param prefixCount Receives the number of prefix values.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SemanticAudioRvqProgressiveReconstructionWithHint(
    const DCP_SemanticAudioRvqFrame *frame, const DCP_SemanticAudioRvqCodebook *semanticCodebook,
    const DCP_SemanticAudioRvqScale *scaleCodebooks, dcpSize scaleCount,
    const DCP_ProgressiveHint *hint, float *prefixes, dcpSize prefixCapacity, dcpSize *prefixCount,
    const DCP_Allocator *allocator);
/**
 * @brief Reconstructs a frame's vector from its tokens.
 * @param frame Input frame.
 * @param semanticCodebook Semantic codebook.
 * @param scaleCodebooks Array of scale codebook groups.
 * @param scaleCount Number of scales.
 * @param values Receives the reconstructed vector.
 * @param valuesCapacity Capacity of the values array.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SemanticAudioRvqReconstruct(const DCP_SemanticAudioRvqFrame *frame,
                                           const DCP_SemanticAudioRvqCodebook *semanticCodebook,
                                           const DCP_SemanticAudioRvqScale *scaleCodebooks,
                                           dcpSize scaleCount, float *values,
                                           dcpSize valuesCapacity, const DCP_Allocator *allocator);
/**
 * @brief Reconstructs a frame's vector under a progressive hint.
 * @param frame Input frame.
 * @param semanticCodebook Semantic codebook.
 * @param scaleCodebooks Array of scale codebook groups.
 * @param scaleCount Number of scales.
 * @param hint Progressive decoding hint.
 * @param values Receives the reconstructed vector.
 * @param valuesCapacity Capacity of the values array.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SemanticAudioRvqReconstructWithHint(
    const DCP_SemanticAudioRvqFrame *frame, const DCP_SemanticAudioRvqCodebook *semanticCodebook,
    const DCP_SemanticAudioRvqScale *scaleCodebooks, dcpSize scaleCount,
    const DCP_ProgressiveHint *hint, float *values, dcpSize valuesCapacity,
    const DCP_Allocator *allocator);

/**
 * @brief Writes a semantic audio RVQ frame to a bit output.
 * @param output Destination bit output.
 * @param frame Frame to write.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SemanticAudioRvqWriteFrame(DCP_BitOutput *output,
                                          const DCP_SemanticAudioRvqFrame *frame);
/**
 * @brief Writes a semantic audio RVQ frame under a progressive hint.
 * @param output Destination bit output.
 * @param frame Frame to write.
 * @param hint Progressive encoding hint.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SemanticAudioRvqWriteFrameWithHint(DCP_BitOutput *output,
                                                  const DCP_SemanticAudioRvqFrame *frame,
                                                  const DCP_ProgressiveHint *hint);
/**
 * @brief Reads a semantic audio RVQ frame from a bit input.
 * @param input Source bit input.
 * @param out Receives the decoded frame.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SemanticAudioRvqReadFrame(DCP_BitInput *input, DCP_SemanticAudioRvqFrame **out,
                                         const DCP_Allocator *allocator);
/**
 * @brief Reads a semantic audio RVQ frame under a progressive hint.
 * @param input Source bit input.
 * @param hint Progressive decoding hint.
 * @param out Receives the decoded frame.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SemanticAudioRvqReadFrameWithHint(DCP_BitInput *input,
                                                 const DCP_ProgressiveHint *hint,
                                                 DCP_SemanticAudioRvqFrame **out,
                                                 const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
