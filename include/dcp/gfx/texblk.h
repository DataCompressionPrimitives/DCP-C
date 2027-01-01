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

typedef enum DCP_TextureBlockFormat
{
    DCP_TEXTURE_BLOCK_BC7 = 1,
    DCP_TEXTURE_BLOCK_ASTC = 2,
    DCP_TEXTURE_BLOCK_ETC2 = 3
} DCP_TextureBlockFormat;

typedef struct DCP_TextureBlock DCP_TextureBlock;

/*!
 * Intermediate block-texture endpoint/selector representation.  Stores two
 * 16-bit RGB565 endpoints and sixteen 2-bit selectors.  Transcode emits a
 * 9-byte payload: format tag (1=BC7, 2=ASTC, 3=ETC2), big-endian endpoint0,
 * big-endian endpoint1, then the 16 selectors packed little-index-first into
 * a big-endian 32-bit word.  FromTranscoded validates length 9 and tag 1..3.
 */
DCP_Status DCP_TextureBlockCreate(dcpU32 endpoint0, dcpU32 endpoint1, const dcpU8 *selectors,
                                  dcpSize selectorCount, const DCP_Allocator *allocator,
                                  DCP_TextureBlock **out);
DCP_Status DCP_TextureBlockDestroy(DCP_TextureBlock *block);
DCP_Status DCP_TextureBlockEndpoint0(const DCP_TextureBlock *block, dcpU32 *endpoint0);
DCP_Status DCP_TextureBlockEndpoint1(const DCP_TextureBlock *block, dcpU32 *endpoint1);
DCP_Status DCP_TextureBlockGetSelectors(const DCP_TextureBlock *block, dcpU8 *selectors,
                                        dcpSize capacity);
DCP_Status DCP_TextureBlockTranscode(const DCP_TextureBlock *block, DCP_TextureBlockFormat format,
                                     dcpU8 payload[9]);
DCP_Status DCP_TextureBlockFromTranscoded(const dcpU8 *payload, dcpSize payloadLength,
                                          const DCP_Allocator *allocator, DCP_TextureBlock **out);

DCP_END_EXTERN_C

#endif
