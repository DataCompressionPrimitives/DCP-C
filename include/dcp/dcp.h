/*!
 * @file dcp/dcp.h
 * @brief Umbrella public header including all DCP-C families and version macros.
 * @ingroup dcp_core
 */

/*!
 * @defgroup dcp_core Core types, status and allocation
 * @brief Portable types, status codes and allocator hooks.
 */

/*!
 * @defgroup dcp_bit Bit values and buffers
 * @brief Single-bit values and fixed-width bit buffers.
 */

/*!
 * @defgroup dcp_io Bit input, output and metrics
 * @brief Streaming bit I/O objects, byte arrays, callbacks and counters.
 */

/*!
 * @defgroup dcp_util Utility primitives
 * @brief Bit utilities, ZigZag, entropy, CRC and SHA helpers.
 */

/*!
 * @defgroup dcp_entropy Entropy models
 * @brief Adaptive frequency, ANS frequency and arithmetic coding engines.
 */

/*!
 * @defgroup dcp_prim Integer and numeric primitives
 * @brief Fixed-width, variable-length, big integer and decimal primitives.
 */

/*!
 * @defgroup dcp_codes Compression codecs
 * @brief Entropy, dictionary, transform and statistical codecs.
 */

/*!
 * @defgroup dcp_cont Container primitives
 * @brief Arrays, sparse arrays and generic value operations.
 */

/*!
 * @defgroup dcp_sym Symbol primitives
 * @brief Symbols, tables, tries and symbol sequences.
 */

/*!
 * @defgroup dcp_obj Object serialization
 * @brief Map, object and text serialization primitives.
 */

/*!
 * @defgroup dcp_sig Signal transforms
 * @brief FFT, DCT, DWT, MDCT and Hadamard transforms.
 */

/*!
 * @defgroup dcp_succ Successor and query structures
 * @brief Rank/select, wavelet trees and compressed queries.
 */

/*!
 * @defgroup dcp_spec Specialized codec primitives
 * @brief Video, color, chunking and waveform primitives.
 */

/*!
 * @defgroup dcp_loss Lossy and sketch primitives
 * @brief Quantization, sketches, sampling and lossy coding helpers.
 */

/*!
 * @defgroup dcp_gfx Graphics primitives
 * @brief Mesh, splat, texture, geometry and animation primitives.
 */

/*!
 * @defgroup dcp_media Media primitives
 * @brief Audio, radio, latent model and media coding primitives.
 */

/*!
 * @defgroup dcp_iter Iterator primitives
 * @brief Interleaved, Slurm and ZigZag sequence iterators.
 */

#ifndef DCP_H
#define DCP_H

#include "types.h"
#include "status.h"
#include "alloc.h"
#include "io/bitin.h"
#include "io/bitout.h"
#include "io/bytearr.h"
#include "io/stream.h"
#include "io/metrics.h"
#include "util/bitutil.h"
#include "util/zigzag.h"
#include "prim/boolean.h"
#include "prim/unsigned.h"
#include "prim/integer.h"
#include "prim/unary.h"
#include "prim/elias/gamma.h"
#include "prim/elias/delta.h"
#include "prim/elias/omega.h"
#include "prim/golomb.h"
#include "prim/gamma.h"
#include "prim/rice.h"
#include "prim/exp.h"
#include "prim/adaptive.h"
#include "prim/varint.h"
#include "prim/fib.h"
#include "prim/evenrode.h"
#include "prim/leven.h"
#include "prim/comma.h"
#include "prim/taboo.h"
#include "prim/escape.h"
#include "prim/startstp.h"
#include "prim/boldi.h"
#include "codes/rle.h"
#include "codes/mtf.h"
#include "codes/sdelta.h"
#include "codes/delta.h"
#include "prim/biguint.h"
#include "prim/bigint.h"
#include "prim/bigdec.h"
#include "prim/decimal.h"
#include "cont/vops.h"
#include "cont/array.h"
#include "cont/iarray.h"
#include "cont/sarray.h"
#include "codes/huffman.h"
#include "codes/shanfan.h"
#include "codes/canon.h"
#include "codes/tunstall.h"
#include "codes/bwt.h"
#include "codes/lz.h"
#include "codes/lzw.h"
#include "codes/bpe.h"
#include "codes/xform.h"
#include "codes/chain.h"
#include "codes/graph.h"
#include "codes/for.h"
#include "codes/bss.h"
#include "codes/alp.h"
#include "codes/fsst.h"
#include "codes/roaring.h"
#include "util/crc.h"
#include "util/sha.h"
#include "util/entropy.h"
#include "util/mtfutil.h"
#include "bit/bit.h"
#include "bit/bitbuf.h"
#include "entropy/afmodel.h"
#include "entropy/ansfreq.h"
#include "entropy/aritheng.h"
#include "codes/arith.h"
#include "codes/range.h"
#include "codes/ans.h"
#include "codes/ians.h"
#include "codes/tans.h"
#include "codes/ahuff.h"
#include "codes/dict.h"
#include "codes/snappy.h"
#include "codes/zstd.h"
#include "codes/brotli.h"
#include "codes/dcb.h"
#include "codes/dcz.h"
#include "sym/symbol.h"
#include "sym/symtab.h"
#include "sym/symmult.h"
#include "sym/symiter.h"
#include "sym/symseq.h"
#include "sym/trie.h"
#include "sym/strie.h"
#include "obj/map.h"
#include "obj/obj.h"
#include "obj/text.h"
#include "sig/fft.h"
#include "sig/dct.h"
#include "sig/dwt.h"
#include "sig/mdct.h"
#include "sig/hadam.h"
#include "succ/rsel.h"
#include "succ/wave.h"
#include "succ/cquery.h"
#include "codes/ppm.h"
#include "codes/ngram.h"
#include "codes/acb.h"
#include "codes/cabac.h"
#include "codes/dmc.h"
#include "codes/ctw.h"
#include "codes/morse.h"
#include "codes/varicod.h"
#include "codes/smaz.h"
#include "codes/varname.h"
#include "codes/prefix.h"
#include "codes/match.h"
#include "codes/dictsup.h"
#include "codes/token.h"
#include "spec/bgfind.h"
#include "spec/cdchunk.h"
#include "spec/colorfmt.h"
#include "spec/evquad.h"
#include "spec/keydec.h"
#include "spec/percwgt.h"
#include "spec/predflt.h"
#include "spec/rollhash.h"
#include "spec/shpbin.h"
#include "spec/symplec.h"
#include "spec/tscodec.h"
#include "spec/wavegen.h"
#include "iter/interlv.h"
#include "iter/slurm.h"
#include "iter/zziter.h"
#include "loss/banding.h"
#include "loss/bloomq.h"
#include "loss/cluster.h"
#include "loss/diffx.h"
#include "loss/dimsamp.h"
#include "loss/dynrange.h"
#include "loss/eigsamp.h"
#include "loss/exprng.h"
#include "loss/fractal.h"
#include "loss/groupq.h"
#include "loss/hll.h"
#include "loss/jlsketch.h"
#include "loss/kvdelta.h"
#include "loss/matryq.h"
#include "loss/orthblk.h"
#include "loss/periodw.h"
#include "loss/polyq.h"
#include "loss/regress.h"
#include "loss/scalarq.h"
#include "loss/topkdel.h"
#include "loss/ttpack.h"
#include "loss/vecq.h"
#include "gfx/bshape.h"
#include "gfx/gslod.h"
#include "gfx/meshpage.h"
#include "gfx/mmindex.h"
#include "gfx/morton3d.h"
#include "gfx/octnorm.h"
#include "gfx/octxform.h"
#include "gfx/psd.h"
#include "gfx/qspline.h"
#include "gfx/shprobe.h"
#include "gfx/splatt.h"
#include "gfx/stquat.h"
#include "gfx/stqxform.h"
#include "gfx/texblk.h"
#include "gfx/vtexmip.h"
#include "gfx/xordelta.h"
#include "media/media.h"
#include "spec/quad.h"
#include "spec/intra.h"
#include "spec/motion.h"
#include "spec/loopfil.h"

/**
 * @brief Major version number.
 */
#define DCP_VERSION_MAJOR 0
/**
 * @brief Minor version number.
 */
#define DCP_VERSION_MINOR 9
/**
 * @brief Patch version number.
 */
#define DCP_VERSION_PATCH 0
/**
 * @brief Version string constant.
 */
#define DCP_VERSION_STRING "0.9.0"

DCP_BEGIN_EXTERN_C

/**
 * @brief Returns the DCP-C version string.
 * @return Pointer to the static version string.
 */
DCP_API const char *DCP_VersionString(void);

DCP_END_EXTERN_C

#endif
