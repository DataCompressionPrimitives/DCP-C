/*!
 * @file dcp/sym/symmult.h
 * @brief Symbol multiset operations.
 * @ingroup dcp_sym
 */

#ifndef DCP_SYM_SYMMULT_H
#define DCP_SYM_SYMMULT_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "symbol.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque interning container mapping keys to symbols.
 */
typedef struct DCP_SymbolMultiton DCP_SymbolMultiton;

/**
 * @brief Callback creating a symbol for a key.
 */
typedef DCP_Status (*DCP_SymbolMultitonCreatorFn)(void *userData, dcpI32 key, DCP_Symbol **symbol);
/**
 * @brief Callback releasing a created symbol.
 */
typedef void (*DCP_SymbolMultitonReleaserFn)(void *userData, DCP_Symbol *symbol);

/**
 * @brief Creates a symbol multiton with default symbol storage.
 * @param out Receives the new multiton.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolMultitonCreate(DCP_SymbolMultiton **out,
                                            const DCP_Allocator *allocator);
/**
 * @brief Creates a symbol multiton with custom creator and releaser callbacks.
 * @param out Receives the new multiton.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param creator Callback creating symbols for keys.
 * @param releaser Callback releasing created symbols.
 * @param userData Context passed to callbacks.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolMultitonCreateWithCreator(DCP_SymbolMultiton **out,
                                                       const DCP_Allocator *allocator,
                                                       DCP_SymbolMultitonCreatorFn creator,
                                                       DCP_SymbolMultitonReleaserFn releaser,
                                                       void *userData);
/**
 * @brief Destroys a symbol multiton and its symbols.
 * @param multiton Multiton to destroy.
 */
DCP_API void DCP_SymbolMultitonDestroy(DCP_SymbolMultiton *multiton);

/**
 * @brief Returns the canonical symbol for a key, creating it if needed.
 * @param multiton Multiton to use.
 * @param key Key to intern.
 * @param symbol Receives the canonical symbol.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolMultitonIntern(DCP_SymbolMultiton *multiton, dcpI32 key,
                                            DCP_Symbol **symbol);
/**
 * @brief Gets the symbol for a key without creating it.
 * @param multiton Multiton to query.
 * @param key Key to look up.
 * @param symbol Receives the symbol.
 * @param found Receives DCP_TRUE when present.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolMultitonGet(const DCP_SymbolMultiton *multiton, dcpI32 key,
                                         DCP_Symbol **symbol, dcpBool *found);
/**
 * @brief Returns the key associated with a symbol.
 * @param multiton Multiton to query.
 * @param symbol Symbol to inspect.
 * @param key Receives the associated key.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolMultitonKeyOf(const DCP_SymbolMultiton *multiton,
                                           const DCP_Symbol *symbol, dcpI32 *key);
/**
 * @brief Checks whether a symbol belongs to a multiton.
 * @param multiton Multiton to query.
 * @param symbol Symbol to test.
 * @param contains Receives DCP_TRUE when present.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolMultitonContains(const DCP_SymbolMultiton *multiton,
                                              const DCP_Symbol *symbol, dcpBool *contains);
/**
 * @brief Checks whether a key is present in a multiton.
 * @param multiton Multiton to query.
 * @param key Key to test.
 * @param contains Receives DCP_TRUE when present.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolMultitonContainsKey(const DCP_SymbolMultiton *multiton, dcpI32 key,
                                                 dcpBool *contains);
/**
 * @brief Returns the number of symbols in a multiton.
 * @param multiton Multiton to inspect.
 * @param size Receives the symbol count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolMultitonSize(const DCP_SymbolMultiton *multiton, dcpSize *size);
/**
 * @brief Returns the symbol at a zero-based ordinal.
 * @param multiton Multiton to query.
 * @param ordinal Zero-based symbol ordinal.
 * @param symbol Receives the symbol.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolMultitonSymbolAt(const DCP_SymbolMultiton *multiton, dcpSize ordinal,
                                              DCP_Symbol **symbol);

DCP_END_EXTERN_C

#endif
