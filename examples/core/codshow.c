#include "exstream.h"

#include <stdio.h>
#include <string.h>

typedef struct EX_CodecEntry
{
    const char *name;
    EX_CodecEncodeFn encode;
    EX_CodecDecodeFn decode;
    void *userData;
} EX_CodecEntry;

static DCP_Status exHuffmanEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                                  void *userData)
{
    (void)userData;
    return DCP_HuffmanEncode(output, input, length);
}

static DCP_Status exHuffmanDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                                  void *userData)
{
    (void)userData;
    return DCP_HuffmanDecode(input, output, length);
}

static DCP_Status exCanonicalEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                                    void *userData)
{
    (void)userData;
    return DCP_CanonicalHuffmanEncode(output, input, length);
}

static DCP_Status exCanonicalDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                                    void *userData)
{
    (void)userData;
    return DCP_CanonicalHuffmanDecode(input, output, length);
}

static DCP_Status exRangeEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                                void *userData)
{
    (void)userData;
    return DCP_RangeEncode(output, input, length);
}

static DCP_Status exRangeDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                                void *userData)
{
    (void)userData;
    return DCP_RangeDecode(input, output, length);
}

static DCP_Status exLzEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                             void *userData)
{
    (void)userData;
    return DCP_LzEncode(output, input, length);
}

static DCP_Status exLzDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                             void *userData)
{
    (void)userData;
    return DCP_LzDecode(input, output, length);
}

static DCP_Status exLzwEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                              void *userData)
{
    (void)userData;
    return DCP_LzwEncode(output, input, length);
}

static DCP_Status exLzwDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                              void *userData)
{
    (void)userData;
    return DCP_LzwDecode(input, output, length);
}

static DCP_Status exBrotliEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                                 void *userData)
{
    (void)userData;
    return DCP_BrotliEncode(output, input, length);
}

static DCP_Status exBrotliDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                                 void *userData)
{
    (void)userData;
    return DCP_BrotliDecode(input, output, length);
}

static DCP_Status exSnappyEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                                 void *userData)
{
    (void)userData;
    return DCP_SnappyEncode(output, input, length);
}

static DCP_Status exSnappyDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                                 void *userData)
{
    (void)userData;
    return DCP_SnappyDecode(input, output, length);
}

static DCP_Status exZstdEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                               void *userData)
{
    (void)userData;
    return DCP_ZstdEncode(output, input, length);
}

static DCP_Status exZstdDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                               void *userData)
{
    (void)userData;
    return DCP_ZstdDecode(input, output, length);
}

static DCP_Status exTunstallEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                                   void *userData)
{
    (void)userData;
    return DCP_TunstallEncode(output, input, length, DCP_TUNSTALL_DEFAULT_CODE_BITS);
}

static DCP_Status exTunstallDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                                   void *userData)
{
    (void)userData;
    return DCP_TunstallDecode(input, output, length);
}

static DCP_Status exPpmEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                              void *userData)
{
    (void)userData;
    return DCP_PpmEncode(output, input, length);
}

static DCP_Status exPpmDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                              void *userData)
{
    (void)userData;
    return DCP_PpmDecode(input, output, length);
}

static DCP_Status exAcbEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                              void *userData)
{
    (void)userData;
    return DCP_AcbEncode(output, input, length);
}

static DCP_Status exAcbDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                              void *userData)
{
    (void)userData;
    return DCP_AcbDecode(input, output, length);
}

static DCP_Status exCtwEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                              void *userData)
{
    (void)userData;
    return DCP_CtwEncode(output, input, length, 8U);
}

static DCP_Status exCtwDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                              void *userData)
{
    (void)userData;
    return DCP_CtwDecode(input, output, length);
}

static DCP_Status exBpeEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                              void *userData)
{
    (void)userData;
    return DCP_BpeEncode(output, input, length);
}

static DCP_Status exBpeDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                              void *userData)
{
    (void)userData;
    return DCP_BpeDecode(input, output, length);
}

static DCP_Status exAnsEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                              void *userData)
{
    (void)userData;
    return DCP_AnsEncode(output, input, length);
}

static DCP_Status exAnsDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                              void *userData)
{
    (void)userData;
    return DCP_AnsDecode(input, output, length);
}

static DCP_Status exAdaptiveHuffmanEncode(DCP_BitOutput *output, DCP_BitInput *input,
                                          dcpSize length, void *userData)
{
    (void)userData;
    return DCP_AdaptiveHuffmanEncode(output, input, length);
}

static DCP_Status exAdaptiveHuffmanDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                          dcpSize length, void *userData)
{
    (void)userData;
    return DCP_AdaptiveHuffmanDecode(input, output, length);
}

static DCP_Status exInterleavedAnsEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize length,
                                         void *userData)
{
    (void)userData;
    return DCP_InterleavedAnsEncode(output, input, length, DCP_INTERLEAVED_ANS_DEFAULT_LANES);
}

static DCP_Status exInterleavedAnsDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize length,
                                         void *userData)
{
    (void)userData;
    return DCP_InterleavedAnsDecode(input, output, length, DCP_INTERLEAVED_ANS_DEFAULT_LANES);
}

static const EX_CodecEntry exCoreCodecs[] = {
    {"HuffmanCodec", exHuffmanEncode, exHuffmanDecode, DCP_NULL},
    {"CanonicalHuffmanCodec", exCanonicalEncode, exCanonicalDecode, DCP_NULL},
    {"RangeCodec", exRangeEncode, exRangeDecode, DCP_NULL},
    {"LzCodec", exLzEncode, exLzDecode, DCP_NULL},
    {"LzwCodec", exLzwEncode, exLzwDecode, DCP_NULL},
    {"BrotliCodec", exBrotliEncode, exBrotliDecode, DCP_NULL},
    {"SnappyCodec", exSnappyEncode, exSnappyDecode, DCP_NULL},
    {"ZstandardCodec", exZstdEncode, exZstdDecode, DCP_NULL}};

static const EX_CodecEntry exExtendedCodecs[] = {
    {"TunstallCodec", exTunstallEncode, exTunstallDecode, DCP_NULL},
    {"PpmCodec", exPpmEncode, exPpmDecode, DCP_NULL},
    {"AcbCodec", exAcbEncode, exAcbDecode, DCP_NULL},
    {"CtwCodec", exCtwEncode, exCtwDecode, DCP_NULL},
    {"BpeCodec", exBpeEncode, exBpeDecode, DCP_NULL},
    {"AnsCodec", exAnsEncode, exAnsDecode, DCP_NULL},
    {"AdaptiveHuffmanCodec", exAdaptiveHuffmanEncode, exAdaptiveHuffmanDecode, DCP_NULL},
    {"InterleavedAnsCodec", exInterleavedAnsEncode, exInterleavedAnsDecode, DCP_NULL}};

static int exRunCodec(const EX_CodecEntry *codec, const dcpU8 *input, dcpSize inputLength)
{
    EX_Buffer encoded;
    EX_Buffer decoded;
    DCP_Status status;
    int roundtrip;

    encoded.data = DCP_NULL;
    encoded.length = 0;
    decoded.data = DCP_NULL;
    decoded.length = 0;
    status = EX_StreamEncode(&encoded, codec->encode, codec->userData, input, inputLength);
    if (status == DCP_OK)
    {
        status = EX_StreamDecode(&decoded, codec->decode, codec->userData, encoded.data,
                                 encoded.length, inputLength);
    }
    roundtrip = 0;
    if (status == DCP_OK && decoded.length == inputLength &&
        (inputLength == 0 || memcmp(decoded.data, input, inputLength) == 0))
    {
        roundtrip = 1;
    }
    printf("%-24s %lu -> %lu bytes, roundtrip=%s\n", codec->name, (unsigned long)inputLength,
           (unsigned long)encoded.length, roundtrip ? "true" : "false");
    EX_BufferFree(&decoded);
    EX_BufferFree(&encoded);
    return status == DCP_OK ? (roundtrip ? 0 : 1) : 2;
}

int main(int argc, char **argv)
{
    static const char text[] = "Data compression primitives: streaming codecs, symbols and math. ";
    const EX_CodecEntry *codecs;
    dcpSize codecCount;
    dcpSize textLength;
    dcpSize inputLength;
    dcpSize repeat;
    dcpU8 *input;
    dcpSize index;
    int failures;
    int result;

    textLength = (dcpSize)strlen(text);
    inputLength = textLength * 120U;
    input = (dcpU8 *)DCP_AllocatorAllocate(DCP_DefaultAllocator(), inputLength);
    if (input == DCP_NULL)
    {
        return 1;
    }
    for (repeat = 0; repeat < 120U; repeat++)
    {
        memcpy(input + repeat * textLength, text, textLength);
    }

    codecs = exCoreCodecs;
    codecCount = sizeof(exCoreCodecs) / sizeof(exCoreCodecs[0]);
    if (argc > 1 && strcmp(argv[1], "extended") == 0)
    {
        codecs = exExtendedCodecs;
        codecCount = sizeof(exExtendedCodecs) / sizeof(exExtendedCodecs[0]);
    }

    failures = 0;
    for (index = 0; index < codecCount; index++)
    {
        result = exRunCodec(&codecs[index], input, inputLength);
        if (result != 0)
        {
            failures++;
        }
    }
    DCP_AllocatorDeallocate(DCP_DefaultAllocator(), input);
    return failures == 0 ? 0 : 1;
}
