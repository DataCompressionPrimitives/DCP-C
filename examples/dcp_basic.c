#include "dcp/dcp.h"

#include <stdio.h>

int main(void)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU32 value;
    dcpU8 byte;
    dcpSize index;
    const dcpU8 *data;
    DCP_Status status;

    status = DCP_CreateByteArrayBitOutput(&output, DCP_NULL);
    if (status != DCP_OK)
    {
        return 1;
    }
    DCP_BitOutputWriteBits(output, 3, 5);
    DCP_BitOutputWriteBits(output, 10, 0x2AA);
    DCP_BitOutputFlushBits(output);

    data = DCP_BitOutputData(output);
    printf("encoded:");
    for (index = 0; index < DCP_BitOutputSize(output); index++)
    {
        printf(" %02X", (unsigned int)data[index]);
    }
    printf("\n");

    status = DCP_CreateByteArrayBitInput(&input, data, DCP_BitOutputSize(output));
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(output);
        return 1;
    }
    DCP_BitInputReadBits(input, 3, &value);
    printf("first three bits: %u\n", (unsigned int)value);
    DCP_BitInputReadByte(input, &byte);
    printf("next byte: %02X\n", (unsigned int)byte);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    return 0;
}
