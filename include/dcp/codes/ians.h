/*!
 * @file dcp/codes/ians.h
 * @brief Interleaved ANS codec.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_IANS_H
#define DCP_CODES_IANS_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

#define DCP_INTERLEAVED_ANS_DEFAULT_LANES 2U
#define DCP_INTERLEAVED_ANS_MAX_LANES 8U

DCP_Status DCP_InterleavedAnsEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                                    dcpU32 lanes);
DCP_Status DCP_InterleavedAnsEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input,
                                         dcpSize inputLength, dcpU32 lanes,
                                         const DCP_Allocator *allocator);
DCP_Status DCP_InterleavedAnsDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                    dcpSize outputLength, dcpU32 lanes);

DCP_END_EXTERN_C

#endif
