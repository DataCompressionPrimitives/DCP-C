/*!
 * @file dcp/codes/prefix.h
 * @brief Shared binary prefix-tree payload encoding and decoding helpers.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_PREFIX_H
#define DCP_CODES_PREFIX_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Maximum number of nodes in a prefix code tree.
 */
#define DCP_PREFIX_CODE_MAX_NODES 512u
/**
 * @brief Maximum depth of a prefix code tree.
 */
#define DCP_PREFIX_CODE_MAX_DEPTH 256u

/**
 * @brief Node of a binary prefix code tree.
 */
typedef struct DCP_PrefixCodeNode
{
    dcpI32 left;
    dcpI32 right;
    dcpI32 symbol;
    dcpI32 minSymbol;
    dcpI32 parent;
    dcpU8 parentBit;
    dcpU64 weight;
} DCP_PrefixCodeNode;

/**
 * @brief Returns whether a prefix-tree node is a leaf.
 * @param node Node to inspect.
 */
dcpBool DCP_PrefixNodeIsLeaf(const DCP_PrefixCodeNode *node);
/**
 * @brief Appends a leaf node to a prefix-tree node array.
 * @param nodes Node array to append to.
 * @param capacity Capacity of the node array.
 * @param nodeCount Number of nodes in use; incremented on success.
 * @param symbol Symbol stored in the leaf.
 * @param weight Leaf frequency weight.
 * @param outIndex Receives the new node index.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PrefixNodeLeaf(DCP_PrefixCodeNode *nodes, dcpU32 capacity, dcpU32 *nodeCount,
                              dcpI32 symbol, dcpU64 weight, dcpI32 *outIndex);
/**
 * @brief Appends an internal node to a prefix-tree node array.
 * @param nodes Node array to append to.
 * @param capacity Capacity of the node array.
 * @param nodeCount Number of nodes in use; incremented on success.
 * @param left Left child index.
 * @param right Right child index.
 * @param outIndex Receives the new node index.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PrefixNodeInternal(DCP_PrefixCodeNode *nodes, dcpU32 capacity, dcpU32 *nodeCount,
                                  dcpI32 left, dcpI32 right, dcpI32 *outIndex);
/**
 * @brief Writes a prefix tree to a bit output.
 * @param output Destination bit output.
 * @param nodes Prefix tree node array.
 * @param nodeCount Number of nodes.
 * @param root Root node index.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PrefixWriteTree(DCP_BitOutput *output, const DCP_PrefixCodeNode *nodes,
                               dcpU32 nodeCount, dcpI32 root);
/**
 * @brief Reads a prefix tree from a bit input.
 * @param input Source bit input.
 * @param nodes Node array to fill.
 * @param capacity Capacity of the node array.
 * @param nodeCount Receives the number of nodes read.
 * @param root Receives the root node index.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PrefixReadTree(DCP_BitInput *input, DCP_PrefixCodeNode *nodes, dcpU32 capacity,
                              dcpU32 *nodeCount, dcpI32 *root);
/**
 * @brief Encodes bytes with a prefix tree.
 * @param output Destination bit output.
 * @param bytes Input bytes to encode.
 * @param length Number of input bytes.
 * @param nodes Prefix tree node array.
 * @param nodeCount Number of nodes.
 * @param root Root node index.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PrefixEncodePayload(DCP_BitOutput *output, const dcpU8 *bytes, dcpSize length,
                                   const DCP_PrefixCodeNode *nodes, dcpU32 nodeCount,
                                   dcpI32 root);
/**
 * @brief Decodes bytes using a prefix-tree header in the input.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param length Number of bytes to decode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_PrefixDecodePayload(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length);

DCP_END_EXTERN_C

#endif
