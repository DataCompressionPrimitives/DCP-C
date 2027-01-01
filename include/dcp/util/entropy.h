/*!
 * @file dcp/util/entropy.h
 * @brief Shannon entropy and symbol information helpers.
 * @ingroup dcp_util
 */

#ifndef DCP_UTIL_ENTROPY_H
#define DCP_UTIL_ENTROPY_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_EntropyDigitsToHold(dcpU64 value, dcpU64 base, dcpU32 *digits);
DCP_Status DCP_EntropyBitsToHold(dcpI64 value, dcpU32 *bits);
DCP_Status DCP_EntropyBitsToHoldU64(dcpU64 value, dcpU32 *bits);
DCP_Status DCP_EntropyMaximumValue(dcpU32 sizeInBits, dcpU64 *value);

DCP_END_EXTERN_C

#endif
