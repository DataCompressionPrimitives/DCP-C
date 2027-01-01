/*!
 * @file dcp/loss/polyq.h
 * @brief Polynomial quantization helpers.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_POLYQ_H
#define DCP_LOSS_POLYQ_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Fits a polynomial to values.
 * @param values Input values.
 * @param count Number of elements to process.
 * @param degree Polynomial degree.
 * @param coefficients Receives fitted coefficients.
 * @param capacity Capacity of the coefficients array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PolynomialFit(const double *values, dcpSize count, dcpU32 degree,
                             double *coefficients, dcpSize capacity);
/**
 * @brief Evaluates a polynomial at consecutive integer points.
 * @param coefficients Polynomial coefficients.
 * @param coefficientCount Number of coefficients.
 * @param count Number of values to produce.
 * @param values Receives evaluated values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PolynomialEvaluate(const double *coefficients, dcpSize coefficientCount,
                                  dcpSize count, double *values);
/**
 * @brief Writes values using polynomial fitting.
 * @param output Destination bit output.
 * @param values Pointer to the value array.
 * @param count Number of elements to process.
 * @param degree Polynomial degree.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PolynomialWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                               dcpU32 degree);
/**
 * @brief Reads polynomial-coded values.
 * @param input Source bit input.
 * @param values Pointer to the value array.
 * @param capacity Capacity of the destination buffer in elements.
 * @param count Number of elements to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PolynomialRead(DCP_BitInput *input, double *values, dcpSize capacity,
                              dcpSize *count);

DCP_END_EXTERN_C

#endif
