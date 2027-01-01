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

/**
 * @brief Single camera event with coordinates, timestamp and polarity.
 */
typedef struct DCP_CameraEvent
{
    dcpI32 x;
    dcpI32 y;
    dcpI64 timestamp;
    dcpU8 polarity;
} DCP_CameraEvent;

/**
 * @brief Opaque encoded event camera quadtree.
 */
typedef struct DCP_EventQuadtreeResult DCP_EventQuadtreeResult;

/**
 * @brief Encodes camera events into an event quadtree.
 * @param events Array of camera events.
 * @param eventCount Number of events.
 * @param width Sensor width in pixels.
 * @param height Sensor height in pixels.
 * @param minimumBlockSize Minimum quadtree block size.
 * @param maximumBlockSize Maximum quadtree block size.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param resultOut Receives the encoded result.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreeEncode(const DCP_CameraEvent *events, dcpSize eventCount,
                                                 dcpI32 width, dcpI32 height,
                                                 dcpI32 minimumBlockSize, dcpI32 maximumBlockSize,
                                                 const DCP_Allocator *allocator,
                                                 DCP_EventQuadtreeResult **resultOut);
/**
 * @brief Decodes camera events from an event quadtree.
 * @param result Encoded quadtree result.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param eventsOut Receives an allocated event array.
 * @param eventCountOut Receives the number of events.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreeDecode(const DCP_EventQuadtreeResult *result,
                                                 const DCP_Allocator *allocator,
                                                 DCP_CameraEvent **eventsOut,
                                                 dcpSize *eventCountOut);
/**
 * @brief Destroys an event quadtree result.
 * @param result Result to destroy.
 */
DCP_API void DCP_EventCameraQuadtreeResultDestroy(DCP_EventQuadtreeResult *result);
/**
 * @brief Returns the sensor width of an event quadtree.
 * @param result Receives the operation result.
 * @param width Receives the width.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreeWidth(const DCP_EventQuadtreeResult *result,
                                                dcpI32 *width);
/**
 * @brief Returns the sensor height of an event quadtree.
 * @param result Receives the operation result.
 * @param height Receives the height.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreeHeight(const DCP_EventQuadtreeResult *result,
                                                 dcpI32 *height);
/**
 * @brief Returns the minimum block size of an event quadtree.
 * @param result Receives the operation result.
 * @param minimumBlockSize Receives the minimum block size.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreeMinimumBlockSize(const DCP_EventQuadtreeResult *result,
                                                           dcpI32 *minimumBlockSize);
/**
 * @brief Returns the maximum block size of an event quadtree.
 * @param result Receives the operation result.
 * @param maximumBlockSize Receives the maximum block size.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreeMaximumBlockSize(const DCP_EventQuadtreeResult *result,
                                                           dcpI32 *maximumBlockSize);
/**
 * @brief Returns the number of blocks in an event quadtree.
 * @param result Receives the operation result.
 * @param blockCount Receives the number of blocks.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreeBlockCount(const DCP_EventQuadtreeResult *result,
                                                     dcpSize *blockCount);
/**
 * @brief Returns the number of events in an event quadtree.
 * @param result Receives the operation result.
 * @param eventCount Receives the number of events.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreeEventCount(const DCP_EventQuadtreeResult *result,
                                                     dcpSize *eventCount);
/**
 * @brief Returns the block x-origin array of an event quadtree.
 * @param result Receives the operation result.
 * @param blockX Receives the block x-origin array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreeBlockX(const DCP_EventQuadtreeResult *result,
                                                 dcpI32 *blockX);
/**
 * @brief Returns the block y-origin array of an event quadtree.
 * @param result Receives the operation result.
 * @param blockY Receives the block y-origin array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreeBlockY(const DCP_EventQuadtreeResult *result,
                                                 dcpI32 *blockY);
/**
 * @brief Returns the block size array of an event quadtree.
 * @param result Receives the operation result.
 * @param blockSize Receives the block size array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreeBlockSize(const DCP_EventQuadtreeResult *result,
                                                    dcpI32 *blockSize);
/**
 * @brief Returns the per-block event counts of an event quadtree.
 * @param result Receives the operation result.
 * @param blockEventCounts Receives the per-block event counts.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreeBlockEventCounts(const DCP_EventQuadtreeResult *result,
                                                           dcpI32 *blockEventCounts);
/**
 * @brief Returns the per-block first timestamp array of an event quadtree.
 * @param result Receives the operation result.
 * @param blockFirstTimestamp Receives the per-block first timestamps.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreeBlockFirstTimestamp(const DCP_EventQuadtreeResult *result,
                                                              dcpI64 *blockFirstTimestamp);
/**
 * @brief Returns the event x-coordinate array of an event quadtree.
 * @param result Receives the operation result.
 * @param eventX Receives the event x coordinates.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreeEventX(const DCP_EventQuadtreeResult *result,
                                                 dcpI32 *eventX);
/**
 * @brief Returns the event y-coordinate array of an event quadtree.
 * @param result Receives the operation result.
 * @param eventY Receives the event y coordinates.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreeEventY(const DCP_EventQuadtreeResult *result,
                                                 dcpI32 *eventY);
/**
 * @brief Returns the event timestamp delta array of an event quadtree.
 * @param result Receives the operation result.
 * @param timestampDeltas Receives the event timestamp deltas.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreeTimestampDeltas(const DCP_EventQuadtreeResult *result,
                                                          dcpI64 *timestampDeltas);
/**
 * @brief Returns the event polarity array of an event quadtree.
 * @param result Receives the operation result.
 * @param polarity Receives the event polarities.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_EventCameraQuadtreePolarity(const DCP_EventQuadtreeResult *result,
                                                   dcpU8 *polarity);

DCP_END_EXTERN_C

#endif
