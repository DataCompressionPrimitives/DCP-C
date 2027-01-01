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

typedef struct DCP_MapSerDe DCP_MapSerDe;

DCP_API DCP_Status DCP_MapSerDeCreate(DCP_MapSerDe **out, const DCP_ValueOps *keyOps,
                                      const DCP_ValueOps *valueOps, const DCP_Allocator *allocator);
DCP_API void DCP_MapSerDeDestroy(DCP_MapSerDe *map);
DCP_API DCP_Status DCP_MapSerDePut(DCP_MapSerDe *map, const void *key, const void *value,
                                   void *previousValue, dcpBool *replaced);
DCP_API DCP_Status DCP_MapSerDeGet(const DCP_MapSerDe *map, const void *key, void *value,
                                   dcpBool *found);
DCP_API DCP_Status DCP_MapSerDeSize(const DCP_MapSerDe *map, dcpSize *size);
DCP_API DCP_Status DCP_MapSerDeEntryAt(const DCP_MapSerDe *map, dcpSize ordinal, void *key,
                                       void *value);
DCP_API DCP_Status DCP_MapSerDeRead(DCP_MapSerDe **out, const DCP_ValueOps *keyOps,
                                    const DCP_ValueOps *valueOps, const DCP_Allocator *allocator,
                                    DCP_BitInput *input);
DCP_API DCP_Status DCP_MapSerDeWrite(const DCP_MapSerDe *map, DCP_BitOutput *output);

DCP_END_EXTERN_C

#endif
