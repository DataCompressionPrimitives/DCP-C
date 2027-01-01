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

DCP_Status DCP_JlSketchDouble(const double *vector, dcpSize count, dcpSize dimensions,
                              dcpSize nonzerosPerCoordinate, dcpU64 seed, double *outSketch);
DCP_Status DCP_JlSketchDoubleNonzeros(const double *vector, dcpSize count, dcpSize dimensions,
                                      dcpSize nonzerosPerCoordinate, double *outSketch);
DCP_Status DCP_JlSketchDoubleDefault(const double *vector, dcpSize count, dcpSize dimensions,
                                     double *outSketch);
DCP_Status DCP_JlSketchFloat(const float *vector, dcpSize count, dcpSize dimensions,
                             dcpSize nonzerosPerCoordinate, dcpU64 seed, float *outSketch);
DCP_Status DCP_JlSketchFloatNonzeros(const float *vector, dcpSize count, dcpSize dimensions,
                                     dcpSize nonzerosPerCoordinate, float *outSketch);
DCP_Status DCP_JlSketchFloatDefault(const float *vector, dcpSize count, dcpSize dimensions,
                                    float *outSketch);

DCP_END_EXTERN_C

#endif
