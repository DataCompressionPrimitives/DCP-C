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

/**
 * @brief Opaque rolling hash state.
 */
typedef struct DCP_RollingHash DCP_RollingHash;

/**
 * @brief Creates a rolling hash state.
 * @param out Receives the new rolling hash.
 * @param windowSize Number of bytes in the rolling window.
 * @param base Hash base multiplier.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_RollingHashCreate(DCP_RollingHash **out, dcpSize windowSize, dcpI64 base,
                                         const DCP_Allocator *allocator);
/**
 * @brief Destroys a rolling hash state.
 * @param hash Rolling hash to destroy.
 */
DCP_API void DCP_RollingHashDestroy(DCP_RollingHash *hash);
/**
 * @brief Returns the rolling hash window size.
 * @param hash Rolling hash to inspect.
 * @param windowSize Receives the window size.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_RollingHashWindowSize(const DCP_RollingHash *hash, dcpSize *windowSize);
/**
 * @brief Returns the current rolling hash value.
 * @param hash Rolling hash to inspect.
 * @param value Receives the current hash value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_RollingHashValue(const DCP_RollingHash *hash, dcpI64 *value);
/**
 * @brief Resets a rolling hash to its initial state.
 * @param hash Rolling hash to reset.
 */
DCP_API void DCP_RollingHashReset(DCP_RollingHash *hash);
/**
 * @brief Appends a byte to a rolling hash.
 * @param hash Rolling hash to update.
 * @param value Byte value to append.
 * @param result Receives the updated hash value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_RollingHashAppend(DCP_RollingHash *hash, dcpU8 value, dcpI64 *result);
/**
 * @brief Slides the rolling hash window by one byte.
 * @param hash Rolling hash to update.
 * @param outgoing Byte leaving the window.
 * @param incoming Byte entering the window.
 * @param result Receives the updated hash value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_RollingHashSlide(DCP_RollingHash *hash, dcpU8 outgoing, dcpU8 incoming,
                                        dcpI64 *result);

DCP_END_EXTERN_C

#endif
