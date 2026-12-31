#include "dcp/spec/predflt.h"

static dcpI64 dcpPredictAbs64(dcpI64 value)
{
    return value < 0 ? -value : value;
}

DCP_Status DCP_PredictiveFilterPaeth(dcpI32 left, dcpI32 up, dcpI32 upLeft, dcpI32 *prediction)
{
    dcpI64 estimate;
    dcpI64 leftDistance;
    dcpI64 upDistance;
    dcpI64 upLeftDistance;

    if (prediction == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    estimate = (dcpI64)left + (dcpI64)up - (dcpI64)upLeft;
    leftDistance = dcpPredictAbs64(estimate - (dcpI64)left);
    upDistance = dcpPredictAbs64(estimate - (dcpI64)up);
    upLeftDistance = dcpPredictAbs64(estimate - (dcpI64)upLeft);
    if (leftDistance <= upDistance && leftDistance <= upLeftDistance)
    {
        *prediction = left;
    }
    else if (upDistance <= upLeftDistance)
    {
        *prediction = up;
    }
    else
    {
        *prediction = upLeft;
    }
    return DCP_OK;
}

DCP_Status DCP_PredictiveFilterPredict(dcpI32 filter, dcpI32 left, dcpI32 up, dcpI32 upLeft,
                                       dcpI32 *prediction)
{
    dcpU32 sum;

    if (prediction == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    switch (filter)
    {
    case DCP_PREDICTIVE_FILTER_NONE:
        *prediction = 0;
        return DCP_OK;
    case DCP_PREDICTIVE_FILTER_SUB:
        *prediction = left;
        return DCP_OK;
    case DCP_PREDICTIVE_FILTER_UP:
        *prediction = up;
        return DCP_OK;
    case DCP_PREDICTIVE_FILTER_AVERAGE:
        sum = (dcpU32)left + (dcpU32)up;
        *prediction = (dcpI32)(sum >> 1);
        return DCP_OK;
    case DCP_PREDICTIVE_FILTER_PAETH:
        return DCP_PredictiveFilterPaeth(left, up, upLeft, prediction);
    default:
        return DCP_ERROR_INVALID_ARGUMENT;
    }
}

DCP_Status DCP_PredictiveFilterEncode(dcpI32 filter, dcpI32 value, dcpI32 left, dcpI32 up,
                                      dcpI32 upLeft, dcpU8 *encoded)
{
    dcpI32 prediction;
    DCP_Status status;

    if (encoded == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_PredictiveFilterPredict(filter, left, up, upLeft, &prediction);
    if (status != DCP_OK)
    {
        return status;
    }
    *encoded = (dcpU8)(((dcpU32)value - (dcpU32)prediction) & (dcpU32)0xFF);
    return DCP_OK;
}

DCP_Status DCP_PredictiveFilterDecode(dcpI32 filter, dcpU8 value, dcpI32 left, dcpI32 up,
                                      dcpI32 upLeft, dcpU8 *decoded)
{
    dcpI32 prediction;
    DCP_Status status;

    if (decoded == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_PredictiveFilterPredict(filter, left, up, upLeft, &prediction);
    if (status != DCP_OK)
    {
        return status;
    }
    *decoded = (dcpU8)(((dcpU32)value + (dcpU32)prediction) & (dcpU32)0xFF);
    return DCP_OK;
}
