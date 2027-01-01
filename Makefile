PREFIX ?= /usr/local
DESTDIR ?=
CC ?= cc
AR ?= ar
RANLIB ?= ranlib
CFLAGS ?= -O2 -std=c89 -pedantic -Wall -Wextra
CPPFLAGS ?= -Iinclude -Isrc
BUILD_DIR ?= build-make

LIB_SOURCES = \
	src/status.c \
	src/alloc.c \
	src/version.c \
	src/io/bytearr.c \
	src/io/stream.c \
	src/io/bitin.c \
	src/io/bitout.c \
	src/io/metrics.c \
	src/util/intutil.c \
	src/prim/boolean.c \
	src/prim/unsigned.c \
	src/prim/integer.c \
	src/prim/unary.c \
	src/prim/elias/gamma.c \
	src/prim/elias/delta.c \
	src/prim/elias/omega.c \
	src/prim/golomb.c \
	src/prim/ggolomb.c \
	src/prim/rice.c \
	src/prim/exp.c \
	src/prim/adaptive.c \
	src/prim/varint.c \
	src/prim/fib.c \
	src/prim/evenrode.c \
	src/prim/leven.c \
	src/prim/comma.c \
	src/prim/taboo.c \
	src/prim/escape.c \
	src/prim/startstp.c \
	src/prim/boldi.c \
	src/codes/rle.c \
	src/codes/mtf.c \
	src/codes/sdelta.c \
	src/codes/delta.c \
	src/prim/biguint.c \
	src/prim/bigint.c \
	src/prim/bigdec.c \
	src/prim/decimal.c \
	src/codes/huffman.c \
	src/codes/shanfan.c \
	src/codes/canon.c \
	src/codes/tunstall.c \
	src/codes/bwt.c \
	src/codes/lz.c \
	src/codes/lzw.c \
	src/codes/bpe.c \
	src/cont/vops.c \
	src/cont/array.c \
	src/cont/iarray.c \
	src/cont/sarray.c \
	src/codes/xform.c \
	src/codes/chain.c \
	src/codes/graph.c \
	src/codes/for.c \
	src/codes/bss.c \
	src/codes/alp.c \
	src/codes/fsst.c \
	src/codes/roaring.c \
	src/util/crc.c \
	src/util/sha.c \
	src/codes/arith.c \
	src/codes/range.c \
	src/codes/ans.c \
	src/codes/ians.c \
	src/codes/tans.c \
	src/codes/ahuff.c \
	src/codes/snappy.c \
	src/codes/zstd.c \
	src/codes/brotli.c \
	src/codes/dcb.c \
	src/codes/dcz.c \
	src/codes/dict.c \
	src/sym/symbol.c \
	src/sym/symtab.c \
	src/sym/symmult.c \
	src/sym/symiter.c \
	src/sym/symseq.c \
	src/sym/trie.c \
	src/sym/strie.c \
	src/obj/map.c \
	src/obj/obj.c \
	src/obj/text.c \
	src/sig/dcpmath.c \
	src/sig/fft.c \
	src/sig/dct.c \
	src/sig/dwt.c \
	src/sig/mdct.c \
	src/sig/hadam.c \
	src/succ/rsel.c \
	src/succ/wave.c \
	src/succ/cquery.c \
	src/codes/acb.c \
	src/codes/cabac.c \
	src/codes/ctw.c \
	src/codes/dmc.c \
	src/codes/ngram.c \
	src/codes/ppm.c \
	src/codes/token.c \
	src/spec/bgfind.c \
	src/spec/cdchunk.c \
	src/spec/colorfmt.c \
	src/spec/evquad.c \
	src/spec/keydec.c \
	src/spec/percwgt.c \
	src/spec/predflt.c \
	src/spec/rollhash.c \
	src/spec/shpbin.c \
	src/spec/symplec.c \
	src/spec/tscodec.c \
	src/spec/wavegen.c \
	src/iter/interlv.c \
	src/iter/slurm.c \
	src/iter/zziter.c \
	src/loss/banding.c \
	src/loss/bloomq.c \
	src/loss/cluster.c \
	src/loss/diffx.c \
	src/loss/dimsamp.c \
	src/loss/dynrange.c \
	src/loss/eigsamp.c \
	src/loss/exprng.c \
	src/loss/fractal.c \
	src/loss/groupq.c \
	src/loss/hll.c \
	src/loss/jlsketch.c \
	src/loss/kvdelta.c \
	src/loss/lossutil.c \
	src/loss/matryq.c \
	src/loss/orthblk.c \
	src/loss/periodw.c \
	src/loss/polyq.c \
	src/loss/regress.c \
	src/loss/scalarq.c \
	src/loss/topkdel.c \
	src/loss/ttpack.c \
	src/loss/vecq.c \
	src/gfx/bshape.c \
	src/gfx/gslod.c \
	src/gfx/meshpage.c \
	src/gfx/mmindex.c \
	src/gfx/morton3d.c \
	src/gfx/octnorm.c \
	src/gfx/octxform.c \
	src/gfx/psd.c \
	src/gfx/qspline.c \
	src/gfx/shprobe.c \
	src/gfx/splatt.c \
	src/gfx/stquat.c \
	src/gfx/stqxform.c \
	src/gfx/texblk.c \
	src/gfx/vtexmip.c \
	src/gfx/xordelta.c \
	src/media/aprs91.c \
	src/media/facrvq.c \
	src/media/flmgrn.c \
	src/media/ft8crc.c \
	src/media/ft8ldpc.c \
	src/media/laplent.c \
	src/media/lathyp.c \
	src/media/latmod.c \
	src/media/latres.c \
	src/media/lattmp.c \
	src/media/mathutil.c \
	src/media/semrvq.c \
	src/media/sinvoc.c \
	src/media/xorfnt.c \
	src/spec/quad.c \
	src/spec/intra.c \
	src/spec/motion.c \
	src/spec/loopfil.c \
	src/bit/bit.c \
	src/bit/bitbuf.c \
	src/util/entropy.c \
	src/entropy/afmodel.c \
	src/entropy/ansfreq.c \
	src/entropy/aritheng.c

LIB_OBJECTS = $(LIB_SOURCES:src/%.c=$(BUILD_DIR)/%.o)

.PHONY: all lib test example tools install clean

all: lib

lib: $(BUILD_DIR)/libdcp.a

$(BUILD_DIR)/libdcp.a: $(LIB_OBJECTS)
	$(AR) rcs $@ $^

$(BUILD_DIR)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

test: $(BUILD_DIR)/dcptests
	./$(BUILD_DIR)/dcptests

$(BUILD_DIR)/dcptests: tests/main.c $(BUILD_DIR)/libdcp.a
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/main.c $(BUILD_DIR)/libdcp.a -o $@

example: $(BUILD_DIR)/dcpbasic
	./$(BUILD_DIR)/dcpbasic

tools: $(BUILD_DIR)/covcheck

$(BUILD_DIR)/covcheck: tools/covcheck.c
	$(CC) $(CFLAGS) tools/covcheck.c -o $@

$(BUILD_DIR)/dcpbasic: examples/basic.c $(BUILD_DIR)/libdcp.a
	$(CC) $(CPPFLAGS) $(CFLAGS) examples/basic.c $(BUILD_DIR)/libdcp.a -o $@

install: lib
	install -d $(DESTDIR)$(PREFIX)/include/dcp/io $(DESTDIR)$(PREFIX)/include/dcp/util \
		$(DESTDIR)$(PREFIX)/include/dcp/prim/elias $(DESTDIR)$(PREFIX)/lib
	cp -R include/dcp/. $(DESTDIR)$(PREFIX)/include/dcp/
	install -m 644 $(BUILD_DIR)/libdcp.a $(DESTDIR)$(PREFIX)/lib/libdcp.a

clean:
	rm -rf $(BUILD_DIR)
