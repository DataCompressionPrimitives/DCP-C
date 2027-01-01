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

/**
 * @brief Encodes text as UTF-8 bytes.
 * @param text Input text characters.
 * @param textLength Number of input characters.
 * @param buffer Receives UTF-8 bytes.
 * @param capacity Capacity of the destination buffer in bytes.
 * @param length Receives the number of bytes written.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_TextEncodeUtf8(const char *text, dcpSize textLength, dcpU8 *buffer,
                                      dcpSize capacity, dcpSize *length);
/**
 * @brief Decodes UTF-8 bytes as text.
 * @param bytes UTF-8 bytes to decode.
 * @param length Number of bytes.
 * @param buffer Receives decoded text characters.
 * @param capacity Capacity of the destination buffer in bytes.
 * @param outLength Receives the number of characters written.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_TextDecodeUtf8(const dcpU8 *bytes, dcpSize length, char *buffer,
                                      dcpSize capacity, dcpSize *outLength);

DCP_END_EXTERN_C

#endif
