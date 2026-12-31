#ifndef DCP_INTERNAL_DICT_H
#define DCP_INTERNAL_DICT_H

#include "dcp/types.h"
#include "dcp/status.h"
#include "dcp/io/bitin.h"
#include "dcp/io/bitout.h"
#include "dcp/codes/dict.h"

typedef DCP_Status (*DCP_DictionaryEncodeFn)(DCP_BitOutput *output, DCP_BitInput *input,
                                             dcpSize inputLength);
typedef DCP_Status (*DCP_DictionaryDecodeFn)(DCP_BitInput *input, DCP_BitOutput *output,
                                             dcpSize outputLength);

DCP_Status dcpDictionaryEncode(DCP_BitOutput *output, DCP_BitInput *input,
                               const DCP_SharedDictionaryHint *hint, DCP_DictionaryEncodeFn encode,
                               const dcpU8 *magic, dcpSize magicLength);
DCP_Status dcpDictionaryDecode(DCP_BitInput *input, DCP_BitOutput *output,
                               const DCP_SharedDictionaryHint *hint, DCP_DictionaryDecodeFn decode,
                               const dcpU8 *magic, dcpSize magicLength);

#endif
