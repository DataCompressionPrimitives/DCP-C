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

/**
 * @brief Opaque immutable Gaussian splat.
 */
typedef struct DCP_GaussianSplat DCP_GaussianSplat;
/**
 * @brief Opaque cluster with a parent proxy splat.
 */
typedef struct DCP_SplatCluster DCP_SplatCluster;

/*!
 * Immutable Gaussian splat subset used for LOD clustering.  Position and
 * scale each have three components; spherical harmonics may have any
 * length (including zero, but the array pointer must be non-null), and all
 * arrays are copied defensively on creation.
 */
/**
 * @brief Creates an immutable Gaussian splat.
 * @param position Three position components.
 * @param scale Three scale components.
 * @param packedRotation Packed rotation value.
 * @param opacity Splat opacity.
 * @param sphericalHarmonics Spherical harmonic coefficients.
 * @param harmonicCount Number of harmonic coefficients.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param out Receives the new splat.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GaussianSplatCreate(const float position[3], const float scale[3],
                                   dcpU32 packedRotation, float opacity,
                                   const float *sphericalHarmonics, dcpSize harmonicCount,
                                   const DCP_Allocator *allocator, DCP_GaussianSplat **out);
/**
 * @brief Destroys a Gaussian splat.
 * @param splat Splat to destroy.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GaussianSplatDestroy(DCP_GaussianSplat *splat);
/**
 * @brief Returns the number of spherical harmonic coefficients.
 * @param splat Splat to inspect.
 */
dcpSize DCP_GaussianSplatHarmonicCount(const DCP_GaussianSplat *splat);
/**
 * @brief Copies the splat position.
 * @param splat Splat to inspect.
 * @param position Receives three position components.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GaussianSplatGetPosition(const DCP_GaussianSplat *splat, float position[3]);
/**
 * @brief Copies the splat scale.
 * @param splat Splat to inspect.
 * @param scale Receives three scale components.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GaussianSplatGetScale(const DCP_GaussianSplat *splat, float scale[3]);
/**
 * @brief Returns the packed rotation of a splat.
 * @param splat Splat to inspect.
 * @param packedRotation Receives the packed rotation.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GaussianSplatGetRotation(const DCP_GaussianSplat *splat, dcpU32 *packedRotation);
/**
 * @brief Returns the opacity of a splat.
 * @param splat Splat to inspect.
 * @param opacity Receives the opacity.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GaussianSplatGetOpacity(const DCP_GaussianSplat *splat, float *opacity);
/**
 * @brief Copies the spherical harmonic coefficients.
 * @param splat Splat to inspect.
 * @param sphericalHarmonics Receives the coefficients.
 * @param capacity Capacity of the sphericalHarmonics array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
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
/**
 * @brief Sorts splats by 3D Morton code.
 * @param splats Array of splat pointers.
 * @param count Number of splats.
 * @param sorted Receives the sorted pointer array.
 * @param allocator Allocator to use.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GaussianSplatSortByMorton(const DCP_GaussianSplat *const *splats, dcpSize count,
                                         const DCP_GaussianSplat **sorted,
                                         const DCP_Allocator *allocator);
/**
 * @brief Groups splats into parent-proxy LOD clusters.
 * @param splats Array of splat pointers.
 * @param count Number of splats.
 * @param clusterSize Maximum children per cluster.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param clusters Receives the allocated cluster array.
 * @param clusterCount Receives the number of clusters.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_GaussianSplatBuildClusters(const DCP_GaussianSplat *const *splats, dcpSize count,
                                          dcpSize clusterSize, const DCP_Allocator *allocator,
                                          DCP_SplatCluster ***clusters, dcpSize *clusterCount);
/**
 * @brief Destroys an array of splat clusters.
 * @param clusters Cluster array to destroy.
 * @param clusterCount Number of clusters.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SplatClusterListDestroy(DCP_SplatCluster **clusters, dcpSize clusterCount);
/**
 * @brief Returns the parent proxy splat of a cluster.
 * @param cluster Cluster to inspect.
 * @param parent Receives the parent proxy splat.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SplatClusterGetParent(const DCP_SplatCluster *cluster,
                                     const DCP_GaussianSplat **parent);
/**
 * @brief Returns the number of children in a cluster.
 * @param cluster Cluster to inspect.
 */
dcpSize DCP_SplatClusterChildCount(const DCP_SplatCluster *cluster);
/**
 * @brief Returns a child splat of a cluster.
 * @param cluster Cluster to inspect.
 * @param childIndex Zero-based child index.
 * @param child Receives the child splat.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SplatClusterGetChild(const DCP_SplatCluster *cluster, dcpSize childIndex,
                                    const DCP_GaussianSplat **child);
/**
 * @brief Returns the position residual of a child.
 * @param cluster Cluster to inspect.
 * @param childIndex Zero-based child index.
 * @param residual Receives the three residual components.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SplatClusterGetResidual(const DCP_SplatCluster *cluster, dcpSize childIndex,
                                       float residual[3]);
/**
 * @brief Reconstructs all child positions of a cluster.
 * @param cluster Cluster to reconstruct.
 * @param positions Receives reconstructed child positions.
 * @param capacity Capacity of the positions array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_SplatClusterReconstructChildPositions(const DCP_SplatCluster *cluster,
                                                     float *positions, dcpSize capacity);

DCP_END_EXTERN_C

#endif
