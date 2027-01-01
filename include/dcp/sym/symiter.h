/*!
 * @file dcp/sym/symiter.h
 * @brief Symbol iteration helpers.
 * @ingroup dcp_sym
 */

#ifndef DCP_SYM_SYMITER_H
#define DCP_SYM_SYMITER_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "symmult.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque iterator over symbols supplied by keys or callbacks.
 */
typedef struct DCP_SymbolIterator DCP_SymbolIterator;

/**
 * @brief Callback supplying the next symbol key.
 */
typedef DCP_Status (*DCP_SymbolKeySourceFn)(void *userData, dcpI32 *key, dcpBool *hasNext);

/**
 * @brief Creates a symbol iterator over an explicit key array.
 * @param out Receives the new iterator.
 * @param multiton Multiton supplying symbols.
 * @param keys Array of keys to iterate.
 * @param keyCount Number of keys.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolIteratorCreate(DCP_SymbolIterator **out, DCP_SymbolMultiton *multiton,
                                            const dcpI32 *keys, dcpSize keyCount,
                                            const DCP_Allocator *allocator);
/**
 * @brief Creates a symbol iterator driven by a key callback.
 * @param out Receives the new iterator.
 * @param multiton Multiton supplying symbols.
 * @param nextFn Callback supplying the next key.
 * @param userData Context passed to nextFn.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolIteratorCreateCallback(DCP_SymbolIterator **out,
                                                    DCP_SymbolMultiton *multiton,
                                                    DCP_SymbolKeySourceFn nextFn, void *userData,
                                                    const DCP_Allocator *allocator);
/**
 * @brief Destroys a symbol iterator.
 * @param iterator Iterator to destroy.
 */
DCP_API void DCP_SymbolIteratorDestroy(DCP_SymbolIterator *iterator);
/**
 * @brief Checks whether a symbol iterator has another symbol.
 * @param iterator Iterator to query.
 * @param hasNext Receives DCP_TRUE when another symbol exists.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolIteratorHasNext(const DCP_SymbolIterator *iterator, dcpBool *hasNext);
/**
 * @brief Returns the next symbol and advances the iterator.
 * @param iterator Iterator to advance.
 * @param symbol Receives the next symbol.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolIteratorNext(DCP_SymbolIterator *iterator, DCP_Symbol **symbol);

DCP_END_EXTERN_C

#endif
