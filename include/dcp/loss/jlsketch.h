/*!
 * @file dcp/loss/jlsketch.h
 * @brief Johnson-Lindenstrauss random projection sketch.
 * @ingroup dcp_loss
 */

#ifndef DCP_LOSS_JLSKETCH_H
#define DCP_LOSS_JLSKETCH_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Projects a double vector with a seeded Johnson-Lindenstrauss sketch.
 * @param vector Input double vector.
 * @param count Number of elements to process.
 * @param dimensions Number of output sketch dimensions.
 * @param nonzerosPerCoordinate Number of nonzeros per output coordinate.
 * @param seed Deterministic pseudo-random seed.
 * @param outSketch Receives the sketch values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_JlSketchDouble(const double *vector, dcpSize count, dcpSize dimensions,
                              dcpSize nonzerosPerCoordinate, dcpU64 seed, double *outSketch);
/**
 * @brief Projects a double vector with a fixed nonzero count per coordinate.
 * @param vector Input double vector.
 * @param count Number of elements to process.
 * @param dimensions Number of output sketch dimensions.
 * @param nonzerosPerCoordinate Number of nonzeros per output coordinate.
 * @param outSketch Receives the sketch values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_JlSketchDoubleNonzeros(const double *vector, dcpSize count, dcpSize dimensions,
                                      dcpSize nonzerosPerCoordinate, double *outSketch);
/**
 * @brief Projects a double vector with default Johnson-Lindenstrauss parameters.
 * @param vector Input double vector.
 * @param count Number of elements to process.
 * @param dimensions Number of output sketch dimensions.
 * @param outSketch Receives the sketch values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_JlSketchDoubleDefault(const double *vector, dcpSize count, dcpSize dimensions,
                                     double *outSketch);
/**
 * @brief Projects a float vector with a seeded Johnson-Lindenstrauss sketch.
 * @param vector Input float vector.
 * @param count Number of elements to process.
 * @param dimensions Number of output sketch dimensions.
 * @param nonzerosPerCoordinate Number of nonzeros per output coordinate.
 * @param seed Deterministic pseudo-random seed.
 * @param outSketch Receives the sketch values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_JlSketchFloat(const float *vector, dcpSize count, dcpSize dimensions,
                             dcpSize nonzerosPerCoordinate, dcpU64 seed, float *outSketch);
/**
 * @brief Projects a float vector with a fixed nonzero count per coordinate.
 * @param vector Input float vector.
 * @param count Number of elements to process.
 * @param dimensions Number of output sketch dimensions.
 * @param nonzerosPerCoordinate Number of nonzeros per output coordinate.
 * @param outSketch Receives the sketch values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_JlSketchFloatNonzeros(const float *vector, dcpSize count, dcpSize dimensions,
                                     dcpSize nonzerosPerCoordinate, float *outSketch);
/**
 * @brief Projects a float vector with default Johnson-Lindenstrauss parameters.
 * @param vector Input float vector.
 * @param count Number of elements to process.
 * @param dimensions Number of output sketch dimensions.
 * @param outSketch Receives the sketch values.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_JlSketchFloatDefault(const float *vector, dcpSize count, dcpSize dimensions,
                                    float *outSketch);

DCP_END_EXTERN_C

#endif
