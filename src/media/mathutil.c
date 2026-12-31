#include "mathutil.h"

#include "internal/dcpmath.h"

#include <string.h>

dcpBool dcpMediaDoubleFinite(double value)
{
    dcpU64 bits;

    bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return ((bits >> 52) & (dcpU64)0x7FF) != (dcpU64)0x7FF ? DCP_TRUE : DCP_FALSE;
}

dcpBool dcpMediaFloatFinite(float value)
{
    dcpU32 bits;

    bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return ((bits >> 23) & (dcpU32)0xFF) != (dcpU32)0xFF ? DCP_TRUE : DCP_FALSE;
}

static double dcpMediaBitsToDouble(dcpU64 bits)
{
    double value;

    value = 0.0;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static double dcpMediaPow2(dcpI32 exponent)
{
    dcpU64 bits;
    double result;

    if (exponent >= 1024)
    {
        bits = ((dcpU64)0x7FFUL) << 52;
        return dcpMediaBitsToDouble(bits);
    }
    if (exponent <= -1075)
    {
        return 0.0;
    }
    if (exponent >= -1022)
    {
        bits = ((dcpU64)(exponent + 1023)) << 52;
        return dcpMediaBitsToDouble(bits);
    }
    bits = ((dcpU64)1) << 52;
    result = dcpMediaBitsToDouble(bits);
    while (exponent < -1022)
    {
        result *= 0.5;
        exponent++;
    }
    return result;
}

double dcpMediaFloorDouble(double value)
{
    dcpI64 truncated;

    if (value >= 0.0)
    {
        if (value < 4503599627370496.0)
        {
            return (double)(dcpI64)value;
        }
        return value;
    }
    if (value > -4503599627370496.0)
    {
        truncated = (dcpI64)value;
        if ((double)truncated != value)
        {
            truncated--;
        }
        return (double)truncated;
    }
    return value;
}

dcpI64 dcpMediaRoundToI64(double value)
{
    double shifted;
    double floored;

    if (value != value)
    {
        return 0;
    }
    shifted = value + 0.5;
    if (shifted >= 9223372036854775808.0)
    {
        return DCP_I64_MAX;
    }
    if (shifted <= -9223372036854775808.0)
    {
        return DCP_I64_MIN;
    }
    floored = dcpMediaFloorDouble(shifted);
    return (dcpI64)floored;
}

double dcpMediaExp(double value)
{
    static const double ln2Hi = 6.93147180369123816490e-01;
    static const double ln2Lo = 1.90821492927058770002e-10;
    static const double invLn2 = 1.44269504088896338700e+00;
    double r;
    double term;
    double sum;
    dcpI32 k;
    dcpU32 n;

    if (value != value)
    {
        return value;
    }
    if (value > 709.782712893383973096)
    {
        return dcpMediaPow2(2000);
    }
    if (value < -745.133219101941108420)
    {
        return 0.0;
    }
    k = (dcpI32)dcpMediaFloorDouble(value * invLn2 + 0.5);
    r = value - (double)k * ln2Hi - (double)k * ln2Lo;
    term = 1.0;
    sum = 1.0;
    for (n = 1; n <= 24; n++)
    {
        term *= r / (double)n;
        sum += term;
    }
    return sum * dcpMediaPow2(k);
}

double dcpMediaAtan(double value)
{
    double z;
    double z2;
    double term;
    double sum;
    double add;
    double offset;
    double scale;
    dcpI32 negative;
    dcpI32 inverted;
    dcpI32 doublings;
    dcpU32 n;

    negative = value < 0.0 ? 1 : 0;
    z = negative ? -value : value;
    offset = 0.0;
    inverted = 0;
    if (z > 1.0)
    {
        offset = DCP_MATH_PI / 2.0;
        z = 1.0 / z;
        inverted = 1;
    }
    doublings = 0;
    while (z > 0.0625 && doublings < 8)
    {
        z = z / (1.0 + dcpMathSqrt(1.0 + z * z));
        doublings++;
    }
    z2 = z * z;
    term = z;
    sum = z;
    for (n = 1; n <= 24; n++)
    {
        term *= -z2;
        add = term / (double)(2U * n + 1U);
        sum += add;
        if (add < 1.0e-20 && add > -1.0e-20)
        {
            break;
        }
    }
    scale = (double)((dcpU32)1U << (dcpU32)doublings);
    sum *= scale;
    if (inverted != 0)
    {
        sum = offset - sum;
    }
    return negative ? -sum : sum;
}

double dcpMediaAtan2(double y, double x)
{
    double ratio;

    if (y == 0.0)
    {
        if (x < 0.0)
        {
            return DCP_MATH_PI;
        }
        return 0.0;
    }
    if (x == 0.0)
    {
        return y > 0.0 ? DCP_MATH_PI / 2.0 : -DCP_MATH_PI / 2.0;
    }
    if (y < 0.0)
    {
        if (y < -x && x > 0.0)
        {
            ratio = x / y;
            return -DCP_MATH_PI / 2.0 - dcpMediaAtan(ratio);
        }
        if (-y > -x && x < 0.0)
        {
            ratio = x / y;
            return -DCP_MATH_PI / 2.0 - dcpMediaAtan(ratio);
        }
    }
    else
    {
        if (y > x && x > 0.0)
        {
            ratio = x / y;
            return DCP_MATH_PI / 2.0 - dcpMediaAtan(ratio);
        }
        if (y > -x && x < 0.0)
        {
            ratio = x / y;
            return DCP_MATH_PI / 2.0 - dcpMediaAtan(ratio);
        }
    }
    ratio = dcpMediaAtan(y / x);
    if (x > 0.0)
    {
        return ratio;
    }
    if (y > 0.0)
    {
        return ratio + DCP_MATH_PI;
    }
    if (y < 0.0)
    {
        return ratio - DCP_MATH_PI;
    }
    return DCP_MATH_PI;
}

dcpU64 dcpMediaMix64(dcpU64 value)
{
    value += DCP_MEDIA_MIX_GAMMA;
    value = (value ^ (value >> 30)) * DCP_MEDIA_MIX_M1;
    value = (value ^ (value >> 27)) * DCP_MEDIA_MIX_M2;
    return value ^ (value >> 31);
}
