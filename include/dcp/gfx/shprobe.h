/*!
 * @file dcp/gfx/shprobe.h
 * @brief Spherical harmonic probe compression.
 * @ingroup dcp_gfx
 */

#ifndef DCP_GFX_SHPROBE_H
#define DCP_GFX_SHPROBE_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

#define DCP_SPHERICAL_HARMONIC_COEFFICIENT_COUNT 9

typedef struct DCP_SphericalHarmonicProbe DCP_SphericalHarmonicProbe;

/*!
 * Order-2 real spherical-harmonic lightmap probe with 9 immutable
 * coefficients.  Coefficients are copied defensively on creation.
 * Evaluate normalizes the direction internally and uses the same real
 * basis constants and coefficient order as the Java reference; the
 * local double-precision sqrt avoids a libm dependency.
 */
DCP_Status DCP_SphericalHarmonicProbeCreate(const float *coefficients, dcpSize coefficientCount,
                                            const DCP_Allocator *allocator,
                                            DCP_SphericalHarmonicProbe **out);
DCP_Status DCP_SphericalHarmonicProbeDestroy(DCP_SphericalHarmonicProbe *probe);
DCP_Status DCP_SphericalHarmonicProbeGetCoefficients(const DCP_SphericalHarmonicProbe *probe,
                                                     float coefficients[9]);
DCP_Status DCP_SphericalHarmonicProbeEvaluate(const DCP_SphericalHarmonicProbe *probe, float x,
                                              float y, float z, double *value);

DCP_END_EXTERN_C

#endif
