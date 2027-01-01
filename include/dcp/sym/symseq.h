/*!
 * @file dcp/sym/symseq.h
 * @brief Symbol sequence container.
 * @ingroup dcp_sym
 */

#ifndef DCP_SYM_SYMSEQ_H
#define DCP_SYM_SYMSEQ_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"
#include "symbol.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque sequence of symbols and keys.
 */
typedef struct DCP_SymbolSequence DCP_SymbolSequence;

/**
 * @brief Callback returning the key of a symbol.
 */
typedef DCP_Status (*DCP_SymbolKeyFn)(void *userData, const DCP_Symbol *symbol, dcpI32 *key);

/**
 * @brief Writes a symbol sequence to a bit output.
 * @param output Destination bit output.
 * @param symbols Array of symbols to write.
 * @param symbolCount Number of symbols.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolSequenceWrite(DCP_BitOutput *output, const DCP_Symbol *const *symbols,
                                           dcpSize symbolCount);
/**
 * @brief Writes a symbol sequence using a custom key callback.
 * @param output Destination bit output.
 * @param symbols Array of symbols to write.
 * @param symbolCount Number of symbols.
 * @param keyFn Callback returning each symbol key.
 * @param userData Context passed to keyFn.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolSequenceWriteWithKey(DCP_BitOutput *output,
                                                  const DCP_Symbol *const *symbols,
                                                  dcpSize symbolCount, DCP_SymbolKeyFn keyFn,
                                                  void *userData);
/**
 * @brief Reads a symbol sequence from a bit input.
 * @param out Receives the decoded sequence.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param input Source bit input.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolSequenceRead(DCP_SymbolSequence **out, const DCP_Allocator *allocator,
                                          DCP_BitInput *input);
/**
 * @brief Destroys a symbol sequence.
 * @param sequence Sequence to destroy.
 */
DCP_API void DCP_SymbolSequenceDestroy(DCP_SymbolSequence *sequence);
/**
 * @brief Returns the number of symbols in a sequence.
 * @param sequence Sequence to inspect.
 * @param count Receives the symbol count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolSequenceCount(const DCP_SymbolSequence *sequence, dcpSize *count);
/**
 * @brief Returns the key at a sequence index.
 * @param sequence Sequence to query.
 * @param index Zero-based symbol index.
 * @param key Receives the key.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolSequenceKeyAt(const DCP_SymbolSequence *sequence, dcpSize index,
                                           dcpI32 *key);
/**
 * @brief Returns the symbol at a sequence index.
 * @param sequence Sequence to query.
 * @param index Zero-based symbol index.
 * @param symbol Receives the symbol.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolSequenceSymbolAt(const DCP_SymbolSequence *sequence, dcpSize index,
                                              DCP_Symbol *symbol);

DCP_END_EXTERN_C

#endif
