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

typedef struct DCP_FilmGrainSideChannel DCP_FilmGrainSideChannel;

DCP_Status DCP_FilmGrainSideChannelCreate(DCP_FilmGrainSideChannel **out, dcpI32 intensity,
                                          dcpI32 correlation, dcpU64 seed,
                                          const DCP_Allocator *allocator);
void DCP_FilmGrainSideChannelDestroy(DCP_FilmGrainSideChannel *grain);
dcpI32 DCP_FilmGrainSideChannelIntensity(const DCP_FilmGrainSideChannel *grain);
dcpI32 DCP_FilmGrainSideChannelCorrelation(const DCP_FilmGrainSideChannel *grain);
dcpU64 DCP_FilmGrainSideChannelSeed(const DCP_FilmGrainSideChannel *grain);
DCP_Status DCP_FilmGrainSideChannelGenerate(const DCP_FilmGrainSideChannel *grain, dcpU8 *samples,
                                            dcpSize sampleCount);

DCP_END_EXTERN_C

#endif
