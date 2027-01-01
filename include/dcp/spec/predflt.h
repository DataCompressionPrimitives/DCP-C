/*!
 * @file dcp/spec/predflt.h
 * @brief Prediction filter helpers.
 * @ingroup dcp_spec
 */

#ifndef DCP_SPEC_PREDICTIVE_FILTER_H
#define DCP_SPEC_PREDICTIVE_FILTER_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

#define DCP_PREDICTIVE_FILTER_NONE 0
#define DCP_PREDICTIVE_FILTER_SUB 1
#define DCP_PREDICTIVE_FILTER_UP 2
#define DCP_PREDICTIVE_FILTER_AVERAGE 3
#define DCP_PREDICTIVE_FILTER_PAETH 4

DCP_API DCP_Status DCP_PredictiveFilterPaeth(dcpI32 left, dcpI32 up, dcpI32 upLeft,
                                             dcpI32 *prediction);
DCP_API DCP_Status DCP_PredictiveFilterPredict(dcpI32 filter, dcpI32 left, dcpI32 up, dcpI32 upLeft,
                                               dcpI32 *prediction);
DCP_API DCP_Status DCP_PredictiveFilterEncode(dcpI32 filter, dcpI32 value, dcpI32 left, dcpI32 up,
                                              dcpI32 upLeft, dcpU8 *encoded);
DCP_API DCP_Status DCP_PredictiveFilterDecode(dcpI32 filter, dcpU8 value, dcpI32 left, dcpI32 up,
                                              dcpI32 upLeft, dcpU8 *decoded);

DCP_END_EXTERN_C

#endif
