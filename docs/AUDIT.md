# DCP-C Documentation and API Consistency Audit

Scope: `include/dcp/**`, `Doxyfile`, `README.md`, `DEVELOP.md`, `IMPLEMENTATIONS.md`,
`docs/`, and documentation from DCP-Site and the sibling DCP ports. This audit covers
documentation and API consistency only; no public signatures or behavior were changed.

## Public header inventory

There are 176 public headers under `include/dcp/`, organized into 17 Doxygen groups.
The headers declare approximately 872 public functions/macros with call syntax and 92
public `typedef struct`/`typedef enum` types (counts exclude function-pointer typedefs).

| Family | Directory | Headers | Public functions | Public types | Representative headers |
|---|---|---:|---:|---:|---|
| Core | `include/dcp/` | 4 | 13 | 2 | `dcp.h`, `types.h`, `status.h`, `alloc.h` |
| Bit values | `include/dcp/bit/` | 2 | 16 | 2 | `bit.h`, `bitbuf.h` |
| Bit I/O | `include/dcp/io/` | 5 | 21 | 3 | `bitin.h`, `bitout.h`, `stream.h` |
| Utilities | `include/dcp/util/` | 5 | 27 | 1 | `bitutil.h`, `crc.h`, `sha.h` |
| Entropy models | `include/dcp/entropy/` | 3 | 17 | 3 | `afmodel.h`, `ansfreq.h`, `aritheng.h` |
| Integer primitives | `include/dcp/prim/` | 25 | 115 | 7 | `elias/gamma.h`, `varint.h`, `decimal.h` |
| Codecs | `include/dcp/codes/` | 39 | 140 | 11 | `huffman.h`, `ans.h`, `lz.h`, `zstd.h` |
| Containers | `include/dcp/cont/` | 4 | 29 | 4 | `array.h`, `iarray.h`, `sarray.h` |
| Symbols | `include/dcp/sym/` | 7 | 58 | 7 | `symbol.h`, `symtab.h`, `trie.h` |
| Objects | `include/dcp/obj/` | 3 | 14 | 5 | `map.h`, `obj.h`, `text.h` |
| Transforms | `include/dcp/sig/` | 5 | 23 | 0 | `fft.h`, `dct.h`, `dwt.h` |
| Successor/query | `include/dcp/succ/` | 3 | 32 | 2 | `rsel.h`, `wave.h`, `cquery.h` |
| Specialized | `include/dcp/spec/` | 16 | 71 | 7 | `quad.h`, `intra.h`, `motion.h` |
| Lossy/sketches | `include/dcp/loss/` | 22 | 121 | 11 | `scalarq.h`, `vecq.h`, `groupq.h` |
| Graphics | `include/dcp/gfx/` | 16 | 73 | 8 | `bshape.h`, `gslod.h`, `texblk.h` |
| Media | `include/dcp/media/` | 14 | 88 | 15 | `facrvq.h`, `ft8ldpc.h`, `lattmp.h` |
| Iterators | `include/dcp/iter/` | 3 | 14 | 4 | `interlv.h`, `slurm.h`, `zziter.h` |
| **Total** | | **176** | **872** | **92** | |

Every public header now has a consistent Doxygen file block with `@file`, `@brief`, and
`@ingroup`. The 17 groups (`dcp_core`, `dcp_bit`, `dcp_io`, `dcp_util`, `dcp_entropy`,
`dcp_prim`, `dcp_codes`, `dcp_cont`, `dcp_sym`, `dcp_obj`, `dcp_sig`, `dcp_succ`,
`dcp_spec`, `dcp_loss`, `dcp_gfx`, `dcp_media`, `dcp_iter`) are declared in `dcp.h`.
All added header comments are ASCII and C89/C++ compatible (`/*! ... */` only).

## Doxygen coverage status

- Tool: Doxygen 1.17.0, command `doxygen Doxyfile`.
- Result: exit code 0, zero warnings, zero errors.
- Output: `docs/html/index.html` exists; group pages such as
  `docs/html/group__dcp__codes.html`, `group__dcp__loss.html`, and
  `group__dcp__media.html` exist; representative file pages such as `ans_8h.html`,
  `scalarq_8h.html`, and `bshape_8h.html` exist.
- File/group coverage: 176 of 176 headers have `@file` and `@ingroup`; 17 of 17
  groups are defined and populated.
- Existing descriptive block comments were promoted to Doxygen blocks in 28 headers:
  all 5 `sig/` headers, all 16 `gfx/` headers, all 3 `succ/` headers, and 4 `media/`
  headers. These remain module-level descriptions, not per-declaration docs.

## Remaining missing API docs

File-level and module-group documentation is complete, but declaration-level API
documentation is still sparse:

1. 148 of 176 headers have no declaration-level Doxygen comments beyond the new file
   comment. Only 28 headers retain descriptive module prose blocks (29 blocks total).
2. The roughly 872 public function declarations do not have per-function `@param`,
   `@return`, ownership, allocation, error-status, or edge-case documentation.
   This is most visible in `codes/`, `prim/`, `loss/`, `spec/`, `sym/`, `cont/`,
   `media/`, and `gfx/`.
3. Public structs and enums (about 92 types) lack field-level and enumerator-level
   comments, including structures in `gfx/`, `media/`, `spec/`, `obj/`, and `prim/`.
4. `Doxyfile` sets `WARN_IF_UNDOCUMENTED = NO`, so missing member documentation is
   silent. Enabling it would produce a large volume of warnings until the items above
   are documented.
5. Recommended next pass: document parameter ownership and `DCP_Status` error codes
   per public function, then add field comments to public structs/enums, starting with
   the newer `codes/`, `loss/`, `spec/`, `gfx/`, and `media/` headers.

## Cross-port documentation and API consistency findings

1. **DCP-C is missing from DCP-Site implementation lists.**
   `DCP-Site/LANGUAGES.md`, `DCP-Site/README.md`, `DCP-Site/INDEX.md`, and the header of
   `DCP-Site/IMPLEMENTATIONS.md` list Java, Rust, Python, Ruby, Go, JavaScript/TypeScript,
   and C#, but not C. DCP-C's README already points at a DCP-C GitHub Pages site, so the
   site catalogue and links are incomplete for the C port.

2. **DCP-C README implementation status is stale.**
   `README.md` says "Remaining families are being ported incrementally" while
   `IMPLEMENTATIONS.md` marks every family Done, including specialized, graphics,
   video, audio, radio, lossy, and latent/tensor families. `README.md` also duplicates
   the heading text `## Build and test## Build and test`.

3. **DEVELOP.md documents header paths that do not exist.**
   `DEVELOP.md` examples use `dcp/codes/golomb/delta.h`, `dcp/codes/statistical/huffman.h`,
   and `dcp/util/bit_util.h`, and its tree lists `codes/golomb/`, `codes/statistical/`,
   `codes/dictionary/`, and `util/bit_util.h`. The actual public tree is flatter:
   `dcp/codes/delta.h`, `dcp/codes/huffman.h`, `dcp/util/bitutil.h`, and
   `dcp/prim/elias/gamma.h`. This also contradicts DEVELOP.md's own rule that public
   headers mirror nested Java/Rust family directories.

4. **BWT status disagrees with the shared catalogue.**
   `DCP-C/IMPLEMENTATIONS.md` marks "BWT" Done, while `DCP-Site/IMPLEMENTATIONS.md`
   marks "BWT and SerDe (Regular, SuffixTree)" Partial because suffix-tree construction
   and index serialization are missing. DCP-C should say Partial/subset or document the
   narrower scope.

5. **Snappy, Zstandard, and Brotli scope wording is inconsistent.**
   DCP-C headers and README describe Snappy-compatible, Zstandard-style subset, and
   Brotli-style LZ77 subsets, and `DCP-C/IMPLEMENTATIONS.md` marks them Done, while
   `DCP-Site/IMPLEMENTATIONS.md` marks Snappy, Zstandard, and Brotli rows Partial and
   lists framed formats, checksums, dictionaries, and full static dictionaries as
   backlog. Align status labels and scope notes across repositories.

6. **Reference codecs present in the catalogue are absent from DCP-C.**
   `DCP-Site/IMPLEMENTATIONS.md` lists SmazCodec, VaricodeCodec, MorseCodec, and
   VariableNameCodec as Reference primitives, but DCP-C has no corresponding headers or
   implementations and its `IMPLEMENTATIONS.md` does not identify them as gaps.

7. **Overbroad "Done" summary for domain families.**
   `DCP-C/IMPLEMENTATIONS.md` marks all specialized/graphics/video/audio/radio/lossy/
   latent families Done, whereas `DCP-Site/IMPLEMENTATIONS.md` keeps several domain
   rows Partial or Planned (for example radio error correction beyond FT8/LDPC/XOR
   fountain, image/audio/video format completeness, and entropy containers such as
   DEFLATE, LZ4, Parquet-style packing). The C status table should distinguish
   implemented primitives from the remaining format-level backlog.

8. **Version references are internally consistent.**
   `Doxyfile` (`PROJECT_NUMBER = 0.7.0`), `CMakeLists.txt`, `include/dcp/dcp.h`, and
   release examples in `README.md` all agree on 0.7.0. No version mismatch was found.

9. **Generated docs and source docs coexist without a single source of truth.**
   `docs/html/` is checked in, `docs/site/` contains separate pages, and Doxygen reads
   only root Markdown files. Root `README.md`, `DEVELOP.md`, and `IMPLEMENTATIONS.md`
   therefore need to stay aligned manually; the path and status drift above shows this
   has not been enforced. A documentation check in CI (or generating site/API pages
   from the same sources) would prevent recurrence.
