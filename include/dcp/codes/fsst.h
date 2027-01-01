/*!
 * @file dcp/codes/fsst.h
 * @brief Fast Static Symbol Table string compression.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_FSST_H
#define DCP_CODES_FSST_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Encodes input with a Fast Static Symbol Table.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param length Number of bytes or elements in the buffer.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_FsstEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                          const DCP_Allocator *allocator);
/**
 * @brief Decodes FSST-coded input.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param length Number of bytes or elements in the buffer.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_FsstDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                          const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
