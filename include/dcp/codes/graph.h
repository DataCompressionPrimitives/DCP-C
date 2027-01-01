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

typedef struct DCP_GraphNode
{
    const char *id;
    DCP_Transform transform;
} DCP_GraphNode;

typedef struct DCP_TransformGraphCodec DCP_TransformGraphCodec;

DCP_Status DCP_TransformGraphCodecCreate(DCP_TransformGraphCodec **out, const DCP_Codec *terminal,
                                         const DCP_GraphNode *nodes, dcpSize nodeCount,
                                         const DCP_Allocator *allocator);
void DCP_TransformGraphCodecDestroy(DCP_TransformGraphCodec *codec);
DCP_Status DCP_TransformGraphCodecNodeCount(const DCP_TransformGraphCodec *codec, dcpSize *count);
DCP_Status DCP_TransformGraphCodecEncode(DCP_TransformGraphCodec *codec, DCP_BitOutput *output,
                                         DCP_BitInput *input, const void *hint);
DCP_Status DCP_TransformGraphCodecDecode(DCP_TransformGraphCodec *codec, DCP_BitInput *input,
                                         DCP_BitOutput *output, const void *hint);

DCP_END_EXTERN_C

#endif
