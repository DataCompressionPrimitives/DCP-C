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

/**
 * @brief Builds a histogram of values into equal-width bins.
 * @param values Input integer values.
 * @param valueCount Number of values.
 * @param minimum Lowest bin boundary.
 * @param maximum Highest bin boundary.
 * @param binCount Number of histogram bins.
 * @param histogram Receives the bin counts.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_ShapeBinnerBin(const dcpI32 *values, dcpSize valueCount, dcpI32 minimum,
                                      dcpI32 maximum, dcpSize binCount, dcpSize *histogram);

DCP_END_EXTERN_C

#endif
