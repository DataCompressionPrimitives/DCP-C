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

/**
 * @brief Downsamples 16-bit frames by a factor of eight into latent values.
 * @param frames Input interleaved 16-bit frame samples.
 * @param frameSamples Number of input samples.
 * @param frameLength Length of each frame.
 * @param latent Receives latent values.
 * @param latentCapacity Capacity of the latent array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LatentTemporalConditionerDownsample8(const dcpI16 *frames, dcpSize frameSamples,
                                                    dcpSize frameLength, dcpI32 *latent,
                                                    dcpSize latentCapacity);
/**
 * @brief Upsamples latent values by a factor of eight into 16-bit frames.
 * @param latent Input latent values.
 * @param latentLength Number of latent values.
 * @param outputFrameCount Number of frames to produce.
 * @param frameLength Length of each frame.
 * @param frames Receives reconstructed 16-bit samples.
 * @param framesCapacity Capacity of the frames array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LatentTemporalConditionerUpsample8(const dcpI32 *latent, dcpSize latentLength,
                                                  dcpSize outputFrameCount, dcpSize frameLength,
                                                  dcpI16 *frames, dcpSize framesCapacity);
/**
 * @brief Blends inter and intra frames for refreshed blocks.
 * @param inter Inter-predicted samples.
 * @param intra Intra-predicted samples.
 * @param sampleCount Number of samples.
 * @param blockSize Block size in samples.
 * @param refreshedBlocks Block indices to refresh.
 * @param refreshedBlockCount Number of refreshed blocks.
 * @param result Receives blended samples.
 * @param resultCapacity Capacity of the result array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_LatentTemporalConditionerBlendRefresh(const dcpI16 *inter, const dcpI16 *intra,
                                                     dcpSize sampleCount, dcpSize blockSize,
                                                     const dcpU8 *refreshedBlocks,
                                                     dcpSize refreshedBlockCount, dcpI16 *result,
                                                     dcpSize resultCapacity);

DCP_END_EXTERN_C

#endif
