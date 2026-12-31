#ifndef DCP_INTERNAL_PREFIX_H
#define DCP_INTERNAL_PREFIX_H

#include "dcp/types.h"
#include "dcp/status.h"
#include "dcp/io/bitin.h"
#include "dcp/io/bitout.h"

#define DCP_PREFIX_MAX_NODES 512
#define DCP_PREFIX_MAX_DEPTH 256

typedef struct DCP_PrefixNode
{
    dcpI32 left;
    dcpI32 right;
    dcpI32 symbol;
    dcpI32 minSymbol;
    dcpI32 parent;
    dcpU8 parentBit;
    dcpU64 weight;
} DCP_PrefixNode;

DCP_Status dcpPrefixEncode(DCP_BitOutput *output, const dcpU8 *bytes, dcpSize length,
                           const DCP_PrefixNode *nodes, dcpU32 nodeCount, dcpI32 root);
DCP_Status dcpPrefixDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length);

#endif
