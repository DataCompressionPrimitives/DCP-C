#include "dcp/codes/xform.h"

DCP_Status DCP_TransformValidate(const DCP_Transform *transform)
{
    if (transform == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (transform->forward == DCP_NULL || transform->inverse == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_OK;
}

DCP_Status DCP_TransformInit(DCP_Transform *transform, DCP_TransformForwardFn forward,
                             DCP_TransformInverseFn inverse, void *userData)
{
    if (transform == DCP_NULL || forward == DCP_NULL || inverse == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    transform->userData = userData;
    transform->forward = forward;
    transform->inverse = inverse;
    return DCP_OK;
}

DCP_Status DCP_CodecValidate(const DCP_Codec *codec)
{
    if (codec == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (codec->encode == DCP_NULL || codec->decode == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_OK;
}

DCP_Status DCP_CodecInit(DCP_Codec *codec, DCP_CodecEncodeFn encode, DCP_CodecDecodeFn decode,
                         void *userData)
{
    if (codec == DCP_NULL || encode == DCP_NULL || decode == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    codec->userData = userData;
    codec->encode = encode;
    codec->decode = decode;
    return DCP_OK;
}
