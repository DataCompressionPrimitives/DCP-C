#include "dcp/media/ft8crc.h"

#define DCP_FT8_CRC_POLYNOMIAL 0x2757U
#define DCP_FT8_CRC_MASK 0x3FFFU
#define DCP_FT8_CRC_ZERO_PADDING_BITS 5U

static dcpU32 dcpFt8CrcComputeBits(const dcpU8 *payloadBits)
{
    dcpU32 crc;
    dcpU32 inputBit;
    dcpU32 topBit;
    dcpU32 bit;

    crc = 0;
    for (bit = 0; bit < (dcpU32)(DCP_FT8_CRC_PAYLOAD_BITS + DCP_FT8_CRC_ZERO_PADDING_BITS); bit++)
    {
        inputBit = 0;
        if (bit < (dcpU32)DCP_FT8_CRC_PAYLOAD_BITS && payloadBits[bit] != 0)
        {
            inputBit = 1;
        }
        topBit = (crc >> 13) & 1U;
        crc = (crc << 1) & DCP_FT8_CRC_MASK;
        if ((topBit ^ inputBit) != 0U)
        {
            crc ^= DCP_FT8_CRC_POLYNOMIAL;
        }
    }
    return crc;
}

DCP_Status DCP_Ft8CrcCompute(const dcpU8 *payloadBits, dcpSize payloadBitCount, dcpU32 *crc)
{
    if (payloadBits == DCP_NULL || crc == DCP_NULL ||
        payloadBitCount != (dcpSize)DCP_FT8_CRC_PAYLOAD_BITS)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *crc = dcpFt8CrcComputeBits(payloadBits);
    return DCP_OK;
}

DCP_Status DCP_Ft8CrcAppend(const dcpU8 *payloadBits, dcpSize payloadBitCount, dcpU8 *messageBits,
                            dcpSize messageCapacity)
{
    dcpU32 crc;
    dcpU32 bit;

    if (payloadBits == DCP_NULL || messageBits == DCP_NULL ||
        payloadBitCount != (dcpSize)DCP_FT8_CRC_PAYLOAD_BITS)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (messageCapacity < (dcpSize)DCP_FT8_CRC_MESSAGE_BITS)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    crc = dcpFt8CrcComputeBits(payloadBits);
    for (bit = 0; bit < (dcpU32)DCP_FT8_CRC_PAYLOAD_BITS; bit++)
    {
        messageBits[bit] = payloadBits[bit] != 0 ? (dcpU8)1 : (dcpU8)0;
    }
    for (bit = 0; bit < (dcpU32)DCP_FT8_CRC_BITS; bit++)
    {
        messageBits[DCP_FT8_CRC_PAYLOAD_BITS + bit] =
            (dcpU8)(((crc >> (DCP_FT8_CRC_BITS - 1U - bit)) & 1U) != 0U ? 1 : 0);
    }
    return DCP_OK;
}

DCP_Status DCP_Ft8CrcVerify(const dcpU8 *messageBits, dcpSize messageBitCount, dcpBool *valid)
{
    dcpU32 crc;
    dcpU32 bit;

    if (messageBits == DCP_NULL || valid == DCP_NULL ||
        messageBitCount != (dcpSize)DCP_FT8_CRC_MESSAGE_BITS)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    crc = dcpFt8CrcComputeBits(messageBits);
    *valid = DCP_TRUE;
    for (bit = 0; bit < (dcpU32)DCP_FT8_CRC_BITS; bit++)
    {
        dcpU32 expected;
        dcpU32 actual;

        expected = (crc >> (DCP_FT8_CRC_BITS - 1U - bit)) & 1U;
        actual = messageBits[DCP_FT8_CRC_PAYLOAD_BITS + bit] != 0 ? 1U : 0U;
        if (expected != actual)
        {
            *valid = DCP_FALSE;
            break;
        }
    }
    return DCP_OK;
}
