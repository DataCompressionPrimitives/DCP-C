/*!
 * @file dcp/entropy/aritheng.h
 * @brief Arithmetic coding probability engine.
 * @ingroup dcp_entropy
 */

#ifndef DCP_ENTROPY_ARITHENG_H
#define DCP_ENTROPY_ARITHENG_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque arithmetic encoder state.
 */
typedef struct DCP_ArithmeticEncoder DCP_ArithmeticEncoder;
/**
 * @brief Opaque arithmetic decoder state.
 */
typedef struct DCP_ArithmeticDecoder DCP_ArithmeticDecoder;

/**
 * @brief Creates an arithmetic encoder writing to a bit output.
 * @param out Receives the new encoder.
 * @param output Destination bit output.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ArithmeticEncoderCreate(DCP_ArithmeticEncoder **out, DCP_BitOutput *output,
                                       const DCP_Allocator *allocator);
/**
 * @brief Destroys an arithmetic encoder.
 * @param encoder Encoder to destroy.
 */
void DCP_ArithmeticEncoderDestroy(DCP_ArithmeticEncoder *encoder);
/**
 * @brief Encodes a symbol interval in an arithmetic encoder.
 * @param encoder Encoder to use.
 * @param symbolLow Low end of the symbol interval.
 * @param symbolHigh High end of the symbol interval.
 * @param total Total frequency.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ArithmeticEncoderEncode(DCP_ArithmeticEncoder *encoder, dcpU64 symbolLow,
                                       dcpU64 symbolHigh, dcpU64 total);
/**
 * @brief Flushes the final state of an arithmetic encoder.
 * @param encoder Encoder to finish.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ArithmeticEncoderFinish(DCP_ArithmeticEncoder *encoder);
/**
 * @brief Creates an arithmetic decoder reading from a bit input.
 * @param out Receives the new decoder.
 * @param input Source bit input.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ArithmeticDecoderCreate(DCP_ArithmeticDecoder **out, DCP_BitInput *input,
                                       const DCP_Allocator *allocator);
/**
 * @brief Destroys an arithmetic decoder.
 * @param decoder Decoder to destroy.
 */
void DCP_ArithmeticDecoderDestroy(DCP_ArithmeticDecoder *decoder);
/**
 * @brief Returns the current scaled value of an arithmetic decoder.
 * @param decoder Decoder to inspect.
 * @param total Total frequency.
 * @param value Receives the scaled value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ArithmeticDecoderValue(const DCP_ArithmeticDecoder *decoder, dcpU64 total,
                                      dcpU64 *value);
/**
 * @brief Updates an arithmetic decoder for a decoded symbol interval.
 * @param decoder Decoder to update.
 * @param symbolLow Low end of the decoded interval.
 * @param symbolHigh High end of the decoded interval.
 * @param total Total frequency.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ArithmeticDecoderUpdate(DCP_ArithmeticDecoder *decoder, dcpU64 symbolLow,
                                       dcpU64 symbolHigh, dcpU64 total);

DCP_END_EXTERN_C

#endif
