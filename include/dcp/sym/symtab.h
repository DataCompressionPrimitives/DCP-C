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

/**
 * @brief Opaque symbol table with codes and occurrence counts.
 */
typedef struct DCP_SymbolTable DCP_SymbolTable;

/**
 * @brief Creates an empty symbol table.
 * @param out Receives the new table.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolTableCreate(DCP_SymbolTable **out, const DCP_Allocator *allocator);
/**
 * @brief Destroys a symbol table.
 * @param table Table to destroy.
 */
DCP_API void DCP_SymbolTableDestroy(DCP_SymbolTable *table);

/**
 * @brief Adds a null-terminated symbol to a table.
 * @param table Table to modify.
 * @param symbol Null-terminated symbol string.
 * @param code Receives the assigned code.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolTableAdd(DCP_SymbolTable *table, const char *symbol, dcpI32 *code);
/**
 * @brief Adds a length-delimited symbol to a table.
 * @param table Table to modify.
 * @param symbol Symbol bytes.
 * @param length Number of symbol bytes.
 * @param code Receives the assigned code.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolTableAddN(DCP_SymbolTable *table, const char *symbol, dcpSize length,
                                       dcpI32 *code);
/**
 * @brief Looks up the code for a null-terminated symbol.
 * @param table Table to query.
 * @param symbol Null-terminated symbol string.
 * @param code Receives the code.
 * @param found Receives DCP_TRUE when present.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolTableGetCode(const DCP_SymbolTable *table, const char *symbol,
                                          dcpI32 *code, dcpBool *found);
/**
 * @brief Looks up the code for a length-delimited symbol.
 * @param table Table to query.
 * @param symbol Symbol bytes.
 * @param length Number of symbol bytes.
 * @param code Receives the code.
 * @param found Receives DCP_TRUE when present.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolTableGetCodeN(const DCP_SymbolTable *table, const char *symbol,
                                           dcpSize length, dcpI32 *code, dcpBool *found);
/**
 * @brief Returns the symbol string for a code.
 * @param table Table to query.
 * @param code Symbol code.
 * @param symbol Receives the stored string pointer.
 * @param length Receives the string length.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolTableGetSymbol(const DCP_SymbolTable *table, dcpI32 code,
                                            const char **symbol, dcpSize *length);
/**
 * @brief Returns the occurrence count for a code.
 * @param table Table to query.
 * @param code Symbol code.
 * @param occurrences Receives the occurrence count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolTableGetOccurrences(const DCP_SymbolTable *table, dcpI32 code,
                                                 dcpU64 *occurrences);
/**
 * @brief Returns the number of symbols in a table.
 * @param table Table to inspect.
 * @param size Receives the symbol count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolTableSize(const DCP_SymbolTable *table, dcpSize *size);

/**
 * @brief Reads a symbol table from a bit input.
 * @param out Receives the decoded table.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param input Source bit input.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolTableRead(DCP_SymbolTable **out, const DCP_Allocator *allocator,
                                       DCP_BitInput *input);
/**
 * @brief Writes a symbol table to a bit output.
 * @param table Table to write.
 * @param output Destination bit output.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymbolTableWrite(const DCP_SymbolTable *table, DCP_BitOutput *output);

DCP_END_EXTERN_C

#endif
