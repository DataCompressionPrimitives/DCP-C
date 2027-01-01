/*!
 * @file dcp/loss/regress.h
 * @brief Linear regression helpers.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_REGRESS_H
#define DCP_LOSS_REGRESS_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Fits a linear regression line to values.
 * @param values Input values.
 * @param count Number of values.
 * @param intercept Receives the fitted intercept.
 * @param slope Receives the fitted slope.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RegressionFitLinear(const double *values, dcpSize count, double *intercept,
                                   double *slope);
/**
 * @brief Writes values using linear regression coding.
 * @param output Destination bit output.
 * @param values Pointer to the value array.
 * @param count Number of elements to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RegressionWrite(DCP_BitOutput *output, const double *values, dcpSize count);
/**
 * @brief Reads regression-coded values.
 * @param input Source bit input.
 * @param values Pointer to the value array.
 * @param capacity Capacity of the destination buffer in elements.
 * @param count Number of elements to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_RegressionRead(DCP_BitInput *input, double *values, dcpSize capacity,
                              dcpSize *count);

DCP_END_EXTERN_C

#endif
