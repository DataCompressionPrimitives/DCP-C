/*!
 * @file dcp/codes/varname.h
 * @brief Variable-name coded string codec with local identifier interning.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_VARNAME_H
#define DCP_CODES_VARNAME_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Record tag for literal text.
 */
#define DCP_VARNAME_RECORD_LITERAL 0u
/**
 * @brief Record tag for a variable name definition.
 */
#define DCP_VARNAME_RECORD_NAME_DEFINITION 1u
/**
 * @brief Record tag for a variable name reference.
 */
#define DCP_VARNAME_RECORD_NAME_REFERENCE 2u

/**
 * @brief Encodes text with variable-name interning.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_VariableNameEncode(DCP_BitOutput *output, DCP_BitInput *input,
                                  dcpSize inputLength);
/**
 * @brief Encodes text with variable-name interning using an allocator.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_VariableNameEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input,
                                       dcpSize inputLength, const DCP_Allocator *allocator);
/**
 * @brief Decodes variable-name interned text.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_VariableNameDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                  dcpSize outputLength);
/**
 * @brief Decodes variable-name interned text using an allocator.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_VariableNameDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output,
                                       dcpSize outputLength, const DCP_Allocator *allocator);
/**
 * @brief Returns whether a byte is a valid name character.
 * @param value Byte value to test.
 */
dcpBool DCP_VariableNameIsNameCharacter(dcpU8 value);

DCP_END_EXTERN_C

#endif
