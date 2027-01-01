/*!
 * @file dcp/codes/xform.h
 * @brief Byte and integer transform composition helpers.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_XFORM_H
#define DCP_CODES_XFORM_H

#include "../types.h"
#include "../status.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

typedef DCP_Status (*DCP_TransformForwardFn)(void *userData, DCP_BitOutput *output,
                                             DCP_BitInput *input, const void *hint);
typedef DCP_Status (*DCP_TransformInverseFn)(void *userData, DCP_BitOutput *output,
                                             DCP_BitInput *input, const void *hint);

typedef struct DCP_Transform
{
    void *userData;
    DCP_TransformForwardFn forward;
    DCP_TransformInverseFn inverse;
} DCP_Transform;

typedef DCP_Status (*DCP_CodecEncodeFn)(void *userData, DCP_BitOutput *output, DCP_BitInput *input,
                                        const void *hint);
typedef DCP_Status (*DCP_CodecDecodeFn)(void *userData, DCP_BitInput *input, DCP_BitOutput *output,
                                        const void *hint);

typedef struct DCP_Codec
{
    void *userData;
    DCP_CodecEncodeFn encode;
    DCP_CodecDecodeFn decode;
} DCP_Codec;

DCP_Status DCP_TransformInit(DCP_Transform *transform, DCP_TransformForwardFn forward,
                             DCP_TransformInverseFn inverse, void *userData);
DCP_Status DCP_TransformValidate(const DCP_Transform *transform);
DCP_Status DCP_CodecInit(DCP_Codec *codec, DCP_CodecEncodeFn encode, DCP_CodecDecodeFn decode,
                         void *userData);
DCP_Status DCP_CodecValidate(const DCP_Codec *codec);

DCP_END_EXTERN_C

#endif
