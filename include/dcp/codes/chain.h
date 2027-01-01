/*!
 * @file dcp/codes/chain.h
 * @brief Transform chain composition helpers.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_CHAIN_H
#define DCP_CODES_CHAIN_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"
#include "xform.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_ChainedCodec DCP_ChainedCodec;

DCP_Status DCP_ChainedCodecCreate(DCP_ChainedCodec **out, const DCP_Codec *terminal,
                                  const DCP_Transform *stages, dcpSize stageCount,
                                  const DCP_Allocator *allocator);
void DCP_ChainedCodecDestroy(DCP_ChainedCodec *codec);
DCP_Status DCP_ChainedCodecStageCount(const DCP_ChainedCodec *codec, dcpSize *count);
DCP_Status DCP_ChainedCodecEncode(DCP_ChainedCodec *codec, DCP_BitOutput *output,
                                  DCP_BitInput *input, const void *hint);
DCP_Status DCP_ChainedCodecDecode(DCP_ChainedCodec *codec, DCP_BitInput *input,
                                  DCP_BitOutput *output, const void *hint);

DCP_END_EXTERN_C

#endif
