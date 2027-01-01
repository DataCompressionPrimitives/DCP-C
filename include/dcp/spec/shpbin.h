/*!
 * @file dcp/spec/shpbin.h
 * @brief Shape binarization helpers.
 * @ingroup dcp_spec
 */

#ifndef DCP_SPEC_SHAPE_BINNER_H
#define DCP_SPEC_SHAPE_BINNER_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

DCP_API DCP_Status DCP_ShapeBinnerBin(const dcpI32 *values, dcpSize valueCount, dcpI32 minimum,
                                      dcpI32 maximum, dcpSize binCount, dcpSize *histogram);

DCP_END_EXTERN_C

#endif
