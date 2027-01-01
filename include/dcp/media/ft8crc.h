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

/**
 * @brief Number of payload bits in an FT8 message.
 */
#define DCP_FT8_CRC_PAYLOAD_BITS 77U
/**
 * @brief Number of CRC bits in an FT8 message.
 */
#define DCP_FT8_CRC_BITS 14U
/**
 * @brief Total FT8 message bits including CRC.
 */
#define DCP_FT8_CRC_MESSAGE_BITS 91U

/**
 * @brief Computes the 14-bit FT8 CRC for payload bits.
 * @param payloadBits Array of payload bit values.
 * @param payloadBitCount Number of payload bits.
 * @param crc Receives the computed CRC.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Ft8CrcCompute(const dcpU8 *payloadBits, dcpSize payloadBitCount, dcpU32 *crc);
/**
 * @brief Appends the FT8 CRC to payload bits.
 * @param payloadBits Array of payload bit values.
 * @param payloadBitCount Number of payload bits.
 * @param messageBits Receives payload bits followed by CRC bits.
 * @param messageCapacity Capacity of the messageBits array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Ft8CrcAppend(const dcpU8 *payloadBits, dcpSize payloadBitCount, dcpU8 *messageBits,
                            dcpSize messageCapacity);
/**
 * @brief Verifies the FT8 CRC of a message.
 * @param messageBits Array of message bits including CRC.
 * @param messageBitCount Number of message bits.
 * @param valid Receives DCP_TRUE when the CRC matches.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Ft8CrcVerify(const dcpU8 *messageBits, dcpSize messageBitCount, dcpBool *valid);

DCP_END_EXTERN_C

#endif
