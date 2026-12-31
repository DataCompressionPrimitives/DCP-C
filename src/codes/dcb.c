#include "dcp/codes/dcb.h"

#include "dcp/codes/brotli.h"
#include "internal/dict.h"

static const dcpU8 dcpDcbMagic[4] = {0xFFu, 0x44u, 0x43u, 0x42u};

DCP_Status DCP_DcbEncode(DCP_BitOutput *output, DCP_BitInput *input,
                         const DCP_SharedDictionaryHint *hint)
{
    return dcpDictionaryEncode(output, input, hint, DCP_BrotliEncode, dcpDcbMagic, 4u);
}

DCP_Status DCP_DcbDecode(DCP_BitInput *input, DCP_BitOutput *output,
                         const DCP_SharedDictionaryHint *hint)
{
    return dcpDictionaryDecode(input, output, hint, DCP_BrotliDecode, dcpDcbMagic, 4u);
}
