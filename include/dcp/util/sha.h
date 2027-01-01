/*!
 * @file dcp/util/sha.h
 * @brief Incremental SHA-256 hashing API.
 * @ingroup dcp_util
 */

#ifndef DCP_UTIL_SHA_H
#define DCP_UTIL_SHA_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Size of a SHA-256 digest in bytes.
 */
#define DCP_SHA256_DIGEST_SIZE 32

/**
 * @brief Computes a SHA-256 digest over a byte buffer.
 * @param data Input byte buffer.
 * @param length Number of bytes.
 * @param digest Receives the 32-byte digest.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Sha256Digest(const dcpU8 *data, dcpSize length, dcpU8 *digest);
/**
 * @brief Computes a SHA-256 digest over a subrange of a buffer.
 * @param data Input byte buffer.
 * @param dataLength Length of the input buffer.
 * @param offset Start offset of the range.
 * @param length Length of the range.
 * @param digest Receives the 32-byte digest.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Sha256DigestRange(const dcpU8 *data, dcpSize dataLength, dcpSize offset,
                                 dcpSize length, dcpU8 *digest);
/**
 * @brief Computes a SHA-256 digest over bytes read from a bit input.
 * @param input Bit input to read from.
 * @param length Number of bytes to hash.
 * @param digest Receives the 32-byte digest.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Sha256DigestStream(DCP_BitInput *input, dcpU64 length, dcpU8 *digest);
/**
 * @brief Formats a digest as lowercase hexadecimal text.
 * @param digest Digest bytes to format.
 * @param digestLength Number of digest bytes.
 * @param hex Destination text buffer.
 * @param hexCapacity Capacity of the text buffer in bytes.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Sha256Hex(const dcpU8 *digest, dcpSize digestLength, char *hex, dcpSize hexCapacity);
/**
 * @brief Compares two byte strings in constant time.
 * @param expected First byte string.
 * @param actual Second byte string.
 * @param length Number of bytes to compare.
 * @param matches Receives comparison result.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Sha256Matches(const dcpU8 *expected, const dcpU8 *actual, dcpSize length,
                             dcpBool *matches);

DCP_END_EXTERN_C

#endif
