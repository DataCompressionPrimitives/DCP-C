/*!
 * @file dcp/media/ft8ldpc.h
 * @brief FT8 LDPC encoding and decoding.
 * @ingroup dcp_media
 */

#ifndef DCP_MEDIA_FT8LDPC_H
#define DCP_MEDIA_FT8LDPC_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Number of FT8 LDPC message bits.
 */
#define DCP_FT8_LDPC_MESSAGE_BITS 91U
/**
 * @brief Number of FT8 LDPC parity bits.
 */
#define DCP_FT8_LDPC_PARITY_BITS 83U
/**
 * @brief Total FT8 LDPC codeword bits.
 */
#define DCP_FT8_LDPC_CODEWORD_BITS 174U

/**
 * @brief Computes FT8 LDPC parity bits for a message.
 * @param messageBits Array of message bit values.
 * @param messageBitCount Number of message bits.
 * @param parityBits Receives the parity bits.
 * @param parityCapacity Capacity of the parityBits array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Ft8LdpcParity(const dcpU8 *messageBits, dcpSize messageBitCount, dcpU8 *parityBits,
                             dcpSize parityCapacity);
/**
 * @brief Encodes an FT8 message with LDPC.
 * @param messageBits Array of message bit values.
 * @param messageBitCount Number of message bits.
 * @param codewordBits Receives message followed by parity bits.
 * @param codewordCapacity Capacity of the codewordBits array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Ft8LdpcEncode(const dcpU8 *messageBits, dcpSize messageBitCount, dcpU8 *codewordBits,
                             dcpSize codewordCapacity);
/**
 * @brief Verifies an FT8 LDPC codeword.
 * @param codewordBits Array of codeword bits.
 * @param codewordBitCount Number of codeword bits.
 * @param valid Receives DCP_TRUE when parity checks pass.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Ft8LdpcVerify(const dcpU8 *codewordBits, dcpSize codewordBitCount, dcpBool *valid);

DCP_END_EXTERN_C

#endif
