/*!
 * @file dcp/sym/strie.h
 * @brief String trie over byte strings.
 * @ingroup dcp_sym
 */

#ifndef DCP_SYM_STRIE_H
#define DCP_SYM_STRIE_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"
#include "trie.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque trie of byte strings.
 */
typedef struct DCP_StringTrie DCP_StringTrie;

/**
 * @brief Creates an empty string trie.
 * @param out Receives the new trie.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_StringTrieCreate(DCP_StringTrie **out, const DCP_Allocator *allocator);
/**
 * @brief Destroys a string trie.
 * @param trie Trie to destroy.
 */
DCP_API void DCP_StringTrieDestroy(DCP_StringTrie *trie);
/**
 * @brief Inserts a null-terminated string into a trie.
 * @param trie Trie to modify.
 * @param word Null-terminated string to insert.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_StringTrieInsert(DCP_StringTrie *trie, const char *word);
/**
 * @brief Inserts a length-delimited string into a trie.
 * @param trie Trie to modify.
 * @param word String to insert.
 * @param length Number of string bytes.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_StringTrieInsertN(DCP_StringTrie *trie, const char *word, dcpSize length);
/**
 * @brief Checks whether a string is stored in a trie.
 * @param trie Trie to query.
 * @param word Null-terminated string to test.
 * @param contains Receives DCP_TRUE when present.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_StringTrieContains(const DCP_StringTrie *trie, const char *word,
                                          dcpBool *contains);
/**
 * @brief Checks whether any stored string starts with a prefix.
 * @param trie Trie to query.
 * @param prefix Null-terminated prefix to test.
 * @param startsWith Receives DCP_TRUE when a stored string matches.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_StringTrieStartsWith(const DCP_StringTrie *trie, const char *prefix,
                                            dcpBool *startsWith);
/**
 * @brief Returns the assigned code for a stored string.
 * @param trie Trie to query.
 * @param word Null-terminated string.
 * @param code Receives the assigned code.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_StringTrieCodeFor(const DCP_StringTrie *trie, const char *word,
                                         dcpI32 *code);
/**
 * @brief Removes all strings from a trie.
 * @param trie Trie to clear.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_StringTrieClear(DCP_StringTrie *trie);
/**
 * @brief Returns the number of strings in a trie.
 * @param trie Trie to inspect.
 * @param size Receives the number of strings.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_StringTrieSize(const DCP_StringTrie *trie, dcpSize *size);
/**
 * @brief Returns the string at a zero-based ordinal.
 * @param trie Trie to query.
 * @param ordinal Zero-based string ordinal.
 * @param word Receives a pointer to the stored string.
 * @param length Receives the string length.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_StringTrieWordAt(const DCP_StringTrie *trie, dcpSize ordinal,
                                        const char **word, dcpSize *length);
/**
 * @brief Reads a string trie from a bit input.
 * @param out Receives the new trie.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param input Source bit input.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_StringTrieRead(DCP_StringTrie **out, const DCP_Allocator *allocator,
                                      DCP_BitInput *input);
/**
 * @brief Writes a string trie to a bit output.
 * @param trie Trie to write.
 * @param output Destination bit output.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_StringTrieWrite(const DCP_StringTrie *trie, DCP_BitOutput *output);

DCP_END_EXTERN_C

#endif
