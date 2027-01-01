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
DCP_Status DCP_MeshletClusterPageBuild(dcpI32 pageId, dcpI32 maxVertices,
                                       const dcpI32 *globalIndices, dcpSize indexCount,
                                       const float *globalPositions, dcpSize positionValueCount,
                                       const DCP_Allocator *allocator,
                                       DCP_MeshletClusterPage **out);
DCP_Status DCP_MeshletClusterPageDestroy(DCP_MeshletClusterPage *page);
DCP_Status DCP_MeshletClusterPageGetPageId(const DCP_MeshletClusterPage *page, dcpI32 *pageId);
DCP_Status DCP_MeshletClusterPageGetMaxVertices(const DCP_MeshletClusterPage *page,
                                                dcpI32 *maxVertices);
dcpSize DCP_MeshletClusterPageVertexCount(const DCP_MeshletClusterPage *page);
dcpSize DCP_MeshletClusterPageIndexCount(const DCP_MeshletClusterPage *page);
DCP_Status DCP_MeshletClusterPageGetLocalIndices(const DCP_MeshletClusterPage *page,
                                                 dcpI32 *localIndices, dcpSize capacity);
DCP_Status DCP_MeshletClusterPageGetLocalPositions(const DCP_MeshletClusterPage *page,
                                                   float *positions, dcpSize capacity);
DCP_Status DCP_MeshletClusterPageGetPredictors(const DCP_MeshletClusterPage *page,
                                               dcpI32 *predictors, dcpSize capacity);
DCP_Status DCP_MeshletClusterPageGetPosition(const DCP_MeshletClusterPage *page, dcpSize localIndex,
                                             float position[3]);

DCP_END_EXTERN_C

#endif
