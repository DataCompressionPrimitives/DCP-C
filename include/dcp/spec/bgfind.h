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

DCP_API DCP_Status DCP_BackgroundValueFinderFind(const dcpU8 *data, dcpSize length,
                                                 dcpU8 *background);
DCP_API DCP_Status DCP_BackgroundValueFinderCount(const dcpU8 *data, dcpSize length,
                                                  dcpU8 background, dcpSize *count);
DCP_API DCP_Status DCP_BackgroundValueFinderForeground(const dcpU8 *data, dcpSize length,
                                                       dcpU8 background,
                                                       const DCP_Allocator *allocator,
                                                       dcpSize **indices, dcpSize *indexCount);

DCP_END_EXTERN_C

#endif
