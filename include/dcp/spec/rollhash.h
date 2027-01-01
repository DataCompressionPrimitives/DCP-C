/*!
 * @file dcp/spec/rollhash.h
 * @brief Rolling hash for chunk boundaries.
 * @ingroup dcp_spec
 */

#ifndef DCP_SPEC_ROLLING_HASH_H
#define DCP_SPEC_ROLLING_HASH_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_RollingHash DCP_RollingHash;

DCP_API DCP_Status DCP_RollingHashCreate(DCP_RollingHash **out, dcpSize windowSize, dcpI64 base,
                                         const DCP_Allocator *allocator);
DCP_API void DCP_RollingHashDestroy(DCP_RollingHash *hash);
DCP_API DCP_Status DCP_RollingHashWindowSize(const DCP_RollingHash *hash, dcpSize *windowSize);
DCP_API DCP_Status DCP_RollingHashValue(const DCP_RollingHash *hash, dcpI64 *value);
DCP_API void DCP_RollingHashReset(DCP_RollingHash *hash);
DCP_API DCP_Status DCP_RollingHashAppend(DCP_RollingHash *hash, dcpU8 value, dcpI64 *result);
DCP_API DCP_Status DCP_RollingHashSlide(DCP_RollingHash *hash, dcpU8 outgoing, dcpU8 incoming,
                                        dcpI64 *result);

DCP_END_EXTERN_C

#endif
