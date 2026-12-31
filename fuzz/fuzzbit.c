#include "dcp/dcp.h"

#include <stddef.h>
#include <stdint.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    DCP_BitInput *input;
    dcpU8 bit;
    dcpU8 byte;
    dcpU32 bits;
    dcpSize index;

    if (size > 4096)
    {
        size = 4096;
    }
    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) != DCP_OK)
    {
        return 0;
    }
    for (index = 0; index < 32; index++)
    {
        (void)DCP_BitInputReadBit(input, &bit);
        (void)DCP_BitInputReadByte(input, &byte);
        (void)DCP_BitInputReadBits(input, 17, &bits);
    }
    DCP_DestroyBitInput(input);
    return 0;
}
