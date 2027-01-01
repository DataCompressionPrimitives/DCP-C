/*!
 * @file dcp/codes/graph.h
 * @brief Graph-structured codec helpers.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_GRAPH_H
#define DCP_CODES_GRAPH_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"
#include "xform.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Named transform node in a transform graph codec.
 */
typedef struct DCP_GraphNode
{
    const char *id;
    DCP_Transform transform;
} DCP_GraphNode;

/**
 * @brief Opaque transform graph codec.
 */
typedef struct DCP_TransformGraphCodec DCP_TransformGraphCodec;

/**
 * @brief Creates a codec from a graph of named transforms and a terminal codec.
 * @param out Receives the new codec.
 * @param terminal Terminal codec.
 * @param nodes Array of transform graph nodes.
 * @param nodeCount Number of nodes.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TransformGraphCodecCreate(DCP_TransformGraphCodec **out, const DCP_Codec *terminal,
                                         const DCP_GraphNode *nodes, dcpSize nodeCount,
                                         const DCP_Allocator *allocator);
/**
 * @brief Destroys a transform graph codec.
 * @param codec Codec to destroy.
 */
void DCP_TransformGraphCodecDestroy(DCP_TransformGraphCodec *codec);
/**
 * @brief Returns the number of nodes in a transform graph codec.
 * @param codec Codec to inspect.
 * @param count Receives the node count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TransformGraphCodecNodeCount(const DCP_TransformGraphCodec *codec, dcpSize *count);
/**
 * @brief Encodes input through a transform graph codec.
 * @param codec Codec to use.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param hint Optional codec hint; may be NULL.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TransformGraphCodecEncode(DCP_TransformGraphCodec *codec, DCP_BitOutput *output,
                                         DCP_BitInput *input, const void *hint);
/**
 * @brief Decodes input through a transform graph codec.
 * @param codec Codec to use.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param hint Optional codec hint; may be NULL.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TransformGraphCodecDecode(DCP_TransformGraphCodec *codec, DCP_BitInput *input,
                                         DCP_BitOutput *output, const void *hint);

DCP_END_EXTERN_C

#endif
