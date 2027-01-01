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

/**
 * @brief No predictive filter.
 */
#define DCP_PREDICTIVE_FILTER_NONE 0
/**
 * @brief Sub (left) predictive filter.
 */
#define DCP_PREDICTIVE_FILTER_SUB 1
/**
 * @brief Up predictive filter.
 */
#define DCP_PREDICTIVE_FILTER_UP 2
/**
 * @brief Average predictive filter.
 */
#define DCP_PREDICTIVE_FILTER_AVERAGE 3
/**
 * @brief Paeth predictive filter.
 */
#define DCP_PREDICTIVE_FILTER_PAETH 4

/**
 * @brief Computes the Paeth predictor for three neighbors.
 * @param left Left neighbor sample.
 * @param up Up neighbor sample.
 * @param upLeft Upper-left neighbor sample.
 * @param prediction Receives the predicted value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_PredictiveFilterPaeth(dcpI32 left, dcpI32 up, dcpI32 upLeft,
                                             dcpI32 *prediction);
/**
 * @brief Computes a predictive filter value for the selected filter.
 * @param filter Predictive filter selector.
 * @param left Left neighbor sample.
 * @param up Up neighbor sample.
 * @param upLeft Upper-left neighbor sample.
 * @param prediction Receives the predicted value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_PredictiveFilterPredict(dcpI32 filter, dcpI32 left, dcpI32 up, dcpI32 upLeft,
                                               dcpI32 *prediction);
/**
 * @brief Encodes a sample with the selected predictive filter.
 * @param filter Predictive filter selector.
 * @param value Sample value to encode.
 * @param left Left neighbor sample.
 * @param up Up neighbor sample.
 * @param upLeft Upper-left neighbor sample.
 * @param encoded Receives the encoded residual byte.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_PredictiveFilterEncode(dcpI32 filter, dcpI32 value, dcpI32 left, dcpI32 up,
                                              dcpI32 upLeft, dcpU8 *encoded);
/**
 * @brief Decodes a sample with the selected predictive filter.
 * @param filter Predictive filter selector.
 * @param value Encoded residual byte.
 * @param left Left neighbor sample.
 * @param up Up neighbor sample.
 * @param upLeft Upper-left neighbor sample.
 * @param decoded Receives the decoded sample.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_PredictiveFilterDecode(dcpI32 filter, dcpU8 value, dcpI32 left, dcpI32 up,
                                              dcpI32 upLeft, dcpU8 *decoded);

DCP_END_EXTERN_C

#endif
