/*!
 * @file dcp/codes/smaz.h
 * @brief Smaz-style dictionary codec for short text strings.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_SMAZ_H
#define DCP_CODES_SMAZ_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Smaz escape byte introducing literal runs.
 */
#define DCP_SMAZ_LITERAL_ESCAPE 254u
/**
 * @brief Maximum literal run length in Smaz coding.
 */
#define DCP_SMAZ_MAX_LITERAL_RUN 255u

/**
 * @brief Encodes short text with the Smaz dictionary.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SmazEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength);
/**
 * @brief Encodes short text with the Smaz dictionary using an allocator.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SmazEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength,
                               const DCP_Allocator *allocator);
/**
 * @brief Decodes Smaz-coded text.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SmazDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength);
/**
 * @brief Returns the number of entries in the Smaz dictionary.
 */
dcpSize DCP_SmazDictionarySize(void);
/**
 * @brief Returns the byte string for a Smaz dictionary code.
 * @param code Smaz dictionary code.
 * @param bytes Receives a pointer to the entry bytes.
 * @param length Receives the entry length.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SmazDictionaryEntry(dcpU32 code, const dcpU8 **bytes, dcpSize *length);

DCP_END_EXTERN_C

#endif
