/*!
 * @file dcp/spec/colorfmt.h
 * @brief Color format conversion and packing.
 * @ingroup dcp_spec
 */

#ifndef DCP_SPEC_COLOR_FORMAT_H
#define DCP_SPEC_COLOR_FORMAT_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Converts packed RGB bytes to YCbCr.
 * @param rgb Input RGB bytes.
 * @param rgbLength Number of RGB bytes.
 * @param ycbcr Receives YCbCr bytes.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_ColorFormatConvertorRgbToYcbcr(const dcpU8 *rgb, dcpSize rgbLength,
                                                      dcpU8 *ycbcr);
/**
 * @brief Converts packed YCbCr bytes to RGB.
 * @param ycbcr Input YCbCr bytes.
 * @param ycbcrLength Number of YCbCr bytes.
 * @param rgb Receives RGB bytes.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_ColorFormatConvertorYcbcrToRgb(const dcpU8 *ycbcr, dcpSize ycbcrLength,
                                                      dcpU8 *rgb);
/**
 * @brief Converts packed RGB bytes to grayscale.
 * @param rgb Input RGB bytes.
 * @param rgbLength Number of RGB bytes.
 * @param grayscale Receives grayscale bytes.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_ColorFormatConvertorRgbToGrayscale(const dcpU8 *rgb, dcpSize rgbLength,
                                                          dcpU8 *grayscale);

DCP_END_EXTERN_C

#endif
