#include "dcp/dcp.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    static const dcpU8 input[] = {0x41, 0x41, 0x41, 0x42};
    DCP_BitOutput *encoded;
    DCP_BitOutput *decoded;
    DCP_BitInput *inputStream;
    dcpU8 output[sizeof(input)];

    if (DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) != DCP_OK)
    {
        return 1;
    }
    if (DCP_CreateByteArrayBitInput(&inputStream, input, sizeof(input)) != DCP_OK)
    {
        DCP_DestroyBitOutput(encoded);
        return 1;
    }
    if (DCP_RunLengthEncode(encoded, inputStream, sizeof(input)) != DCP_OK ||
        DCP_BitOutputFlushBits(encoded) != DCP_OK)
    {
        DCP_DestroyBitInput(inputStream);
        DCP_DestroyBitOutput(encoded);
        return 1;
    }
    DCP_DestroyBitInput(inputStream);
    printf("run-length encoded size: %u bytes\n", (unsigned int)DCP_BitOutputSize(encoded));

    if (DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) != DCP_OK)
    {
        DCP_DestroyBitOutput(encoded);
        return 1;
    }
    if (DCP_CreateByteArrayBitInput(&inputStream, DCP_BitOutputData(encoded),
                                    DCP_BitOutputSize(encoded)) != DCP_OK)
    {
        DCP_DestroyBitOutput(decoded);
        DCP_DestroyBitOutput(encoded);
        return 1;
    }
    if (DCP_RunLengthDecode(inputStream, decoded, sizeof(input)) != DCP_OK ||
        DCP_BitOutputFlushBits(decoded) != DCP_OK)
    {
        DCP_DestroyBitInput(inputStream);
        DCP_DestroyBitOutput(decoded);
        DCP_DestroyBitOutput(encoded);
        return 1;
    }
    if (DCP_BitOutputSize(decoded) != sizeof(input) ||
        memcmp(DCP_BitOutputData(decoded), input, sizeof(input)) != 0)
    {
        DCP_DestroyBitInput(inputStream);
        DCP_DestroyBitOutput(decoded);
        DCP_DestroyBitOutput(encoded);
        return 1;
    }
    DCP_DestroyBitInput(inputStream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
    printf("codec round trip OK\n");
    return 0;
}
