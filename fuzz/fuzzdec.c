#include "dcp/dcp.h"

#include <stddef.h>
#include <stdint.h>

static void fuzzOneDecode(DCP_Status (*decode)(DCP_BitInput *, DCP_BitOutput *, dcpSize),
                          const uint8_t *data, size_t size, dcpSize hint)
{
    DCP_BitInput *input;
    DCP_BitOutput *output;
    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) != DCP_OK)
    {
        return;
    }
    if (DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK)
    {
        (void)decode(input, output, hint);
        DCP_DestroyBitOutput(output);
    }
    DCP_DestroyBitInput(input);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    dcpSize hint;
    dcpU8 buffer[256];
    dcpSize index;
    dcpU64 count;
    DCP_BitInput *input;
    DCP_BitOutput *output;
    dcpI64 values[16];

    if (size > 1024)
    {
        size = 1024;
    }
    if (size == 0)
    {
        return 0;
    }
    hint = (dcpSize)(data[0] % 64U);
    if (size > 1)
    {
        for (index = 0; index < 256U; index++)
        {
            buffer[index] = data[(size_t)(1U + (index % (dcpSize)(size - 1)))];
        }
    }
    fuzzOneDecode(DCP_RunLengthDecode, data, size, hint);
    fuzzOneDecode(DCP_MoveToFrontDecode, data, size, hint);
    fuzzOneDecode(DCP_StreamDeltaDecode, data, size, hint);
    fuzzOneDecode(DCP_HuffmanDecode, data, size, hint);
    fuzzOneDecode(DCP_CanonicalHuffmanDecode, data, size, hint);
    fuzzOneDecode(DCP_BurrowsWheelerDecode, data, size, hint);
    fuzzOneDecode(DCP_LzDecode, data, size, hint);
    fuzzOneDecode(DCP_LzwDecode, data, size, hint);
    fuzzOneDecode(DCP_BpeDecode, data, size, hint);
    fuzzOneDecode(DCP_ArithmeticDecode, data, size, hint);
    fuzzOneDecode(DCP_RangeDecode, data, size, hint);
    fuzzOneDecode(DCP_AnsDecode, data, size, hint);
    (void)buffer;
    if (DCP_CreateByteArrayBitInput(&input, data, (dcpSize)size) == DCP_OK)
    {
        count = 0;
        (void)DCP_DeltaRead(input, 16, values, 16, &count);
        DCP_DestroyBitInput(input);
    }
    if (DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK)
    {
        DCP_DestroyBitOutput(output);
    }
    return 0;
}
