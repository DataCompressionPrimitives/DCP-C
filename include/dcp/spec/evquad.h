/*!
 * @file dcp/spec/evquad.h
 * @brief Event quadtree representation.
 * @ingroup dcp_spec
 */

#ifndef DCP_SPEC_EVENT_QUADTREE_H
#define DCP_SPEC_EVENT_QUADTREE_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_CameraEvent
{
    dcpI32 x;
    dcpI32 y;
    dcpI64 timestamp;
    dcpU8 polarity;
} DCP_CameraEvent;

typedef struct DCP_EventQuadtreeResult DCP_EventQuadtreeResult;

DCP_API DCP_Status DCP_EventCameraQuadtreeEncode(const DCP_CameraEvent *events, dcpSize eventCount,
                                                 dcpI32 width, dcpI32 height,
                                                 dcpI32 minimumBlockSize, dcpI32 maximumBlockSize,
                                                 const DCP_Allocator *allocator,
                                                 DCP_EventQuadtreeResult **resultOut);
DCP_API DCP_Status DCP_EventCameraQuadtreeDecode(const DCP_EventQuadtreeResult *result,
                                                 const DCP_Allocator *allocator,
                                                 DCP_CameraEvent **eventsOut,
                                                 dcpSize *eventCountOut);
DCP_API void DCP_EventCameraQuadtreeResultDestroy(DCP_EventQuadtreeResult *result);
DCP_API DCP_Status DCP_EventCameraQuadtreeWidth(const DCP_EventQuadtreeResult *result,
                                                dcpI32 *width);
DCP_API DCP_Status DCP_EventCameraQuadtreeHeight(const DCP_EventQuadtreeResult *result,
                                                 dcpI32 *height);
DCP_API DCP_Status DCP_EventCameraQuadtreeMinimumBlockSize(const DCP_EventQuadtreeResult *result,
                                                           dcpI32 *minimumBlockSize);
DCP_API DCP_Status DCP_EventCameraQuadtreeMaximumBlockSize(const DCP_EventQuadtreeResult *result,
                                                           dcpI32 *maximumBlockSize);
DCP_API DCP_Status DCP_EventCameraQuadtreeBlockCount(const DCP_EventQuadtreeResult *result,
                                                     dcpSize *blockCount);
DCP_API DCP_Status DCP_EventCameraQuadtreeEventCount(const DCP_EventQuadtreeResult *result,
                                                     dcpSize *eventCount);
DCP_API DCP_Status DCP_EventCameraQuadtreeBlockX(const DCP_EventQuadtreeResult *result,
                                                 dcpI32 *blockX);
DCP_API DCP_Status DCP_EventCameraQuadtreeBlockY(const DCP_EventQuadtreeResult *result,
                                                 dcpI32 *blockY);
DCP_API DCP_Status DCP_EventCameraQuadtreeBlockSize(const DCP_EventQuadtreeResult *result,
                                                    dcpI32 *blockSize);
DCP_API DCP_Status DCP_EventCameraQuadtreeBlockEventCounts(const DCP_EventQuadtreeResult *result,
                                                           dcpI32 *blockEventCounts);
DCP_API DCP_Status DCP_EventCameraQuadtreeBlockFirstTimestamp(const DCP_EventQuadtreeResult *result,
                                                              dcpI64 *blockFirstTimestamp);
DCP_API DCP_Status DCP_EventCameraQuadtreeEventX(const DCP_EventQuadtreeResult *result,
                                                 dcpI32 *eventX);
DCP_API DCP_Status DCP_EventCameraQuadtreeEventY(const DCP_EventQuadtreeResult *result,
                                                 dcpI32 *eventY);
DCP_API DCP_Status DCP_EventCameraQuadtreeTimestampDeltas(const DCP_EventQuadtreeResult *result,
                                                          dcpI64 *timestampDeltas);
DCP_API DCP_Status DCP_EventCameraQuadtreePolarity(const DCP_EventQuadtreeResult *result,
                                                   dcpU8 *polarity);

DCP_END_EXTERN_C

#endif
