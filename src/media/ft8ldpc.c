#include "dcp/media/ft8ldpc.h"

static const dcpU16 dcpFt8LdpcRows[83][7] = {
    {3, 30, 58, 90, 91, 95, 152},          {4, 31, 59, 92, 114, 145, 0xFFFFU},
    {5, 23, 60, 93, 121, 150, 0xFFFFU},    {6, 32, 61, 94, 95, 142, 0xFFFFU},
    {7, 24, 62, 82, 92, 95, 147},          {5, 31, 63, 96, 125, 137, 0xFFFFU},
    {4, 33, 64, 77, 97, 106, 153},         {8, 34, 65, 98, 138, 145, 0xFFFFU},
    {9, 35, 66, 99, 106, 125, 0xFFFFU},    {10, 36, 66, 86, 100, 138, 157},
    {11, 37, 67, 101, 104, 154, 0xFFFFU},  {12, 38, 68, 102, 148, 161, 0xFFFFU},
    {7, 39, 69, 81, 103, 113, 144},        {13, 40, 70, 87, 101, 122, 155},
    {14, 41, 58, 105, 122, 158, 0xFFFFU},  {0, 32, 71, 105, 106, 156, 0xFFFFU},
    {15, 42, 72, 107, 140, 159, 0xFFFFU},  {16, 36, 73, 80, 108, 130, 153},
    {10, 43, 74, 109, 120, 165, 0xFFFFU},  {44, 54, 63, 110, 129, 160, 172},
    {7, 45, 70, 111, 118, 165, 0xFFFFU},   {17, 35, 75, 88, 112, 113, 142},
    {18, 37, 76, 103, 115, 162, 0xFFFFU},  {19, 46, 69, 91, 137, 164, 0xFFFFU},
    {1, 47, 73, 112, 127, 159, 0xFFFFU},   {20, 44, 77, 82, 116, 120, 150},
    {21, 46, 57, 117, 126, 163, 0xFFFFU},  {15, 38, 61, 111, 133, 157, 0xFFFFU},
    {22, 42, 78, 119, 130, 144, 0xFFFFU},  {18, 34, 58, 72, 109, 124, 160},
    {19, 35, 62, 93, 135, 160, 0xFFFFU},   {13, 30, 78, 97, 131, 163, 0xFFFFU},
    {2, 43, 79, 123, 126, 168, 0xFFFFU},   {18, 45, 80, 116, 134, 166, 0xFFFFU},
    {6, 48, 57, 89, 99, 104, 167},         {11, 49, 60, 117, 118, 143, 0xFFFFU},
    {12, 50, 63, 113, 117, 156, 0xFFFFU},  {23, 51, 75, 128, 147, 148, 0xFFFFU},
    {24, 52, 68, 89, 100, 129, 155},       {19, 45, 64, 79, 119, 139, 169},
    {20, 53, 76, 99, 139, 170, 0xFFFFU},   {34, 81, 132, 141, 170, 173, 0xFFFFU},
    {13, 29, 82, 112, 124, 169, 0xFFFFU},  {3, 28, 67, 119, 133, 172, 0xFFFFU},
    {0, 3, 51, 56, 85, 135, 151},          {25, 50, 55, 90, 121, 136, 167},
    {51, 83, 109, 114, 144, 167, 0xFFFFU}, {6, 49, 80, 98, 131, 172, 0xFFFFU},
    {22, 54, 66, 94, 171, 173, 0xFFFFU},   {25, 40, 76, 108, 140, 147, 0xFFFFU},
    {1, 26, 40, 60, 61, 114, 132},         {26, 39, 55, 123, 124, 125, 0xFFFFU},
    {17, 48, 54, 123, 140, 166, 0xFFFFU},  {5, 32, 84, 107, 115, 155, 0xFFFFU},
    {27, 47, 69, 84, 104, 128, 157},       {8, 53, 62, 130, 146, 154, 0xFFFFU},
    {21, 52, 67, 108, 120, 173, 0xFFFFU},  {2, 12, 47, 77, 94, 122, 0xFFFFU},
    {30, 68, 132, 149, 154, 168, 0xFFFFU}, {11, 42, 65, 88, 96, 134, 158},
    {4, 38, 74, 101, 135, 166, 0xFFFFU},   {1, 53, 85, 100, 134, 163, 0xFFFFU},
    {14, 55, 86, 107, 118, 170, 0xFFFFU},  {9, 43, 81, 90, 110, 143, 148},
    {22, 33, 70, 93, 126, 152, 0xFFFFU},   {10, 48, 87, 91, 141, 156, 0xFFFFU},
    {28, 33, 86, 96, 146, 161, 0xFFFFU},   {29, 49, 59, 85, 136, 141, 161},
    {9, 52, 65, 83, 111, 127, 164},        {21, 56, 84, 92, 139, 158, 0xFFFFU},
    {27, 31, 71, 102, 131, 165, 0xFFFFU},  {27, 28, 83, 87, 116, 142, 149},
    {0, 25, 44, 79, 127, 146, 0xFFFFU},    {16, 26, 88, 102, 115, 152, 0xFFFFU},
    {50, 56, 97, 162, 164, 171, 0xFFFFU},  {20, 36, 72, 137, 151, 168, 0xFFFFU},
    {15, 46, 75, 129, 136, 153, 0xFFFFU},  {2, 23, 29, 71, 103, 138, 0xFFFFU},
    {8, 39, 89, 105, 133, 150, 0xFFFFU},   {14, 57, 59, 73, 110, 149, 162},
    {17, 41, 78, 143, 145, 151, 0xFFFFU},  {24, 37, 64, 98, 121, 159, 0xFFFFU},
    {16, 41, 74, 128, 169, 171, 0xFFFFU}};

static const dcpU32 dcpFt8LdpcGenerator[83][4] = {
    {0x00000000UL, 0x04194E70UL, 0x8DF98F57UL, 0xA84F93FEUL},
    {0x00000000UL, 0x03B0E132UL, 0x712E12C9UL, 0x9AA49899UL},
    {0x00000000UL, 0x06E132C8UL, 0x17D93BE3UL, 0x20850DEEUL},
    {0x00000000UL, 0x00D9FA0BUL, 0xC2C6696EUL, 0x99F63FB1UL},
    {0x00000000UL, 0x004FED27UL, 0xF7020CAFUL, 0xE81A3C1DUL},
    {0x00000000UL, 0x003BE666UL, 0x08DC439FUL, 0x6AE1EA45UL},
    {0x00000000UL, 0x014DB157UL, 0xF1E501B7UL, 0xA7F0D4EDUL},
    {0x00000000UL, 0x0302A7D7UL, 0xAF9AECB6UL, 0x9D86461FUL},
    {0x00000000UL, 0x07103CC7UL, 0x21887769UL, 0x3C425748UL},
    {0x00000000UL, 0x03BAE4E0UL, 0x47407136UL, 0xED72B18CUL},
    {0x00000000UL, 0x0585C088UL, 0x14615FCCUL, 0xB909A43EUL},
    {0x00000000UL, 0x00C50649UL, 0x18FE3056UL, 0xFAE2F519UL},
    {0x00000000UL, 0x03B238F4UL, 0x18150390UL, 0xF00D895CUL},
    {0x00000000UL, 0x07FDE65CUL, 0x06541A0FUL, 0xD7DA3D97UL},
    {0x00000000UL, 0x03353950UL, 0xAC7C992DUL, 0x15FB38B8UL},
    {0x00000000UL, 0x062121B4UL, 0x4FF42D8EUL, 0x289B1D0CUL},
    {0x00000000UL, 0x006FFB9CUL, 0xA0A68D0DUL, 0x9A58E138UL},
    {0x00000000UL, 0x00ADA441UL, 0x831B645CUL, 0xCC4A4B97UL},
    {0x00000000UL, 0x014D44E0UL, 0x69EF40EBUL, 0x32A44D87UL},
    {0x00000000UL, 0x02789379UL, 0xBFD28E5FUL, 0x30DEB5CAUL},
    {0x00000000UL, 0x04CE2391UL, 0xCE86CBE9UL, 0xE42704A0UL},
    {0x00000000UL, 0x00C8CDBAUL, 0x88CBB2B1UL, 0x0DDA78F4UL},
    {0x00000000UL, 0x004ED896UL, 0xB98FD770UL, 0x5C36FB5CUL},
    {0x00000000UL, 0x02447E19UL, 0xEFA1FDEFUL, 0x752757DAUL},
    {0x00000000UL, 0x0413A11FUL, 0x7205B3AFUL, 0xBAB75AFFUL},
    {0x00000000UL, 0x055F0CBEUL, 0x24265BA3UL, 0xAB8A254DUL},
    {0x00000000UL, 0x015A8072UL, 0x5E0762D3UL, 0x695EDEE8UL},
    {0x00000000UL, 0x0623A552UL, 0x9EB810C3UL, 0xB0B349B0UL},
    {0x00000000UL, 0x0475D0D0UL, 0x9ED99C85UL, 0xEB38C676UL},
    {0x00000000UL, 0x03A9C223UL, 0x39D13BC1UL, 0x66210097UL},
    {0x00000000UL, 0x0037FC1DUL, 0x0A2E1B81UL, 0xAD2E0934UL},
    {0x00000000UL, 0x01D9BA0BUL, 0xC2C6616EUL, 0x99F61FB1UL},
    {0x00000000UL, 0x04D252D1UL, 0x4770BE54UL, 0xE1924216UL},
    {0x00000000UL, 0x05E14FA3UL, 0x2984E4BBUL, 0xF44B0852UL},
    {0x00000000UL, 0x01331D73UL, 0x6EFC5AE7UL, 0x15D94A44UL},
    {0x00000000UL, 0x0237918FUL, 0x7F22B81AUL, 0x60C0A20CUL},
    {0x00000000UL, 0x01FD9674UL, 0x2D5F4D86UL, 0x397037DFUL},
    {0x00000000UL, 0x06F43A40UL, 0xF94160A9UL, 0xCB8D0517UL},
    {0x00000000UL, 0x07E6BE67UL, 0x91E34FD4UL, 0xCDDD0A09UL},
    {0x00000000UL, 0x078130A2UL, 0x3F4A4865UL, 0x4723A676UL},
    {0x00000000UL, 0x0220808AUL, 0xC0C0CB7CUL, 0xAE6EB809UL},
    {0x00000000UL, 0x00447E18UL, 0xEFA5FDEFUL, 0x152757DAUL},
    {0x00000000UL, 0x05C7F78DUL, 0xB183B94FUL, 0xD8503C60UL},
    {0x00000000UL, 0x02D7F53DUL, 0x6665BBDDUL, 0xE4ECCD48UL},
    {0x00000000UL, 0x024D380BUL, 0x56329FB2UL, 0xF66E483BUL},
    {0x00000000UL, 0x00CA2684UL, 0x2DF273EDUL, 0x46B663E8UL},
    {0x00000000UL, 0x0128FB15UL, 0x6E201978UL, 0x7738A001UL},
    {0x00000000UL, 0x02B238FCUL, 0x38150390UL, 0xF005895CUL},
    {0x00000000UL, 0x015C7249UL, 0x1F96EA8FUL, 0x16A9BFD0UL},
    {0x00000000UL, 0x035AA852UL, 0x05337A3AUL, 0xAEF4AE13UL},
    {0x00000000UL, 0x050C5694UL, 0x6A713FF4UL, 0x9527B642UL},
    {0x00000000UL, 0x0086172CUL, 0x31C465C1UL, 0x51EC03ACUL},
    {0x00000000UL, 0x0779A520UL, 0xC0BF7010UL, 0x99ED9758UL},
    {0x00000000UL, 0x03F4E062UL, 0xA192D4E0UL, 0xAC1B7000UL},
    {0x00000000UL, 0x01B49F2BUL, 0x968FEF26UL, 0x6F83CF43UL},
    {0x00000000UL, 0x05FD9676UL, 0x2D5F0D86UL, 0x39703FDFUL},
    {0x00000000UL, 0x03F70C11UL, 0x862C1E66UL, 0x62BEA584UL},
    {0x00000000UL, 0x05033659UL, 0x7F6D7E4FUL, 0xA9332093UL},
    {0x00000000UL, 0x05D91B92UL, 0xD5E23E62UL, 0xFA662669UL},
    {0x00000000UL, 0x06F6CEDDUL, 0x1DF72062UL, 0xCDAB04DAUL},
    {0x00000000UL, 0x06CD380BUL, 0x56329F36UL, 0xF66E481BUL},
    {0x00000000UL, 0x04D6A357UL, 0x6AFB83F9UL, 0x4055AFE2UL},
    {0x00000000UL, 0x072C90E3UL, 0xBC112C39UL, 0x8B6BE9E1UL},
    {0x00000000UL, 0x0278A6D4UL, 0x121545C3UL, 0x6E5399A9UL},
    {0x00000000UL, 0x045C5A83UL, 0xD6A33EA2UL, 0x20EFBB87UL},
    {0x00000000UL, 0x011418E4UL, 0xE788B4A3UL, 0x3D6825B4UL},
    {0x00000000UL, 0x0109DC1CUL, 0x7F1572A6UL, 0x1C7738C0UL},
    {0x00000000UL, 0x02EC935BUL, 0x6EB8F842UL, 0x8C0D2709UL},
    {0x00000000UL, 0x03355BCEUL, 0xA594F737UL, 0x34A84F2BUL},
    {0x00000000UL, 0x04AC0A43UL, 0x416BA451UL, 0xC6EB45D5UL},
    {0x00000000UL, 0x05C67010UL, 0x67834E19UL, 0x5391D58AUL},
    {0x00000000UL, 0x07A198EBUL, 0x6A30B03FUL, 0x4ABA93A3UL},
    {0x00000000UL, 0x036D11DDUL, 0x2125CACBUL, 0x099E7CE4UL},
    {0x00000000UL, 0x0531B5E5UL, 0xE3D9862FUL, 0xDF5733FFUL},
    {0x00000000UL, 0x02E586C3UL, 0x503EFB2AUL, 0x54844D10UL},
    {0x00000000UL, 0x0788F883UL, 0x4243C07EUL, 0x4F66EC05UL},
    {0x00000000UL, 0x00FDDA9BUL, 0x27DC6964UL, 0xEB986ADDUL},
    {0x00000000UL, 0x07E5C35EUL, 0x3852864EUL, 0x8152E81AUL},
    {0x00000000UL, 0x0529A219UL, 0x814F560AUL, 0xF99171A6UL},
    {0x00000000UL, 0x064C4ECEUL, 0x3E1E9DC6UL, 0x2AEBA898UL},
    {0x00000000UL, 0x03DD9C59UL, 0x780C36A3UL, 0x321D74B1UL},
    {0x00000000UL, 0x0132275DUL, 0x6F5A25CAUL, 0x33E8FA16UL},
    {0x00000000UL, 0x03046642UL, 0xBACA5FDDUL, 0xAAEB4B00UL}};

static dcpU32 dcpFt8LdpcParity64(dcpU64 value)
{
    value ^= value >> 32;
    value ^= value >> 16;
    value ^= value >> 8;
    value ^= value >> 4;
    value ^= value >> 2;
    value ^= value >> 1;
    return (dcpU32)(value & (dcpU64)1);
}

DCP_Status DCP_Ft8LdpcParity(const dcpU8 *messageBits, dcpSize messageBitCount, dcpU8 *parityBits,
                             dcpSize parityCapacity)
{
    dcpU64 high;
    dcpU64 low;
    dcpU32 bit;
    dcpU32 row;
    dcpU32 position;
    dcpU64 generatorHigh;
    dcpU64 generatorLow;
    dcpU32 parity;

    if (messageBits == DCP_NULL || parityBits == DCP_NULL ||
        messageBitCount != (dcpSize)DCP_FT8_LDPC_MESSAGE_BITS)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (parityCapacity < (dcpSize)DCP_FT8_LDPC_PARITY_BITS)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    high = 0;
    low = 0;
    for (bit = 0; bit < (dcpU32)DCP_FT8_LDPC_MESSAGE_BITS; bit++)
    {
        if (messageBits[bit] == 0)
        {
            continue;
        }
        position = (dcpU32)(DCP_FT8_LDPC_MESSAGE_BITS - 1U - bit);
        if (position >= 64U)
        {
            high |= ((dcpU64)1) << (position - 64U);
        }
        else
        {
            low |= ((dcpU64)1) << position;
        }
    }
    for (row = 0; row < (dcpU32)DCP_FT8_LDPC_PARITY_BITS; row++)
    {
        generatorHigh =
            ((dcpU64)dcpFt8LdpcGenerator[row][0] << 32) | (dcpU64)dcpFt8LdpcGenerator[row][1];
        generatorLow =
            ((dcpU64)dcpFt8LdpcGenerator[row][2] << 32) | (dcpU64)dcpFt8LdpcGenerator[row][3];
        parity = dcpFt8LdpcParity64(high & generatorHigh) ^ dcpFt8LdpcParity64(low & generatorLow);
        parityBits[row] = (dcpU8)((parity & 1U) != 0U ? 1 : 0);
    }
    return DCP_OK;
}

DCP_Status DCP_Ft8LdpcEncode(const dcpU8 *messageBits, dcpSize messageBitCount, dcpU8 *codewordBits,
                             dcpSize codewordCapacity)
{
    DCP_Status status;
    dcpU32 bit;

    if (messageBits == DCP_NULL || codewordBits == DCP_NULL ||
        messageBitCount != (dcpSize)DCP_FT8_LDPC_MESSAGE_BITS)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (codewordCapacity < (dcpSize)DCP_FT8_LDPC_CODEWORD_BITS)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (bit = 0; bit < (dcpU32)DCP_FT8_LDPC_MESSAGE_BITS; bit++)
    {
        codewordBits[bit] = messageBits[bit] != 0 ? (dcpU8)1 : (dcpU8)0;
    }
    status =
        DCP_Ft8LdpcParity(messageBits, messageBitCount, codewordBits + DCP_FT8_LDPC_MESSAGE_BITS,
                          codewordCapacity - (dcpSize)DCP_FT8_LDPC_MESSAGE_BITS);
    return status;
}

DCP_Status DCP_Ft8LdpcVerify(const dcpU8 *codewordBits, dcpSize codewordBitCount, dcpBool *valid)
{
    dcpU32 row;
    dcpU32 column;
    dcpU32 parity;
    dcpU16 bitIndex;

    if (codewordBits == DCP_NULL || valid == DCP_NULL ||
        codewordBitCount != (dcpSize)DCP_FT8_LDPC_CODEWORD_BITS)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *valid = DCP_TRUE;
    for (row = 0; row < 83U; row++)
    {
        parity = 0;
        for (column = 0; column < 7U; column++)
        {
            bitIndex = dcpFt8LdpcRows[row][column];
            if (bitIndex == 0xFFFFU)
            {
                break;
            }
            parity ^= codewordBits[bitIndex] != 0 ? 1U : 0U;
        }
        if (parity != 0U)
        {
            *valid = DCP_FALSE;
            return DCP_OK;
        }
    }
    return DCP_OK;
}
