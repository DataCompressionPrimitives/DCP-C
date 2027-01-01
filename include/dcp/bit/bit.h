/*!
 * @file dcp/bit/bit.h
 * @brief Single-bit value operations and bit helper functions.
 * @ingroup dcp_bit
 */

#ifndef DCP_BIT_BIT_H
#define DCP_BIT_BIT_H

#include "../types.h"
#include "../status.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Single bit value.
 */
typedef struct DCP_Bit
{
    dcpU8 value;
} DCP_Bit;

/**
 * @brief Creates a bit value from a boolean.
 * @param value Value to process.
 * @return The corresponding bit value.
 */
DCP_Bit DCP_BitFromBool(dcpBool value);
/**
 * @brief Creates a bit value from an integer (zero is 0, non-zero is 1).
 * @param value Value to process.
 * @return The corresponding bit value.
 */
DCP_Bit DCP_BitFromInt(dcpI64 value);
/**
 * @brief Parses a bit value from a character.
 * @param value Value to process.
 * @param out Receives the parsed bit.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_BitFromChar(char value, DCP_Bit *out);
/**
 * @brief Parses a bit value from a string.
 * @param value Value to process.
 * @return The bit parsed from the string.
 */
DCP_Bit DCP_BitFromString(const char *value);
/**
 * @brief Returns the bit as a boolean.
 * @param bit Bit.
 * @return DCP_TRUE for bit 1, DCP_FALSE for bit 0.
 */
dcpBool DCP_BitValue(DCP_Bit bit);
/**
 * @brief Returns the bit as an integer (0 or 1).
 * @param bit Bit.
 * @return The bit as 0 or 1.
 */
dcpI64 DCP_BitIntValue(DCP_Bit bit);
/**
 * @brief Returns the bit as the character '0' or '1'.
 * @param bit Bit.
 * @return The bit as the character '0' or '1'.
 */
char DCP_BitCharValue(DCP_Bit bit);

DCP_END_EXTERN_C

#endif
