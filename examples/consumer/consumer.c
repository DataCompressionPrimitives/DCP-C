#include <dcp/dcp.h>

#include <stdio.h>

int main(void)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 decoded;
    dcpU32 sizeInBits;
    DCP_Status status;

    status = DCP_CreateByteArrayBitOutput(&output, DCP_NULL);
    if (status != DCP_OK)
    {
        return 1;
    }
    status = DCP_EliasGammaWrite(output, 42);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputFlushBits(output);
    }
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(output);
        return 1;
    }

    status = DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                         DCP_BitOutputSize(output));
    if (status != DCP_OK)
    {
        DCP_DestroyBitOutput(output);
        return 1;
    }
    status = DCP_EliasGammaRead(input, &decoded);
    if (status != DCP_OK || decoded != 42)
    {
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(output);
        return 1;
    }
    if (DCP_EliasGammaSize(decoded, &sizeInBits) != DCP_OK)
    {
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(output);
        return 1;
    }
    printf("consumer link OK: EliasGamma(42) uses %u bits\n", (unsigned int)sizeInBits);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    return 0;
}
