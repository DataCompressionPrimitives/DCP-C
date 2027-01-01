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

typedef struct DCP_SymbolIterator DCP_SymbolIterator;

typedef DCP_Status (*DCP_SymbolKeySourceFn)(void *userData, dcpI32 *key, dcpBool *hasNext);

DCP_API DCP_Status DCP_SymbolIteratorCreate(DCP_SymbolIterator **out, DCP_SymbolMultiton *multiton,
                                            const dcpI32 *keys, dcpSize keyCount,
                                            const DCP_Allocator *allocator);
DCP_API DCP_Status DCP_SymbolIteratorCreateCallback(DCP_SymbolIterator **out,
                                                    DCP_SymbolMultiton *multiton,
                                                    DCP_SymbolKeySourceFn nextFn, void *userData,
                                                    const DCP_Allocator *allocator);
DCP_API void DCP_SymbolIteratorDestroy(DCP_SymbolIterator *iterator);
DCP_API DCP_Status DCP_SymbolIteratorHasNext(const DCP_SymbolIterator *iterator, dcpBool *hasNext);
DCP_API DCP_Status DCP_SymbolIteratorNext(DCP_SymbolIterator *iterator, DCP_Symbol **symbol);

DCP_END_EXTERN_C

#endif
