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

DCP_API DCP_Status DCP_ColorFormatConvertorRgbToYcbcr(const dcpU8 *rgb, dcpSize rgbLength,
                                                      dcpU8 *ycbcr);
DCP_API DCP_Status DCP_ColorFormatConvertorYcbcrToRgb(const dcpU8 *ycbcr, dcpSize ycbcrLength,
                                                      dcpU8 *rgb);
DCP_API DCP_Status DCP_ColorFormatConvertorRgbToGrayscale(const dcpU8 *rgb, dcpSize rgbLength,
                                                          dcpU8 *grayscale);

DCP_END_EXTERN_C

#endif
