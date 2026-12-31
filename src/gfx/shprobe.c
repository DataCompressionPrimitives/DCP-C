#include "dcp/gfx/shprobe.h"

#include <float.h>

#include "../internal/dcpmath.h"

struct DCP_SphericalHarmonicProbe
{
    const DCP_Allocator *allocator;
    float coefficients[9];
};

static dcpBool dcpShProbeFinite(float value)
{
    return (value >= -FLT_MAX && value <= FLT_MAX) ? DCP_TRUE : DCP_FALSE;
}

DCP_Status DCP_SphericalHarmonicProbeCreate(const float *coefficients, dcpSize coefficientCount,
                                            const DCP_Allocator *allocator,
                                            DCP_SphericalHarmonicProbe **out)
{
    const DCP_Allocator *selected;
    DCP_SphericalHarmonicProbe *probe;
    dcpU32 index;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (coefficients == DCP_NULL || coefficientCount != DCP_SPHERICAL_HARMONIC_COEFFICIENT_COUNT)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < DCP_SPHERICAL_HARMONIC_COEFFICIENT_COUNT; index++)
    {
        if (!dcpShProbeFinite(coefficients[index]))
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    selected = allocator != DCP_NULL ? allocator : DCP_DefaultAllocator();
    probe = (DCP_SphericalHarmonicProbe *)DCP_AllocatorAllocate(
        selected, (dcpSize)sizeof(DCP_SphericalHarmonicProbe));
    if (probe == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    probe->allocator = selected;
    for (index = 0; index < DCP_SPHERICAL_HARMONIC_COEFFICIENT_COUNT; index++)
    {
        probe->coefficients[index] = coefficients[index];
    }
    *out = probe;
    return DCP_OK;
}

DCP_Status DCP_SphericalHarmonicProbeDestroy(DCP_SphericalHarmonicProbe *probe)
{
    if (probe == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    DCP_AllocatorDeallocate(probe->allocator, probe);
    return DCP_OK;
}

DCP_Status DCP_SphericalHarmonicProbeGetCoefficients(const DCP_SphericalHarmonicProbe *probe,
                                                     float coefficients[9])
{
    dcpU32 index;

    if (probe == DCP_NULL || coefficients == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < DCP_SPHERICAL_HARMONIC_COEFFICIENT_COUNT; index++)
    {
        coefficients[index] = probe->coefficients[index];
    }
    return DCP_OK;
}

DCP_Status DCP_SphericalHarmonicProbeEvaluate(const DCP_SphericalHarmonicProbe *probe, float x,
                                              float y, float z, double *value)
{
    double length;
    double nx;
    double ny;
    double nz;
    double result;
    const float *c;

    if (probe == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpShProbeFinite(x) || !dcpShProbeFinite(y) || !dcpShProbeFinite(z))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    length = dcpMathSqrt((double)x * (double)x + (double)y * (double)y + (double)z * (double)z);
    if (length == 0.0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    nx = (double)x / length;
    ny = (double)y / length;
    nz = (double)z / length;
    c = probe->coefficients;
    result = (double)c[0] * 0.28209479177387814;
    result += (double)c[1] * 0.4886025119029199 * ny;
    result += (double)c[2] * 0.4886025119029199 * nz;
    result += (double)c[3] * 0.4886025119029199 * nx;
    result += (double)c[4] * 1.0925484305920792 * nx * ny;
    result += (double)c[5] * 1.0925484305920792 * ny * nz;
    result += (double)c[6] * 0.31539156525252005 * (3.0 * nz * nz - 1.0);
    result += (double)c[7] * 1.0925484305920792 * nx * nz;
    result += (double)c[8] * 0.5462742152960396 * (nx * nx - ny * ny);
    *value = result;
    return DCP_OK;
}
