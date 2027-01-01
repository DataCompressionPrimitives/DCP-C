/*!
 * @file dcp/sig/hadam.h
 * @brief Walsh-Hadamard transform.
 * @ingroup dcp_sig
 */

#ifndef DCP_SIG_HADAM_H
#define DCP_SIG_HADAM_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/*!
 * Orthonormal Walsh-Hadamard transform for power-of-two lengths.
 * Forward and inverse are the same self-inverse transform.  Output may
 * alias input.  Normalization uses the local Newton sqrt helper.
 */
/**
 * @brief Computes the orthonormal Walsh-Hadamard transform.
 * @param input Input values.
 * @param output Receives transformed values; may alias input.
 * @param length Number of values (power of two).
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_HadamardTransformForward(const double *input, double *output, dcpSize length);
/**
 * @brief Computes the inverse Walsh-Hadamard transform.
 * @param input Input values.
 * @param output Receives transformed values; may alias input.
 * @param length Number of values (power of two).
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_HadamardTransformInverse(const double *input, double *output, dcpSize length);

DCP_END_EXTERN_C

#endif
