/*!
 * @file dcp/media/ft8crc.h
 * @brief FT8 CRC computation.
 * @ingroup dcp_media
 */

#ifndef DCP_MEDIA_FT8CRC_H
#define DCP_MEDIA_FT8CRC_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

#define DCP_FT8_CRC_PAYLOAD_BITS 77U
#define DCP_FT8_CRC_BITS 14U
#define DCP_FT8_CRC_MESSAGE_BITS 91U

DCP_Status DCP_Ft8CrcCompute(const dcpU8 *payloadBits, dcpSize payloadBitCount, dcpU32 *crc);
DCP_Status DCP_Ft8CrcAppend(const dcpU8 *payloadBits, dcpSize payloadBitCount, dcpU8 *messageBits,
                            dcpSize messageCapacity);
DCP_Status DCP_Ft8CrcVerify(const dcpU8 *messageBits, dcpSize messageBitCount, dcpBool *valid);

DCP_END_EXTERN_C

#endif
