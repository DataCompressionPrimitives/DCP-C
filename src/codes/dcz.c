#include "dcp/codes/dcz.h"

#include "dcp/codes/zstd.h"
#include "internal/dict.h"

static const dcpU8 dcpDczMagic[8] = {0x5Eu, 0x2Au, 0x4Du, 0x18u, 0x20u, 0x00u, 0x00u, 0x00u};

DCP_Status DCP_DczEncode(DCP_BitOutput *output, DCP_BitInput *input,
                         const DCP_SharedDictionaryHint *hint)
{
    return dcpDictionaryEncode(output, input, hint, DCP_ZstdEncode, dcpDczMagic, 8u);
}

DCP_Status DCP_DczDecode(DCP_BitInput *input, DCP_BitOutput *output,
                         const DCP_SharedDictionaryHint *hint)
{
    return dcpDictionaryDecode(input, output, hint, DCP_ZstdDecode, dcpDczMagic, 8u);
}
