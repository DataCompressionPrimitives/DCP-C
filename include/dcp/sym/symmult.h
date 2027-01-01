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

typedef struct DCP_SymbolMultiton DCP_SymbolMultiton;

typedef DCP_Status (*DCP_SymbolMultitonCreatorFn)(void *userData, dcpI32 key, DCP_Symbol **symbol);
typedef void (*DCP_SymbolMultitonReleaserFn)(void *userData, DCP_Symbol *symbol);

DCP_API DCP_Status DCP_SymbolMultitonCreate(DCP_SymbolMultiton **out,
                                            const DCP_Allocator *allocator);
DCP_API DCP_Status DCP_SymbolMultitonCreateWithCreator(DCP_SymbolMultiton **out,
                                                       const DCP_Allocator *allocator,
                                                       DCP_SymbolMultitonCreatorFn creator,
                                                       DCP_SymbolMultitonReleaserFn releaser,
                                                       void *userData);
DCP_API void DCP_SymbolMultitonDestroy(DCP_SymbolMultiton *multiton);

DCP_API DCP_Status DCP_SymbolMultitonIntern(DCP_SymbolMultiton *multiton, dcpI32 key,
                                            DCP_Symbol **symbol);
DCP_API DCP_Status DCP_SymbolMultitonGet(const DCP_SymbolMultiton *multiton, dcpI32 key,
                                         DCP_Symbol **symbol, dcpBool *found);
DCP_API DCP_Status DCP_SymbolMultitonKeyOf(const DCP_SymbolMultiton *multiton,
                                           const DCP_Symbol *symbol, dcpI32 *key);
DCP_API DCP_Status DCP_SymbolMultitonContains(const DCP_SymbolMultiton *multiton,
                                              const DCP_Symbol *symbol, dcpBool *contains);
DCP_API DCP_Status DCP_SymbolMultitonContainsKey(const DCP_SymbolMultiton *multiton, dcpI32 key,
                                                 dcpBool *contains);
DCP_API DCP_Status DCP_SymbolMultitonSize(const DCP_SymbolMultiton *multiton, dcpSize *size);
DCP_API DCP_Status DCP_SymbolMultitonSymbolAt(const DCP_SymbolMultiton *multiton, dcpSize ordinal,
                                              DCP_Symbol **symbol);

DCP_END_EXTERN_C

#endif
