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

/**
 * @brief Forward transform callback function type.
 */
typedef DCP_Status (*DCP_TransformForwardFn)(void *userData, DCP_BitOutput *output,
                                             DCP_BitInput *input, const void *hint);
/**
 * @brief Inverse transform callback function type.
 */
typedef DCP_Status (*DCP_TransformInverseFn)(void *userData, DCP_BitOutput *output,
                                             DCP_BitInput *input, const void *hint);

/**
 * @brief Pair of forward and inverse transform callbacks.
 */
typedef struct DCP_Transform
{
    void *userData;
    DCP_TransformForwardFn forward;
    DCP_TransformInverseFn inverse;
} DCP_Transform;

/**
 * @brief Codec encode callback function type.
 */
typedef DCP_Status (*DCP_CodecEncodeFn)(void *userData, DCP_BitOutput *output, DCP_BitInput *input,
                                        const void *hint);
/**
 * @brief Codec decode callback function type.
 */
typedef DCP_Status (*DCP_CodecDecodeFn)(void *userData, DCP_BitInput *input, DCP_BitOutput *output,
                                        const void *hint);

/**
 * @brief Pair of encode and decode callbacks.
 */
typedef struct DCP_Codec
{
    void *userData;
    DCP_CodecEncodeFn encode;
    DCP_CodecDecodeFn decode;
} DCP_Codec;

/**
 * @brief Initializes transform callbacks.
 * @param transform Transform to initialize.
 * @param forward Forward callback.
 * @param inverse Inverse callback.
 * @param userData Context passed to callbacks.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TransformInit(DCP_Transform *transform, DCP_TransformForwardFn forward,
                             DCP_TransformInverseFn inverse, void *userData);
/**
 * @brief Checks that a transform has both callbacks.
 * @param transform Transform to validate.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_TransformValidate(const DCP_Transform *transform);
/**
 * @brief Initializes codec callbacks.
 * @param codec Codec to initialize.
 * @param encode Encode callback.
 * @param decode Decode callback.
 * @param userData Context passed to callbacks.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CodecInit(DCP_Codec *codec, DCP_CodecEncodeFn encode, DCP_CodecDecodeFn decode,
                         void *userData);
/**
 * @brief Checks that a codec has both callbacks.
 * @param codec Codec to validate.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CodecValidate(const DCP_Codec *codec);

DCP_END_EXTERN_C

#endif
