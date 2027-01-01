/*!
 * @file dcp/spec/bgfind.h
 * @brief Background model discovery helpers for video coding.
 * @ingroup dcp_spec
 */

#ifndef DCP_SPEC_BACKGROUND_FINDER_H
#define DCP_SPEC_BACKGROUND_FINDER_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Finds the most frequent background byte value in a buffer.
 * @param data Input byte data.
 * @param length Number of bytes.
 * @param background Receives the detected background byte.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BackgroundValueFinderFind(const dcpU8 *data, dcpSize length,
                                                 dcpU8 *background);
/**
 * @brief Counts bytes equal to the background value.
 * @param data Input byte data.
 * @param length Number of bytes.
 * @param background Background byte value.
 * @param count Receives the number of matching bytes.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BackgroundValueFinderCount(const dcpU8 *data, dcpSize length,
                                                  dcpU8 background, dcpSize *count);
/**
 * @brief Collects indices of bytes that differ from the background.
 * @param data Input byte data.
 * @param length Number of bytes.
 * @param background Background byte value.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param indices Receives an allocated index array.
 * @param indexCount Receives the number of indices.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_BackgroundValueFinderForeground(const dcpU8 *data, dcpSize length,
                                                       dcpU8 background,
                                                       const DCP_Allocator *allocator,
                                                       dcpSize **indices, dcpSize *indexCount);

DCP_END_EXTERN_C

#endif
