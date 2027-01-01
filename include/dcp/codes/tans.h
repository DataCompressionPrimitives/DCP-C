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

/**
 * @brief Table spread strategy for table-based ANS.
 */
typedef enum DCP_TansSpreadMode
{
    DCP_TANS_SPREAD_FAST = 0,
    DCP_TANS_SPREAD_CONTIGUOUS = 1
} DCP_TansSpreadMode;

/**
 * @brief Encodes input with table-based ANS.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param spreadMode Symbol spread strategy.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TansEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                          DCP_TansSpreadMode spreadMode);
/**
 * @brief Encodes input with table-based ANS using an allocator.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param spreadMode Symbol spread strategy.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TansEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                               DCP_TansSpreadMode spreadMode, const DCP_Allocator *allocator);
/**
 * @brief Decodes table-based ANS input.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @param spreadMode Symbol spread strategy.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TansDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                          DCP_TansSpreadMode spreadMode);
/**
 * @brief Decodes table-based ANS input using an allocator.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @param spreadMode Symbol spread strategy.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TansDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength,
                               DCP_TansSpreadMode spreadMode, const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
