/*!
 * @file dcp/sym/symbol.h
 * @brief Symbol value with occurrence counter.
 * @ingroup dcp_sym
 */

#ifndef DCP_SYM_SYMBOL_H
#define DCP_SYM_SYMBOL_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_Symbol
{
    dcpI32 indexValue;
    dcpI32 occurrences;
} DCP_Symbol;

DCP_API void DCP_SymbolInit(DCP_Symbol *symbol, dcpI32 indexValue);
DCP_API dcpI32 DCP_SymbolIndexValue(const DCP_Symbol *symbol);
DCP_API dcpI32 DCP_SymbolIncrementAndGet(DCP_Symbol *symbol);
DCP_API dcpI32 DCP_SymbolNumberOfOccurrences(const DCP_Symbol *symbol);
DCP_API dcpI32 DCP_SymbolKey(const DCP_Symbol *symbol);

DCP_END_EXTERN_C

#endif
