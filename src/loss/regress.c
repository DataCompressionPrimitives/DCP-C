#include "dcp/loss/regress.h"

#include "lossutil.h"

DCP_Status DCP_RegressionFitLinear(const double *values, dcpSize count, double *intercept,
                                   double *slope)
{
    double meanX;
    double meanY;
    double covariance;
    double varianceX;
    double dx;
    double fittedSlope;
    double fittedIntercept;
    dcpSize index;

    if ((values == DCP_NULL && count != 0) || intercept == DCP_NULL || slope == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    meanX = (double)count;
    meanX = (meanX - 1.0) / 2.0;
    meanY = 0.0;
    for (index = 0; index < count; index++)
    {
        meanY += values[index];
    }
    meanY = count == 0 ? 0.0 : meanY / (double)count;
    covariance = 0.0;
    varianceX = 0.0;
    for (index = 0; index < count; index++)
    {
        dx = (double)index - meanX;
        covariance += dx * (values[index] - meanY);
        varianceX += dx * dx;
    }
    fittedSlope = varianceX == 0.0 ? 0.0 : covariance / varianceX;
    fittedIntercept = meanY - fittedSlope * meanX;
    *intercept = fittedIntercept;
    *slope = fittedSlope;
    return DCP_OK;
}

DCP_Status DCP_RegressionWrite(DCP_BitOutput *output, const double *values, dcpSize count)
{
    double intercept;
    double slope;
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count > (dcpSize)0x7FFFFFFFU)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = DCP_RegressionFitLinear(values, count, &intercept, &slope);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossWriteInt32(output, (dcpI32)count);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossWriteDouble(output, intercept);
    if (status != DCP_OK)
    {
        return status;
    }
    return dcpLossWriteDouble(output, slope);
}

DCP_Status DCP_RegressionRead(DCP_BitInput *input, double *values, dcpSize capacity, dcpSize *count)
{
    dcpI32 rawCount;
    double intercept;
    double slope;
    dcpSize storedCount;
    dcpSize index;
    DCP_Status status;

    if (input == DCP_NULL || count == DCP_NULL || (values == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLossReadInt32(input, &rawCount);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossReadDouble(input, &intercept);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossReadDouble(input, &slope);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCount < 0)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    storedCount = (dcpSize)rawCount;
    if (storedCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < storedCount; index++)
    {
        values[index] = intercept + slope * (double)index;
    }
    *count = storedCount;
    return DCP_OK;
}
