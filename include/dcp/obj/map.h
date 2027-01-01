/*!
 * @file dcp/obj/map.h
 * @brief Map serialization and deserialization (MapSerDe).
 * @ingroup dcp_obj
 */

#ifndef DCP_OBJ_MAP_H
#define DCP_OBJ_MAP_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"
#include "../cont/vops.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque serializable map with caller-provided value operations.
 */
typedef struct DCP_MapSerDe DCP_MapSerDe;

/**
 * @brief Creates an empty serializable map.
 * @param out Receives the new map.
 * @param keyOps Key operation callbacks.
 * @param valueOps Value operation callbacks.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_MapSerDeCreate(DCP_MapSerDe **out, const DCP_ValueOps *keyOps,
                                      const DCP_ValueOps *valueOps, const DCP_Allocator *allocator);
/**
 * @brief Destroys a map.
 * @param map Map to destroy.
 */
DCP_API void DCP_MapSerDeDestroy(DCP_MapSerDe *map);
/**
 * @brief Inserts or replaces a map entry.
 * @param map Map to modify.
 * @param key Key to insert.
 * @param value Value to store.
 * @param previousValue Receives the replaced value when requested.
 * @param replaced Receives DCP_TRUE when an entry was replaced.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_MapSerDePut(DCP_MapSerDe *map, const void *key, const void *value,
                                   void *previousValue, dcpBool *replaced);
/**
 * @brief Looks up the value for a key.
 * @param map Map to query.
 * @param key Key to look up.
 * @param value Receives the stored value.
 * @param found Receives DCP_TRUE when present.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_MapSerDeGet(const DCP_MapSerDe *map, const void *key, void *value,
                                   dcpBool *found);
/**
 * @brief Returns the number of entries in a map.
 * @param map Map to inspect.
 * @param size Receives the entry count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_MapSerDeSize(const DCP_MapSerDe *map, dcpSize *size);
/**
 * @brief Gets the key and value of an entry by ordinal.
 * @param map Map to query.
 * @param ordinal Zero-based entry ordinal.
 * @param key Receives the key.
 * @param value Receives the value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_MapSerDeEntryAt(const DCP_MapSerDe *map, dcpSize ordinal, void *key,
                                       void *value);
/**
 * @brief Reads a map from a bit input.
 * @param out Receives the decoded map.
 * @param keyOps Key operation callbacks.
 * @param valueOps Value operation callbacks.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param input Source bit input.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_MapSerDeRead(DCP_MapSerDe **out, const DCP_ValueOps *keyOps,
                                    const DCP_ValueOps *valueOps, const DCP_Allocator *allocator,
                                    DCP_BitInput *input);
/**
 * @brief Writes a map to a bit output.
 * @param map Map to write.
 * @param output Destination bit output.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_MapSerDeWrite(const DCP_MapSerDe *map, DCP_BitOutput *output);

DCP_END_EXTERN_C

#endif
