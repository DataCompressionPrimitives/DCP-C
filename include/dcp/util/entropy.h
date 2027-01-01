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

/**
 * @brief Computes the number of base-B digits needed to represent a value.
 * @param value Value to represent.
 * @param base Numeric base (at least 2).
 * @param digits Receives the digit count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EntropyDigitsToHold(dcpU64 value, dcpU64 base, dcpU32 *digits);
/**
 * @brief Computes the number of bits needed to represent a signed value.
 * @param value Signed value to represent.
 * @param bits Receives the bit count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EntropyBitsToHold(dcpI64 value, dcpU32 *bits);
/**
 * @brief Computes the number of bits needed to represent an unsigned value.
 * @param value Unsigned value to represent.
 * @param bits Receives the bit count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EntropyBitsToHoldU64(dcpU64 value, dcpU32 *bits);
/**
 * @brief Computes the largest unsigned value representable in a bit width.
 * @param sizeInBits Bit width.
 * @param value Receives the maximum value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_EntropyMaximumValue(dcpU32 sizeInBits, dcpU64 *value);

DCP_END_EXTERN_C

#endif
