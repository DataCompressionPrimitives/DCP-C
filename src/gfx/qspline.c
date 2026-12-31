#include "dcp/gfx/qspline.h"

#include <float.h>

#include "../internal/dcpmath.h"

#define DCP_QSPLINE_PI 3.14159265358979323846

static dcpBool dcpQsplineFinite(float value)
{
    return (value >= -FLT_MAX && value <= FLT_MAX) ? DCP_TRUE : DCP_FALSE;
}

static double dcpQsplineAtan(double x)
{
    double u;
    double u2;
    double sum;

    if (x < 0.0)
    {
        return -dcpQsplineAtan(-x);
    }
    if (x > 1.0)
    {
        return DCP_QSPLINE_PI * 0.5 - dcpQsplineAtan(1.0 / x);
    }
    u = x;
    u = u / (1.0 + dcpMathSqrt(1.0 + u * u));
    u = u / (1.0 + dcpMathSqrt(1.0 + u * u));
    u2 = u * u;
    sum = u *
          (1.0 + u2 * (-1.0 / 3.0 +
                       u2 * (1.0 / 5.0 +
                             u2 * (-1.0 / 7.0 +
                                   u2 * (1.0 / 9.0 +
                                         u2 * (-1.0 / 11.0 +
                                               u2 * (1.0 / 13.0 +
                                                     u2 * (-1.0 / 15.0 +
                                                           u2 * (1.0 / 17.0 +
                                                                 u2 * (-1.0 / 19.0 +
                                                                       u2 * (1.0 / 21.0)))))))))));
    return 4.0 * sum;
}

static double dcpQsplineAcos(double x)
{
    double y;

    if (x >= 1.0)
    {
        return 0.0;
    }
    if (x <= -1.0)
    {
        return DCP_QSPLINE_PI;
    }
    y = dcpMathSqrt(1.0 - x * x);
    if (x > 0.0)
    {
        return dcpQsplineAtan(y / x);
    }
    if (x < 0.0)
    {
        return DCP_QSPLINE_PI - dcpQsplineAtan(y / (-x));
    }
    return DCP_QSPLINE_PI * 0.5;
}

static DCP_Status dcpQsplineNormalize(const float quaternion[4], double normalized[4])
{
    double norm;
    double length;
    dcpU32 index;

    norm = 0.0;
    for (index = 0; index < 4; index++)
    {
        if (!dcpQsplineFinite(quaternion[index]))
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        norm += (double)quaternion[index] * (double)quaternion[index];
    }
    if (norm == 0.0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    length = dcpMathSqrt(norm);
    for (index = 0; index < 4; index++)
    {
        normalized[index] = (double)quaternion[index] / length;
    }
    return DCP_OK;
}

static DCP_Status dcpQsplineNormalizeFloat(const float input[4], float result[4])
{
    double normalized[4];
    dcpU32 index;
    DCP_Status status;

    status = dcpQsplineNormalize(input, normalized);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < 4; index++)
    {
        result[index] = (float)normalized[index];
    }
    return DCP_OK;
}

DCP_Status DCP_QuaternionSplineSlerp(const float start[4], const float end[4], double t,
                                     float result[4])
{
    double a[4];
    double b[4];
    double dot;
    double clampedDot;
    double adjusted[4];
    double adjacency;
    double theta;
    double sinTheta;
    double weightA;
    double weightB;
    float intermediate[4];
    dcpU32 index;
    DCP_Status status;

    if (start == DCP_NULL || end == DCP_NULL || result == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!(t >= 0.0) || !(t <= 1.0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpQsplineNormalize(start, a);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpQsplineNormalize(end, b);
    if (status != DCP_OK)
    {
        return status;
    }
    dot = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
    clampedDot = dot;
    if (clampedDot < -1.0)
    {
        clampedDot = -1.0;
    }
    if (clampedDot > 1.0)
    {
        clampedDot = 1.0;
    }
    if (clampedDot < 0.0)
    {
        for (index = 0; index < 4; index++)
        {
            adjusted[index] = -b[index];
        }
    }
    else
    {
        for (index = 0; index < 4; index++)
        {
            adjusted[index] = b[index];
        }
    }
    adjacency = clampedDot < 0.0 ? -clampedDot : clampedDot;
    if (adjacency > 0.9995)
    {
        for (index = 0; index < 4; index++)
        {
            intermediate[index] = (float)(a[index] + t * (adjusted[index] - a[index]));
        }
        return dcpQsplineNormalizeFloat(intermediate, result);
    }
    theta = dcpQsplineAcos(clampedDot);
    sinTheta = dcpMathSin(theta);
    weightA = dcpMathSin((1.0 - t) * theta) / sinTheta;
    weightB = dcpMathSin(t * theta) / sinTheta;
    for (index = 0; index < 4; index++)
    {
        intermediate[index] = (float)(weightA * a[index] + weightB * adjusted[index]);
    }
    return dcpQsplineNormalizeFloat(intermediate, result);
}
