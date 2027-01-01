/*!
 * @file dcp/media/aprs91.h
 * @brief APRS AX.25 frame encoding helpers.
 * @ingroup dcp_media
 */

#ifndef DCP_MEDIA_APRS91_H
#define DCP_MEDIA_APRS91_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Base used by APRS base-91 encoding.
 */
#define DCP_APRS_BASE91_BASE 91U

/**
 * @brief Encodes a value as a fixed-width base-91 APRS string.
 * @param value Unsigned value to encode.
 * @param digits Number of base-91 digits to output.
 * @param out Receives the encoded characters.
 * @param outCapacity Capacity of the out buffer in bytes.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AprsBase91Encode(dcpU64 value, dcpU32 digits, char *out, dcpSize outCapacity);
/**
 * @brief Decodes a base-91 APRS string into a value.
 * @param text Encoded base-91 text.
 * @param length Number of characters in text.
 * @param outValue Receives the decoded value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_AprsBase91Decode(const char *text, dcpSize length, dcpU64 *outValue);

DCP_END_EXTERN_C

#endif
