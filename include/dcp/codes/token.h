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

typedef double (*DCP_TokenProbabilityFn)(void *userData, dcpU64 position, dcpU32 token);

typedef struct DCP_TokenDistribution
{
    DCP_TokenProbabilityFn probability;
    void *userData;
} DCP_TokenDistribution;

typedef struct DCP_TokenArithmeticHint
{
    dcpU64 tokenCount;
    dcpU32 alphabetSize;
    const DCP_TokenDistribution *distribution;
} DCP_TokenArithmeticHint;

DCP_Status DCP_TokenArithmeticHintValidate(const DCP_TokenArithmeticHint *hint);
DCP_Status DCP_TokenArithmeticEncode(DCP_BitOutput *output, DCP_BitInput *input,
                                     const DCP_TokenArithmeticHint *hint);
DCP_Status DCP_TokenArithmeticDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                     const DCP_TokenArithmeticHint *hint);

DCP_END_EXTERN_C

#endif
