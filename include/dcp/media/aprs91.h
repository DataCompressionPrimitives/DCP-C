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

#define DCP_APRS_BASE91_BASE 91U

DCP_Status DCP_AprsBase91Encode(dcpU64 value, dcpU32 digits, char *out, dcpSize outCapacity);
DCP_Status DCP_AprsBase91Decode(const char *text, dcpSize length, dcpU64 *outValue);

DCP_END_EXTERN_C

#endif
