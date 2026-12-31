#include "dcp/util/sha.h"

#include <string.h>

typedef struct DcpSha256Context
{
    dcpU32 state[8];
    dcpU64 bitCount;
    dcpU8 buffer[64];
    dcpSize bufferLength;
} DcpSha256Context;

static const dcpU32 dcpSha256Constants[64] = {
    0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U, 0x3956c25bU, 0x59f111f1U, 0x923f82a4U,
    0xab1c5ed5U, 0xd807aa98U, 0x12835b01U, 0x243185beU, 0x550c7dc3U, 0x72be5d74U, 0x80deb1feU,
    0x9bdc06a7U, 0xc19bf174U, 0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU, 0x2de92c6fU,
    0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU, 0x983e5152U, 0xa831c66dU, 0xb00327c8U, 0xbf597fc7U,
    0xc6e00bf3U, 0xd5a79147U, 0x06ca6351U, 0x14292967U, 0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU,
    0x53380d13U, 0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U, 0xa2bfe8a1U, 0xa81a664bU,
    0xc24b8b70U, 0xc76c51a3U, 0xd192e819U, 0xd6990624U, 0xf40e3585U, 0x106aa070U, 0x19a4c116U,
    0x1e376c08U, 0x2748774cU, 0x34b0bcb5U, 0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU, 0x682e6ff3U,
    0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U, 0x90befffaU, 0xa4506cebU, 0xbef9a3f7U,
    0xc67178f2U};

static dcpU32 dcpShaRotateRight(dcpU32 value, dcpU32 count)
{
    return (value >> count) | (value << (32 - count));
}

static void dcpShaTransform(DcpSha256Context *context, const dcpU8 *block)
{
    dcpU32 words[64];
    dcpU32 a;
    dcpU32 b;
    dcpU32 c;
    dcpU32 d;
    dcpU32 e;
    dcpU32 f;
    dcpU32 g;
    dcpU32 h;
    dcpU32 s0;
    dcpU32 s1;
    dcpU32 choice;
    dcpU32 majority;
    dcpU32 temp1;
    dcpU32 temp2;
    dcpSize index;

    for (index = 0; index < 16; index++)
    {
        words[index] = ((dcpU32)block[index * 4] << 24) | ((dcpU32)block[index * 4 + 1] << 16) |
                       ((dcpU32)block[index * 4 + 2] << 8) | (dcpU32)block[index * 4 + 3];
    }
    for (index = 16; index < 64; index++)
    {
        s0 = dcpShaRotateRight(words[index - 15], 7) ^ dcpShaRotateRight(words[index - 15], 18) ^
             (words[index - 15] >> 3);
        s1 = dcpShaRotateRight(words[index - 2], 17) ^ dcpShaRotateRight(words[index - 2], 19) ^
             (words[index - 2] >> 10);
        words[index] = words[index - 16] + s0 + words[index - 7] + s1;
    }
    a = context->state[0];
    b = context->state[1];
    c = context->state[2];
    d = context->state[3];
    e = context->state[4];
    f = context->state[5];
    g = context->state[6];
    h = context->state[7];
    for (index = 0; index < 64; index++)
    {
        s1 = dcpShaRotateRight(e, 6) ^ dcpShaRotateRight(e, 11) ^ dcpShaRotateRight(e, 25);
        choice = (e & f) ^ ((~e) & g);
        temp1 = h + s1 + choice + dcpSha256Constants[index] + words[index];
        s0 = dcpShaRotateRight(a, 2) ^ dcpShaRotateRight(a, 13) ^ dcpShaRotateRight(a, 22);
        majority = (a & b) ^ (a & c) ^ (b & c);
        temp2 = s0 + majority;
        h = g;
        g = f;
        f = e;
        e = d + temp1;
        d = c;
        c = b;
        b = a;
        a = temp1 + temp2;
    }
    context->state[0] += a;
    context->state[1] += b;
    context->state[2] += c;
    context->state[3] += d;
    context->state[4] += e;
    context->state[5] += f;
    context->state[6] += g;
    context->state[7] += h;
}

static void dcpShaInit(DcpSha256Context *context)
{
    context->state[0] = 0x6a09e667U;
    context->state[1] = 0xbb67ae85U;
    context->state[2] = 0x3c6ef372U;
    context->state[3] = 0xa54ff53aU;
    context->state[4] = 0x510e527fU;
    context->state[5] = 0x9b05688cU;
    context->state[6] = 0x1f83d9abU;
    context->state[7] = 0x5be0cd19U;
    context->bitCount = 0;
    context->bufferLength = 0;
}

static void dcpShaUpdate(DcpSha256Context *context, const dcpU8 *data, dcpSize length)
{
    dcpSize offset;

    context->bitCount += (dcpU64)length * 8;
    offset = 0;
    if (context->bufferLength != 0)
    {
        while (context->bufferLength < 64 && offset < length)
        {
            context->buffer[context->bufferLength] = data[offset];
            context->bufferLength++;
            offset++;
        }
        if (context->bufferLength == 64)
        {
            dcpShaTransform(context, context->buffer);
            context->bufferLength = 0;
        }
    }
    while (length - offset >= 64)
    {
        dcpShaTransform(context, data + offset);
        offset += 64;
    }
    while (offset < length)
    {
        context->buffer[context->bufferLength] = data[offset];
        context->bufferLength++;
        offset++;
    }
}

static void dcpShaFinal(DcpSha256Context *context, dcpU8 *digest)
{
    dcpU64 bitCount;
    dcpSize index;

    bitCount = context->bitCount;
    context->buffer[context->bufferLength] = 0x80;
    context->bufferLength++;
    if (context->bufferLength > 56)
    {
        while (context->bufferLength < 64)
        {
            context->buffer[context->bufferLength] = 0;
            context->bufferLength++;
        }
        dcpShaTransform(context, context->buffer);
        context->bufferLength = 0;
    }
    while (context->bufferLength < 56)
    {
        context->buffer[context->bufferLength] = 0;
        context->bufferLength++;
    }
    for (index = 0; index < 8; index++)
    {
        context->buffer[56 + index] = (dcpU8)((bitCount >> ((7 - index) * 8)) & (dcpU64)0xFF);
    }
    dcpShaTransform(context, context->buffer);
    for (index = 0; index < 8; index++)
    {
        digest[index * 4] = (dcpU8)((context->state[index] >> 24) & 0xFFU);
        digest[index * 4 + 1] = (dcpU8)((context->state[index] >> 16) & 0xFFU);
        digest[index * 4 + 2] = (dcpU8)((context->state[index] >> 8) & 0xFFU);
        digest[index * 4 + 3] = (dcpU8)(context->state[index] & 0xFFU);
    }
}

DCP_Status DCP_Sha256DigestRange(const dcpU8 *data, dcpSize dataLength, dcpSize offset,
                                 dcpSize length, dcpU8 *digest)
{
    DcpSha256Context context;
    const dcpU8 *slice;

    if (digest == DCP_NULL || (data == DCP_NULL && dataLength != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (offset > dataLength || length > dataLength - offset)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (data == DCP_NULL && length != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    slice = data;
    if (length != 0)
    {
        slice = data + offset;
    }
    dcpShaInit(&context);
    dcpShaUpdate(&context, slice, length);
    dcpShaFinal(&context, digest);
    return DCP_OK;
}

DCP_Status DCP_Sha256Digest(const dcpU8 *data, dcpSize length, dcpU8 *digest)
{
    if (digest == DCP_NULL || (data == DCP_NULL && length != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_Sha256DigestRange(data, length, 0, length, digest);
}

DCP_Status DCP_Sha256DigestStream(DCP_BitInput *input, dcpU64 length, dcpU8 *digest)
{
    DcpSha256Context context;
    dcpU8 buffer[256];
    dcpU64 remaining;
    dcpSize chunk;
    DCP_Status status;

    if (input == DCP_NULL || digest == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dcpShaInit(&context);
    remaining = length;
    while (remaining > 0)
    {
        chunk = (dcpSize)sizeof(buffer);
        if (remaining < (dcpU64)chunk)
        {
            chunk = (dcpSize)remaining;
        }
        status = DCP_BitInputReadBytes(input, buffer, chunk);
        if (status != DCP_OK)
        {
            return status;
        }
        dcpShaUpdate(&context, buffer, chunk);
        remaining -= (dcpU64)chunk;
    }
    dcpShaFinal(&context, digest);
    return DCP_OK;
}

DCP_Status DCP_Sha256Hex(const dcpU8 *digest, dcpSize digestLength, char *hex, dcpSize hexCapacity)
{
    static const char digits[] = "0123456789abcdef";
    dcpSize required;
    dcpSize index;
    dcpU8 value;

    if (digest == DCP_NULL || hex == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (digestLength > ((dcpSize)-1 - 1) / 2)
    {
        return DCP_ERROR_OVERFLOW;
    }
    required = digestLength * 2 + 1;
    if (hexCapacity < required)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < digestLength; index++)
    {
        value = digest[index];
        hex[index * 2] = digits[(value >> 4) & 0x0F];
        hex[index * 2 + 1] = digits[value & 0x0F];
    }
    hex[digestLength * 2] = '\0';
    return DCP_OK;
}

DCP_Status DCP_Sha256Matches(const dcpU8 *expected, const dcpU8 *actual, dcpSize length,
                             dcpBool *matches)
{
    dcpSize index;
    dcpU8 difference;

    if (expected == DCP_NULL || actual == DCP_NULL || matches == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    difference = 0;
    for (index = 0; index < length; index++)
    {
        difference = (dcpU8)(difference | (dcpU8)(expected[index] ^ actual[index]));
    }
    *matches = difference == 0 ? DCP_TRUE : DCP_FALSE;
    return DCP_OK;
}
