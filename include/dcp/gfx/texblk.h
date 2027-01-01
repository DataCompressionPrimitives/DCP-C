/*!
 * @file dcp/gfx/texblk.h
 * @brief Texture block compression helpers.
 * @ingroup dcp_gfx
 */

#ifndef DCP_GFX_TEXBLK_H
#define DCP_GFX_TEXBLK_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Texture block transcoding formats.
 */
typedef enum DCP_TextureBlockFormat
{
    DCP_TEXTURE_BLOCK_BC7 = 1,
    DCP_TEXTURE_BLOCK_ASTC = 2,
    DCP_TEXTURE_BLOCK_ETC2 = 3
} DCP_TextureBlockFormat;

/**
 * @brief Opaque texture block with endpoints and selectors.
 */
typedef struct DCP_TextureBlock DCP_TextureBlock;

/*!
 * Intermediate block-texture endpoint/selector representation.  Stores two
 * 16-bit RGB565 endpoints and sixteen 2-bit selectors.  Transcode emits a
 * 9-byte payload: format tag (1=BC7, 2=ASTC, 3=ETC2), big-endian endpoint0,
 * big-endian endpoint1, then the 16 selectors packed little-index-first into
 * a big-endian 32-bit word.  FromTranscoded validates length 9 and tag 1..3.
 */
/**
 * @brief Creates a texture block with endpoints and selectors.
 * @param endpoint0 First RGB565 endpoint.
 * @param endpoint1 Second RGB565 endpoint.
 * @param selectors Array of selector values.
 * @param selectorCount Number of selectors.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param out Receives the new block.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TextureBlockCreate(dcpU32 endpoint0, dcpU32 endpoint1, const dcpU8 *selectors,
                                  dcpSize selectorCount, const DCP_Allocator *allocator,
                                  DCP_TextureBlock **out);
/**
 * @brief Destroys a texture block.
 * @param block Block to destroy.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TextureBlockDestroy(DCP_TextureBlock *block);
/**
 * @brief Returns the first block endpoint.
 * @param block Block to inspect.
 * @param endpoint0 Receives the first endpoint.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TextureBlockEndpoint0(const DCP_TextureBlock *block, dcpU32 *endpoint0);
/**
 * @brief Returns the second block endpoint.
 * @param block Block to inspect.
 * @param endpoint1 Receives the second endpoint.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TextureBlockEndpoint1(const DCP_TextureBlock *block, dcpU32 *endpoint1);
/**
 * @brief Copies the block selectors.
 * @param block Block to inspect.
 * @param selectors Receives the selectors.
 * @param capacity Capacity of the selectors array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TextureBlockGetSelectors(const DCP_TextureBlock *block, dcpU8 *selectors,
                                        dcpSize capacity);
/**
 * @brief Transcodes a texture block into a 9-byte payload.
 * @param block Block to transcode.
 * @param format Target block format.
 * @param payload Receives the 9-byte payload.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TextureBlockTranscode(const DCP_TextureBlock *block, DCP_TextureBlockFormat format,
                                     dcpU8 payload[9]);
/**
 * @brief Creates a texture block from a transcoded payload.
 * @param payload 9-byte transcoded payload.
 * @param payloadLength Length of the payload.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param out Receives the new block.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TextureBlockFromTranscoded(const dcpU8 *payload, dcpSize payloadLength,
                                          const DCP_Allocator *allocator, DCP_TextureBlock **out);

DCP_END_EXTERN_C

#endif
