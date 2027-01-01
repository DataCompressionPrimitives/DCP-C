#include <dcp/dcp.h>

#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *text;
    dcpSize inputLength;
    dcpSize compressedLength;
    DCP_BitInput *input;
    DCP_BitOutput *encoded;
    DCP_BitOutput *decoded;
    DCP_Status status;

    text = "compression primitives";
    inputLength = (dcpSize)strlen(text);

    if (DCP_CreateByteArrayBitInput(&input, (const dcpU8 *)text, inputLength) != DCP_OK)
    {
        return 1;
    }
    if (DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) != DCP_OK)
    {
        DCP_DestroyBitInput(input);
        return 1;
    }
    status = DCP_HuffmanEncode(encoded, input, inputLength);
    DCP_DestroyBitInput(input);
    if (status != DCP_OK || DCP_BitOutputFlushBits(encoded) != DCP_OK)
    {
        DCP_DestroyBitOutput(encoded);
        return 1;
    }
    compressedLength = DCP_BitOutputSize(encoded);

    if (DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(encoded), compressedLength) != DCP_OK)
    {
        DCP_DestroyBitOutput(encoded);
        return 1;
    }
    if (DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) != DCP_OK)
    {
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(encoded);
        return 1;
    }
    status = DCP_HuffmanDecode(input, decoded, inputLength);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(encoded);
    if (status != DCP_OK || DCP_BitOutputFlushBits(decoded) != DCP_OK)
    {
        DCP_DestroyBitOutput(decoded);
        return 1;
    }
    if (DCP_BitOutputSize(decoded) != inputLength ||
        memcmp(DCP_BitOutputData(decoded), text, inputLength) != 0)
    {
        DCP_DestroyBitOutput(decoded);
        return 1;
    }
    DCP_DestroyBitOutput(decoded);

    printf("compression primitives: %u -> %u bytes\n", (unsigned int)inputLength,
           (unsigned int)compressedLength);
    return 0;
}
