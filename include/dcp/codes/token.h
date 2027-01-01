/*!
 * @file dcp/codes/token.h
 * @brief Token arithmetic coding primitives.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_TOKEN_H
#define DCP_CODES_TOKEN_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Callback returning the probability of a token at a position.
 */
typedef double (*DCP_TokenProbabilityFn)(void *userData, dcpU64 position, dcpU32 token);

/**
 * @brief Token probability callback and context.
 */
typedef struct DCP_TokenDistribution
{
    DCP_TokenProbabilityFn probability;
    void *userData;
} DCP_TokenDistribution;

/**
 * @brief Parameters for token arithmetic coding.
 */
typedef struct DCP_TokenArithmeticHint
{
    dcpU64 tokenCount;
    dcpU32 alphabetSize;
    const DCP_TokenDistribution *distribution;
} DCP_TokenArithmeticHint;

/**
 * @brief Validates a token arithmetic coding hint.
 * @param hint Hint to validate.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TokenArithmeticHintValidate(const DCP_TokenArithmeticHint *hint);
/**
 * @brief Encodes input with token arithmetic coding.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param hint Token coding hints.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TokenArithmeticEncode(DCP_BitOutput *output, DCP_BitInput *input,
                                     const DCP_TokenArithmeticHint *hint);
/**
 * @brief Decodes token arithmetic coded input.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param hint Token coding hints.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TokenArithmeticDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                     const DCP_TokenArithmeticHint *hint);

DCP_END_EXTERN_C

#endif
