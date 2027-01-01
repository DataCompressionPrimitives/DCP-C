/*!
 * @file dcp/codes/tans.h
 * @brief Table-based ANS (tANS) codec.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_TANS_H
#define DCP_CODES_TANS_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

typedef enum DCP_TansSpreadMode
{
    DCP_TANS_SPREAD_FAST = 0,
    DCP_TANS_SPREAD_CONTIGUOUS = 1
} DCP_TansSpreadMode;

DCP_Status DCP_TansEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                          DCP_TansSpreadMode spreadMode);
DCP_Status DCP_TansEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                               DCP_TansSpreadMode spreadMode, const DCP_Allocator *allocator);
DCP_Status DCP_TansDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                          DCP_TansSpreadMode spreadMode);
DCP_Status DCP_TansDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                               DCP_TansSpreadMode spreadMode, const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
