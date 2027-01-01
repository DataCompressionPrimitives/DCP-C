/*!
 * @file dcp/media/flmgrn.h
 * @brief Frame-level media granularity helpers.
 * @ingroup dcp_media
 */

#ifndef DCP_MEDIA_FLMGRN_H
#define DCP_MEDIA_FLMGRN_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque film grain side-channel generator.
 */
typedef struct DCP_FilmGrainSideChannel DCP_FilmGrainSideChannel;

/**
 * @brief Creates a film grain side-channel generator.
 * @param out Receives the new generator.
 * @param intensity Grain intensity.
 * @param correlation Grain correlation.
 * @param seed PRNG seed.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_FilmGrainSideChannelCreate(DCP_FilmGrainSideChannel **out, dcpI32 intensity,
                                          dcpI32 correlation, dcpU64 seed,
                                          const DCP_Allocator *allocator);
/**
 * @brief Destroys a film grain side channel.
 * @param grain Generator to destroy.
 */
void DCP_FilmGrainSideChannelDestroy(DCP_FilmGrainSideChannel *grain);
/**
 * @brief Returns the grain intensity.
 * @param grain Generator to inspect.
 */
dcpI32 DCP_FilmGrainSideChannelIntensity(const DCP_FilmGrainSideChannel *grain);
/**
 * @brief Returns the grain correlation.
 * @param grain Generator to inspect.
 */
dcpI32 DCP_FilmGrainSideChannelCorrelation(const DCP_FilmGrainSideChannel *grain);
/**
 * @brief Returns the grain seed.
 * @param grain Generator to inspect.
 */
dcpU64 DCP_FilmGrainSideChannelSeed(const DCP_FilmGrainSideChannel *grain);
/**
 * @brief Generates grain samples.
 * @param grain Generator to use.
 * @param samples Receives generated samples.
 * @param sampleCount Number of samples to generate.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_FilmGrainSideChannelGenerate(const DCP_FilmGrainSideChannel *grain, dcpU8 *samples,
                                            dcpSize sampleCount);

DCP_END_EXTERN_C

#endif
