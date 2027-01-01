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

/**
 * @brief Symbol index value with an occurrence counter.
 */
typedef struct DCP_Symbol
{
    dcpI32 indexValue;
    dcpI32 occurrences;
} DCP_Symbol;

/**
 * @brief Initializes a symbol with an index value and zero occurrences.
 * @param symbol Symbol to initialize.
 * @param indexValue Index value to assign.
 */
DCP_API void DCP_SymbolInit(DCP_Symbol *symbol, dcpI32 indexValue);
/**
 * @brief Returns the index value of a symbol.
 * @param symbol Symbol to inspect.
 */
DCP_API dcpI32 DCP_SymbolIndexValue(const DCP_Symbol *symbol);
/**
 * @brief Increments the occurrence count and returns it.
 * @param symbol Symbol to increment.
 */
DCP_API dcpI32 DCP_SymbolIncrementAndGet(DCP_Symbol *symbol);
/**
 * @brief Returns the occurrence count of a symbol.
 * @param symbol Symbol to inspect.
 */
DCP_API dcpI32 DCP_SymbolNumberOfOccurrences(const DCP_Symbol *symbol);
/**
 * @brief Returns the key of a symbol.
 * @param symbol Symbol to inspect.
 */
DCP_API dcpI32 DCP_SymbolKey(const DCP_Symbol *symbol);

DCP_END_EXTERN_C

#endif
