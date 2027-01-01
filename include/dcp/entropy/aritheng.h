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

typedef struct DCP_ArithmeticEncoder DCP_ArithmeticEncoder;
typedef struct DCP_ArithmeticDecoder DCP_ArithmeticDecoder;

DCP_Status DCP_ArithmeticEncoderCreate(DCP_ArithmeticEncoder **out, DCP_BitOutput *output,
                                       const DCP_Allocator *allocator);
void DCP_ArithmeticEncoderDestroy(DCP_ArithmeticEncoder *encoder);
DCP_Status DCP_ArithmeticEncoderEncode(DCP_ArithmeticEncoder *encoder, dcpU64 symbolLow,
                                       dcpU64 symbolHigh, dcpU64 total);
DCP_Status DCP_ArithmeticEncoderFinish(DCP_ArithmeticEncoder *encoder);
DCP_Status DCP_ArithmeticDecoderCreate(DCP_ArithmeticDecoder **out, DCP_BitInput *input,
                                       const DCP_Allocator *allocator);
void DCP_ArithmeticDecoderDestroy(DCP_ArithmeticDecoder *decoder);
DCP_Status DCP_ArithmeticDecoderValue(const DCP_ArithmeticDecoder *decoder, dcpU64 total,
                                      dcpU64 *value);
DCP_Status DCP_ArithmeticDecoderUpdate(DCP_ArithmeticDecoder *decoder, dcpU64 symbolLow,
                                       dcpU64 symbolHigh, dcpU64 total);

DCP_END_EXTERN_C

#endif
