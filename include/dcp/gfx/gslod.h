/*!
 * @file dcp/gfx/gslod.h
 * @brief Gaussian splat LOD clustering.
 * @ingroup dcp_gfx
 */

#ifndef DCP_GFX_GSLOD_H
#define DCP_GFX_GSLOD_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_GaussianSplat DCP_GaussianSplat;
typedef struct DCP_SplatCluster DCP_SplatCluster;

/*!
 * Immutable Gaussian splat subset used for LOD clustering.  Position and
 * scale each have three components; spherical harmonics may have any
 * length (including zero, but the array pointer must be non-null), and all
 * arrays are copied defensively on creation.
 */
DCP_Status DCP_GaussianSplatCreate(const float position[3], const float scale[3],
                                   dcpU32 packedRotation, float opacity,
                                   const float *sphericalHarmonics, dcpSize harmonicCount,
                                   const DCP_Allocator *allocator, DCP_GaussianSplat **out);
DCP_Status DCP_GaussianSplatDestroy(DCP_GaussianSplat *splat);
dcpSize DCP_GaussianSplatHarmonicCount(const DCP_GaussianSplat *splat);
DCP_Status DCP_GaussianSplatGetPosition(const DCP_GaussianSplat *splat, float position[3]);
DCP_Status DCP_GaussianSplatGetScale(const DCP_GaussianSplat *splat, float scale[3]);
DCP_Status DCP_GaussianSplatGetRotation(const DCP_GaussianSplat *splat, dcpU32 *packedRotation);
DCP_Status DCP_GaussianSplatGetOpacity(const DCP_GaussianSplat *splat, float *opacity);
DCP_Status DCP_GaussianSplatGetSphericalHarmonics(const DCP_GaussianSplat *splat,
                                                  float *sphericalHarmonics, dcpSize capacity);

/*!
 * Morton ordering and parent proxy splats.  sortByMorton quantizes the
 * bounding box of positions to 21 bits per axis, stable-sorts by Morton
 * code and returns a caller-provided array of borrowed splat pointers.
 * buildClusters sorts the splats then groups them in clusterSize chunks.
 * Each parent stores unweighted arithmetic means of position, scale,
 * opacity and harmonics, and the first child's packed rotation unchanged.
 * Child positions are reconstructed exactly as parent position plus the
 * stored residual.  Children pointers are borrowed from the input; the
 * input splats must stay alive while the clusters are used.  Destroy the
 * returned cluster list with DCP_SplatClusterListDestroy.
 */
DCP_Status DCP_GaussianSplatSortByMorton(const DCP_GaussianSplat *const *splats, dcpSize count,
                                         const DCP_GaussianSplat **sorted,
                                         const DCP_Allocator *allocator);
DCP_Status DCP_GaussianSplatBuildClusters(const DCP_GaussianSplat *const *splats, dcpSize count,
                                          dcpSize clusterSize, const DCP_Allocator *allocator,
                                          DCP_SplatCluster ***clusters, dcpSize *clusterCount);
DCP_Status DCP_SplatClusterListDestroy(DCP_SplatCluster **clusters, dcpSize clusterCount);
DCP_Status DCP_SplatClusterGetParent(const DCP_SplatCluster *cluster,
                                     const DCP_GaussianSplat **parent);
dcpSize DCP_SplatClusterChildCount(const DCP_SplatCluster *cluster);
DCP_Status DCP_SplatClusterGetChild(const DCP_SplatCluster *cluster, dcpSize childIndex,
                                    const DCP_GaussianSplat **child);
DCP_Status DCP_SplatClusterGetResidual(const DCP_SplatCluster *cluster, dcpSize childIndex,
                                       float residual[3]);
DCP_Status DCP_SplatClusterReconstructChildPositions(const DCP_SplatCluster *cluster,
                                                     float *positions, dcpSize capacity);

DCP_END_EXTERN_C

#endif
