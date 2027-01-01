/*!
 * @file dcp/obj/text.h
 * @brief Text codec helpers for object values.
 * @ingroup dcp_obj
 */

#ifndef DCP_OBJ_TEXT_H
#define DCP_OBJ_TEXT_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

DCP_API DCP_Status DCP_TextEncodeUtf8(const char *text, dcpSize textLength, dcpU8 *buffer,
                                      dcpSize capacity, dcpSize *length);
DCP_API DCP_Status DCP_TextDecodeUtf8(const dcpU8 *bytes, dcpSize length, char *buffer,
                                      dcpSize capacity, dcpSize *outLength);

DCP_END_EXTERN_C

#endif
