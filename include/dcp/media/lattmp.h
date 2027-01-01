/*!
 * @file dcp/media/lattmp.h
 * @brief Latent temporal model helpers.
 * @ingroup dcp_media
 */

#ifndef DCP_MEDIA_LATTMP_H
#define DCP_MEDIA_LATTMP_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_LatentTemporalConditionerDownsample8(const dcpI16 *frames, dcpSize frameSamples,
                                                    dcpSize frameLength, dcpI32 *latent,
                                                    dcpSize latentCapacity);
DCP_Status DCP_LatentTemporalConditionerUpsample8(const dcpI32 *latent, dcpSize latentLength,
                                                  dcpSize outputFrameCount, dcpSize frameLength,
                                                  dcpI16 *frames, dcpSize framesCapacity);
DCP_Status DCP_LatentTemporalConditionerBlendRefresh(const dcpI16 *inter, const dcpI16 *intra,
                                                     dcpSize sampleCount, dcpSize blockSize,
                                                     const dcpU8 *refreshedBlocks,
                                                     dcpSize refreshedBlockCount, dcpI16 *result,
                                                     dcpSize resultCapacity);

DCP_END_EXTERN_C

#endif
