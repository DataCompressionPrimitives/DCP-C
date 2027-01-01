/*!
 * @file dcp/sym/trie.h
 * @brief Generic symbol trie.
 * @ingroup dcp_sym
 */

#ifndef DCP_SYM_TRIE_H
#define DCP_SYM_TRIE_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque trie over integer token sequences.
 */
typedef struct DCP_Trie DCP_Trie;

/**
 * @brief Creates an empty token trie.
 * @param out Receives the new trie.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_TrieCreate(DCP_Trie **out, const DCP_Allocator *allocator);
/**
 * @brief Destroys a token trie.
 * @param trie Trie to destroy.
 */
DCP_API void DCP_TrieDestroy(DCP_Trie *trie);
/**
 * @brief Inserts a token sequence with an associated code.
 * @param trie Trie to modify.
 * @param tokens Token sequence to insert.
 * @param length Number of tokens.
 * @param code Code associated with the sequence.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_TrieInsert(DCP_Trie *trie, const dcpI32 *tokens, dcpSize length,
                                  dcpI32 code);
/**
 * @brief Checks whether a token sequence is stored.
 * @param trie Trie to query.
 * @param tokens Token sequence to test.
 * @param length Number of tokens.
 * @param contains Receives DCP_TRUE when present.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_TrieContains(const DCP_Trie *trie, const dcpI32 *tokens, dcpSize length,
                                    dcpBool *contains);
/**
 * @brief Checks whether any stored sequence starts with the given tokens.
 * @param trie Trie to query.
 * @param tokens Prefix token sequence.
 * @param length Number of prefix tokens.
 * @param startsWith Receives DCP_TRUE when a stored sequence matches.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_TrieStartsWith(const DCP_Trie *trie, const dcpI32 *tokens, dcpSize length,
                                      dcpBool *startsWith);
/**
 * @brief Returns the code associated with a token sequence.
 * @param trie Trie to query.
 * @param tokens Token sequence.
 * @param length Number of tokens.
 * @param code Receives the associated code.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_TrieCodeFor(const DCP_Trie *trie, const dcpI32 *tokens, dcpSize length,
                                   dcpI32 *code);
/**
 * @brief Finds the longest stored prefix starting at an offset.
 * @param trie Trie to query.
 * @param tokens Token buffer.
 * @param tokensLength Number of tokens in the buffer.
 * @param offset Start offset in tokens.
 * @param prefixLength Receives the longest matching prefix length.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_TrieLongestPrefixLength(const DCP_Trie *trie, const dcpI32 *tokens,
                                               dcpSize tokensLength, dcpSize offset,
                                               dcpSize *prefixLength);
/**
 * @brief Removes all sequences from a trie.
 * @param trie Trie to clear.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_TrieClear(DCP_Trie *trie);
/**
 * @brief Returns the number of stored sequences in a trie.
 * @param trie Trie to inspect.
 * @param size Receives the number of stored sequences.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_TrieSize(const DCP_Trie *trie, dcpSize *size);

DCP_END_EXTERN_C

#endif
