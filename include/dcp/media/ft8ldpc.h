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

#define DCP_FT8_LDPC_MESSAGE_BITS 91U
#define DCP_FT8_LDPC_PARITY_BITS 83U
#define DCP_FT8_LDPC_CODEWORD_BITS 174U

DCP_Status DCP_Ft8LdpcParity(const dcpU8 *messageBits, dcpSize messageBitCount, dcpU8 *parityBits,
                             dcpSize parityCapacity);
DCP_Status DCP_Ft8LdpcEncode(const dcpU8 *messageBits, dcpSize messageBitCount, dcpU8 *codewordBits,
                             dcpSize codewordCapacity);
DCP_Status DCP_Ft8LdpcVerify(const dcpU8 *codewordBits, dcpSize codewordBitCount, dcpBool *valid);

DCP_END_EXTERN_C

#endif
