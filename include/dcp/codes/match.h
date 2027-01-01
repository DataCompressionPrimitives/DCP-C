/*!
 * @file dcp/codes/match.h
 * @brief Readable LZ77 sliding-window match finder using hash chains.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_MATCH_H
#define DCP_CODES_MATCH_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Default hash-chain traversal limit for LZ77 match finding.
 */
#define DCP_LZ77_MATCH_DEFAULT_CHAIN 64u

/**
 * @brief Length and distance of an LZ77 match.
 */
typedef struct DCP_Lz77Match
{
    dcpSize length;
    dcpSize distance;
} DCP_Lz77Match;

/**
 * @brief State of a hash-chain LZ77 match finder.
 */
typedef struct DCP_Lz77MatchFinder
{
    const dcpU8 *input;
    dcpSize length;
    dcpSize windowSize;
    dcpSize minimumMatch;
    dcpSize maximumMatch;
    dcpU32 chainLimit;
    dcpI32 *head;
    dcpI32 *previous;
    const DCP_Allocator *allocator;
} DCP_Lz77MatchFinder;

/**
 * @brief Initializes a hash-chain LZ77 match finder.
 * @param finder Match finder to initialize.
 * @param input Input byte buffer.
 * @param inputLength Length of the input in bytes.
 * @param windowSize Sliding window size in bytes.
 * @param minimumMatch Minimum match length.
 * @param maximumMatch Maximum match length.
 * @param chainLimit Maximum hash-chain entries examined per search.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Lz77MatchFinderInit(DCP_Lz77MatchFinder *finder, const dcpU8 *input,
                                   dcpSize inputLength, dcpSize windowSize, dcpSize minimumMatch,
                                   dcpSize maximumMatch, dcpU32 chainLimit,
                                   const DCP_Allocator *allocator);
/**
 * @brief Initializes an LZ77 match finder with default chain limit.
 * @param finder Match finder to initialize.
 * @param input Input byte buffer.
 * @param inputLength Length of the input in bytes.
 * @param windowSize Sliding window size in bytes.
 * @param minimumMatch Minimum match length.
 * @param maximumMatch Maximum match length.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Lz77MatchFinderInitDefault(DCP_Lz77MatchFinder *finder, const dcpU8 *input,
                                          dcpSize inputLength, dcpSize windowSize,
                                          dcpSize minimumMatch, dcpSize maximumMatch);
/**
 * @brief Releases the hash tables of a match finder.
 * @param finder Match finder to release.
 */
void DCP_Lz77MatchFinderRelease(DCP_Lz77MatchFinder *finder);
/**
 * @brief Returns whether a match has non-zero length.
 * @param match Match to inspect.
 */
dcpBool DCP_Lz77MatchFound(const DCP_Lz77Match *match);
/**
 * @brief Inserts a position into the match finder hash chains.
 * @param finder Match finder to update.
 * @param position Input position to insert.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Lz77MatchFinderInsert(DCP_Lz77MatchFinder *finder, dcpSize position);
/**
 * @brief Finds the longest match at a position.
 * @param finder Match finder to query.
 * @param position Input position to search from.
 * @param match Receives the best match.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_Lz77MatchFinderFindLongest(const DCP_Lz77MatchFinder *finder, dcpSize position,
                                          DCP_Lz77Match *match);

DCP_END_EXTERN_C

#endif
