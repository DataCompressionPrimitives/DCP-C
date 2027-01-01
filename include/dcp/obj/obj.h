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

/**
 * @brief Type tag for a serializable object value.
 */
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

/**
 * @brief Length-delimited text view.
 */
typedef struct DCP_ObjectText
{
    const char *data;
    dcpSize length;
} DCP_ObjectText;

/**
 * @brief Length-delimited byte view.
 */
typedef struct DCP_ObjectBytes
{
    const dcpU8 *data;
    dcpSize length;
} DCP_ObjectBytes;

/**
 * @brief Tagged object value used by the object serializer.
 */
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

/**
 * @brief Initializes an object value to null.
 * @param value Object value to initialize.
 */
DCP_API void DCP_ObjectValueInit(DCP_ObjectValue *value);
/**
 * @brief Releases memory owned by an object value.
 * @param value Object value to destroy.
 * @param allocator Allocator that owns any owned data.
 */
DCP_API void DCP_ObjectValueDestroy(DCP_ObjectValue *value, const DCP_Allocator *allocator);
/**
 * @brief Writes an object value to a bit output.
 * @param output Destination bit output.
 * @param value Object value to write.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_ObjectSerDeWrite(DCP_BitOutput *output, const DCP_ObjectValue *value);
/**
 * @brief Reads an object value from a bit input.
 * @param input Source bit input.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param out Receives the decoded object value.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_ObjectSerDeRead(DCP_BitInput *input, const DCP_Allocator *allocator,
                                       DCP_ObjectValue *out);

DCP_END_EXTERN_C

#endif
