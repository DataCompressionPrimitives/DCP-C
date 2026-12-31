#include "dcp/spec/colorfmt.h"

static dcpI64 dcpColorFloor(double value)
{
    dcpI64 truncated;

    if (value >= 0.0)
    {
        return (dcpI64)value;
    }
    truncated = (dcpI64)value;
    if ((double)truncated == value)
    {
        return truncated;
    }
    return truncated - 1;
}

static dcpU8 dcpColorClampRound(double value)
{
    dcpI64 rounded;

    rounded = dcpColorFloor(value + 0.5);
    if (rounded < 0)
    {
        return 0;
    }
    if (rounded > 255)
    {
        return 255;
    }
    return (dcpU8)rounded;
}

DCP_Status DCP_ColorFormatConvertorRgbToYcbcr(const dcpU8 *rgb, dcpSize rgbLength, dcpU8 *ycbcr)
{
    dcpSize index;
    dcpI32 red;
    dcpI32 green;
    dcpI32 blue;
    double y;
    double cb;
    double cr;

    if (rgb == DCP_NULL || ycbcr == DCP_NULL || rgbLength % 3 != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < rgbLength; index += 3)
    {
        red = (dcpI32)rgb[index];
        green = (dcpI32)rgb[index + 1];
        blue = (dcpI32)rgb[index + 2];
        y = 0.299 * (double)red + 0.587 * (double)green + 0.114 * (double)blue;
        cb = 128.0 - 0.168736 * (double)red - 0.331264 * (double)green + 0.5 * (double)blue;
        cr = 128.0 + 0.5 * (double)red - 0.418688 * (double)green - 0.081312 * (double)blue;
        ycbcr[index] = dcpColorClampRound(y);
        ycbcr[index + 1] = dcpColorClampRound(cb);
        ycbcr[index + 2] = dcpColorClampRound(cr);
    }
    return DCP_OK;
}

DCP_Status DCP_ColorFormatConvertorYcbcrToRgb(const dcpU8 *ycbcr, dcpSize ycbcrLength, dcpU8 *rgb)
{
    dcpSize index;
    double y;
    double cb;
    double cr;
    double red;
    double green;
    double blue;

    if (ycbcr == DCP_NULL || rgb == DCP_NULL || ycbcrLength % 3 != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < ycbcrLength; index += 3)
    {
        y = (double)ycbcr[index];
        cb = (double)ycbcr[index + 1] - 128.0;
        cr = (double)ycbcr[index + 2] - 128.0;
        red = y + 1.402 * cr;
        green = y - 0.344136 * cb - 0.714136 * cr;
        blue = y + 1.772 * cb;
        rgb[index] = dcpColorClampRound(red);
        rgb[index + 1] = dcpColorClampRound(green);
        rgb[index + 2] = dcpColorClampRound(blue);
    }
    return DCP_OK;
}

DCP_Status DCP_ColorFormatConvertorRgbToGrayscale(const dcpU8 *rgb, dcpSize rgbLength,
                                                  dcpU8 *grayscale)
{
    dcpSize pixel;
    dcpSize pixelCount;
    dcpI32 red;
    dcpI32 green;
    dcpI32 blue;

    if (rgb == DCP_NULL || grayscale == DCP_NULL || rgbLength % 3 != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    pixelCount = rgbLength / 3;
    for (pixel = 0; pixel < pixelCount; pixel++)
    {
        red = (dcpI32)rgb[pixel * 3];
        green = (dcpI32)rgb[pixel * 3 + 1];
        blue = (dcpI32)rgb[pixel * 3 + 2];
        grayscale[pixel] =
            dcpColorClampRound(0.299 * (double)red + 0.587 * (double)green + 0.114 * (double)blue);
    }
    return DCP_OK;
}
