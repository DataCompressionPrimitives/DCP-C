#include <dcp/dcp.h>

int main(void)
{
    DCP_BitOutput *output;
    DCP_BitInput *input;
    dcpU64 value;

    if (DCP_CreateByteArrayBitOutput(&output, DCP_NULL) != DCP_OK)
    {
        return 1;
    }
    if (DCP_EliasGammaWrite(output, 42) != DCP_OK || DCP_BitOutputFlushBits(output) != DCP_OK)
    {
        DCP_DestroyBitOutput(output);
        return 1;
    }
    if (DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output), DCP_BitOutputSize(output)) !=
        DCP_OK)
    {
        DCP_DestroyBitOutput(output);
        return 1;
    }
    if (DCP_EliasGammaRead(input, &value) != DCP_OK || value != 42)
    {
        DCP_DestroyBitInput(input);
        DCP_DestroyBitOutput(output);
        return 1;
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    return 0;
}
