/*!
 * @file dcp/obj/obj.h
 * @brief Generic object serialization and deserialization (ObjectSerDe).
 * @ingroup dcp_obj
 */

#ifndef DCP_OBJ_OBJ_H
#define DCP_OBJ_OBJ_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

typedef enum DCP_ObjectType
{
    DCP_OBJECT_NULL = 0,
    DCP_OBJECT_BOOLEAN = 1,
    DCP_OBJECT_INTEGER = 2,
    DCP_OBJECT_LONG = 3,
    DCP_OBJECT_DOUBLE = 4,
    DCP_OBJECT_STRING = 5,
    DCP_OBJECT_BYTES = 6
} DCP_ObjectType;

typedef struct DCP_ObjectText
{
    const char *data;
    dcpSize length;
} DCP_ObjectText;

typedef struct DCP_ObjectBytes
{
    const dcpU8 *data;
    dcpSize length;
} DCP_ObjectBytes;

typedef struct DCP_ObjectValue
{
    DCP_ObjectType type;
    dcpBool ownsData;
    union
    {
        dcpBool booleanValue;
        dcpI32 integerValue;
        dcpI64 longValue;
        double doubleValue;
        DCP_ObjectText text;
        DCP_ObjectBytes bytes;
    } value;
} DCP_ObjectValue;

DCP_API void DCP_ObjectValueInit(DCP_ObjectValue *value);
DCP_API void DCP_ObjectValueDestroy(DCP_ObjectValue *value, const DCP_Allocator *allocator);
DCP_API DCP_Status DCP_ObjectSerDeWrite(DCP_BitOutput *output, const DCP_ObjectValue *value);
DCP_API DCP_Status DCP_ObjectSerDeRead(DCP_BitInput *input, const DCP_Allocator *allocator,
                                       DCP_ObjectValue *out);

DCP_END_EXTERN_C

#endif
