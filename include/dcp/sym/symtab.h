/*!
 * @file dcp/sym/symtab.h
 * @brief Symbol frequency table.
 * @ingroup dcp_sym
 */

#ifndef DCP_SYM_SYMTAB_H
#define DCP_SYM_SYMTAB_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_SymbolTable DCP_SymbolTable;

DCP_API DCP_Status DCP_SymbolTableCreate(DCP_SymbolTable **out, const DCP_Allocator *allocator);
DCP_API void DCP_SymbolTableDestroy(DCP_SymbolTable *table);

DCP_API DCP_Status DCP_SymbolTableAdd(DCP_SymbolTable *table, const char *symbol, dcpI32 *code);
DCP_API DCP_Status DCP_SymbolTableAddN(DCP_SymbolTable *table, const char *symbol, dcpSize length,
                                       dcpI32 *code);
DCP_API DCP_Status DCP_SymbolTableGetCode(const DCP_SymbolTable *table, const char *symbol,
                                          dcpI32 *code, dcpBool *found);
DCP_API DCP_Status DCP_SymbolTableGetCodeN(const DCP_SymbolTable *table, const char *symbol,
                                           dcpSize length, dcpI32 *code, dcpBool *found);
DCP_API DCP_Status DCP_SymbolTableGetSymbol(const DCP_SymbolTable *table, dcpI32 code,
                                            const char **symbol, dcpSize *length);
DCP_API DCP_Status DCP_SymbolTableGetOccurrences(const DCP_SymbolTable *table, dcpI32 code,
                                                 dcpU64 *occurrences);
DCP_API DCP_Status DCP_SymbolTableSize(const DCP_SymbolTable *table, dcpSize *size);

DCP_API DCP_Status DCP_SymbolTableRead(DCP_SymbolTable **out, const DCP_Allocator *allocator,
                                       DCP_BitInput *input);
DCP_API DCP_Status DCP_SymbolTableWrite(const DCP_SymbolTable *table, DCP_BitOutput *output);

DCP_END_EXTERN_C

#endif
