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

/**
 * @brief Number of coefficients in an order-2 spherical harmonic probe.
 */
#define DCP_SPHERICAL_HARMONIC_COEFFICIENT_COUNT 9

/**
 * @brief Opaque order-2 spherical harmonic probe.
 */
typedef struct DCP_SphericalHarmonicProbe DCP_SphericalHarmonicProbe;

/*!
 * Order-2 real spherical-harmonic lightmap probe with 9 immutable
 * coefficients.  Coefficients are copied defensively on creation.
 * Evaluate normalizes the direction internally and uses the same real
 * basis constants and coefficient order as the Java reference; the
 * local double-precision sqrt avoids a libm dependency.
 */
/**
 * @brief Creates an order-2 spherical harmonic probe.
 * @param coefficients Nine spherical harmonic coefficients.
 * @param coefficientCount Number of coefficients (must be 9).
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param out Receives the new probe.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SphericalHarmonicProbeCreate(const float *coefficients, dcpSize coefficientCount,
                                            const DCP_Allocator *allocator,
                                            DCP_SphericalHarmonicProbe **out);
/**
 * @brief Destroys a spherical harmonic probe.
 * @param probe Probe to destroy.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SphericalHarmonicProbeDestroy(DCP_SphericalHarmonicProbe *probe);
/**
 * @brief Copies the nine probe coefficients.
 * @param probe Probe to inspect.
 * @param coefficients Receives the nine coefficients.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SphericalHarmonicProbeGetCoefficients(const DCP_SphericalHarmonicProbe *probe,
                                                     float coefficients[9]);
/**
 * @brief Evaluates a spherical harmonic probe along a direction.
 * @param probe Probe to evaluate.
 * @param x Direction x component.
 * @param y Direction y component.
 * @param z Direction z component.
 * @param value Receives the evaluated value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SphericalHarmonicProbeEvaluate(const DCP_SphericalHarmonicProbe *probe, float x,
                                              float y, float z, double *value);

DCP_END_EXTERN_C

#endif
