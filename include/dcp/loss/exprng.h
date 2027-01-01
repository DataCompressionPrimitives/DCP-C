/*!
 * @file dcp/loss/exprng.h
 * @brief Exponent range coding helpers.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_EXPRNG_H
#define DCP_LOSS_EXPRNG_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

DCP_Status DCP_ExponentialRangeWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                                     dcpU32 bits);
DCP_Status DCP_ExponentialRangeRead(DCP_BitInput *input, double *values, dcpSize capacity,
                                    dcpSize *count);

DCP_END_EXTERN_C

#endif
