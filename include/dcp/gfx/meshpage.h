/*!
 * @file dcp/gfx/meshpage.h
 * @brief Mesh page layout and packing.
 * @ingroup dcp_gfx
 */

#ifndef DCP_GFX_MESHPAGE_H
#define DCP_GFX_MESHPAGE_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque immutable meshlet cluster page.
 */
typedef struct DCP_MeshletClusterPage DCP_MeshletClusterPage;

/*!
 * Immutable fixed-capacity meshlet page using high-water-mark local vertex
 * indices and parallelogram-predicted vertex positions.  Global vertex
 * indices are localized in first-seen order; local index values never
 * decrease.  Positions are reconstructed exactly from the page predictor
 * base and residuals (the identity predictor is used until three local
 * vertices exist).  globalPositions holds xyz triples, so its value count
 * must be a multiple of 3.  Every global index must reference an existing
 * vertex and at most maxVertices distinct vertices may appear.  The
 * predictor array entry for each input index is its assigned local index,
 * matching the reference loop.
 */
/**
 * @brief Builds an immutable meshlet cluster page.
 * @param pageId Page identifier.
 * @param maxVertices Maximum vertices in the page.
 * @param globalIndices Array of global vertex indices.
 * @param indexCount Number of global indices.
 * @param globalPositions Array of xyz position triples.
 * @param positionValueCount Number of values in globalPositions.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param out Receives the new page.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MeshletClusterPageBuild(dcpI32 pageId, dcpI32 maxVertices,
                                       const dcpI32 *globalIndices, dcpSize indexCount,
                                       const float *globalPositions, dcpSize positionValueCount,
                                       const DCP_Allocator *allocator,
                                       DCP_MeshletClusterPage **out);
/**
 * @brief Destroys a meshlet cluster page.
 * @param page Page to destroy.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MeshletClusterPageDestroy(DCP_MeshletClusterPage *page);
/**
 * @brief Returns the page identifier.
 * @param page Page to inspect.
 * @param pageId Receives the page identifier.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MeshletClusterPageGetPageId(const DCP_MeshletClusterPage *page, dcpI32 *pageId);
/**
 * @brief Returns the page vertex capacity.
 * @param page Page to inspect.
 * @param maxVertices Receives the maximum vertices.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MeshletClusterPageGetMaxVertices(const DCP_MeshletClusterPage *page,
                                                dcpI32 *maxVertices);
/**
 * @brief Returns the number of vertices in a page.
 * @param page Page to inspect.
 */
dcpSize DCP_MeshletClusterPageVertexCount(const DCP_MeshletClusterPage *page);
/**
 * @brief Returns the number of indices in a page.
 * @param page Page to inspect.
 */
dcpSize DCP_MeshletClusterPageIndexCount(const DCP_MeshletClusterPage *page);
/**
 * @brief Copies the localized indices.
 * @param page Page to inspect.
 * @param localIndices Receives the local indices.
 * @param capacity Capacity of the localIndices array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MeshletClusterPageGetLocalIndices(const DCP_MeshletClusterPage *page,
                                                 dcpI32 *localIndices, dcpSize capacity);
/**
 * @brief Copies the decoded local vertex positions.
 * @param page Page to inspect.
 * @param positions Receives the local positions.
 * @param capacity Capacity of the positions array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MeshletClusterPageGetLocalPositions(const DCP_MeshletClusterPage *page,
                                                   float *positions, dcpSize capacity);
/**
 * @brief Copies the predictor assignments.
 * @param page Page to inspect.
 * @param predictors Receives the predictor entries.
 * @param capacity Capacity of the predictors array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MeshletClusterPageGetPredictors(const DCP_MeshletClusterPage *page,
                                               dcpI32 *predictors, dcpSize capacity);
/**
 * @brief Returns the position of one local vertex.
 * @param page Page to inspect.
 * @param localIndex Local vertex index.
 * @param position Receives the three position components.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_MeshletClusterPageGetPosition(const DCP_MeshletClusterPage *page, dcpSize localIndex,
                                             float position[3]);

DCP_END_EXTERN_C

#endif
