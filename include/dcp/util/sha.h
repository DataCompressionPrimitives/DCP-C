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

#define DCP_SHA256_DIGEST_SIZE 32

DCP_Status DCP_Sha256Digest(const dcpU8 *data, dcpSize length, dcpU8 *digest);
DCP_Status DCP_Sha256DigestRange(const dcpU8 *data, dcpSize dataLength, dcpSize offset,
                                 dcpSize length, dcpU8 *digest);
DCP_Status DCP_Sha256DigestStream(DCP_BitInput *input, dcpU64 length, dcpU8 *digest);
DCP_Status DCP_Sha256Hex(const dcpU8 *digest, dcpSize digestLength, char *hex, dcpSize hexCapacity);
DCP_Status DCP_Sha256Matches(const dcpU8 *expected, const dcpU8 *actual, dcpSize length,
                             dcpBool *matches);

DCP_END_EXTERN_C

#endif
