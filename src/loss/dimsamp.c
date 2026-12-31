#include "dcp/loss/dimsamp.h"

#include "lossutil.h"

DCP_Status DCP_DimSamplerSample(const double *points, dcpSize rows, dcpSize pointDimension,
                                const dcpSize *dimensions, dcpSize dimensionCount, double *sampled)
{
    dcpSize row;
    dcpSize column;
    dcpSize dimension;

    if (dimensions == DCP_NULL && dimensionCount != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((points == DCP_NULL && rows != 0 && dimensionCount != 0) ||
        (sampled == DCP_NULL && rows != 0 && dimensionCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (column = 0; column < dimensionCount; column++)
    {
        dimension = dimensions[column];
        if (dimension >= pointDimension)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    for (row = 0; row < rows; row++)
    {
        for (column = 0; column < dimensionCount; column++)
        {
            sampled[row * dimensionCount + column] =
                points[row * pointDimension + dimensions[column]];
        }
    }
    return DCP_OK;
}

DCP_Status DCP_DimSamplerWrite(DCP_BitOutput *output, const double *points, dcpSize rows,
                               dcpSize pointDimension, const dcpSize *dimensions,
                               dcpSize dimensionCount)
{
    dcpSize row;
    dcpSize column;
    dcpSize dimension;
    DCP_Status status;

    if (output == DCP_NULL || (points == DCP_NULL && rows != 0 && dimensionCount != 0) ||
        (dimensions == DCP_NULL && dimensionCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (rows > (dcpSize)0x7FFFFFFFU || dimensionCount > (dcpSize)0x7FFFFFFFU)
    {
        return DCP_ERROR_OVERFLOW;
    }
    for (column = 0; column < dimensionCount; column++)
    {
        dimension = dimensions[column];
        if (dimension >= pointDimension || dimension > (dcpSize)0x7FFFFFFFU)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    status = dcpLossWriteInt32(output, (dcpI32)rows);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossWriteInt32(output, (dcpI32)dimensionCount);
    if (status != DCP_OK)
    {
        return status;
    }
    for (column = 0; column < dimensionCount; column++)
    {
        status = dcpLossWriteInt32(output, (dcpI32)dimensions[column]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    for (row = 0; row < rows; row++)
    {
        for (column = 0; column < dimensionCount; column++)
        {
            status = dcpLossWriteDouble(output, points[row * pointDimension + dimensions[column]]);
            if (status != DCP_OK)
            {
                return status;
            }
        }
    }
    return DCP_OK;
}

DCP_Status DCP_DimSamplerRead(DCP_BitInput *input, double *sampled, dcpSize capacity,
                              dcpSize *rowsOut, dcpSize *columnsOut)
{
    dcpI32 rawRows;
    dcpI32 rawColumns;
    dcpI32 rawDimension;
    dcpSize rows;
    dcpSize columns;
    dcpSize total;
    dcpSize row;
    dcpSize column;
    DCP_Status status;

    if (input == DCP_NULL || rowsOut == DCP_NULL || columnsOut == DCP_NULL ||
        (sampled == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLossReadInt32(input, &rawRows);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossReadInt32(input, &rawColumns);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawRows < 0 || rawColumns < 0)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    rows = (dcpSize)rawRows;
    columns = (dcpSize)rawColumns;
    if (!dcpLossSizeMul(rows, columns, &total))
    {
        return DCP_ERROR_OVERFLOW;
    }
    for (column = 0; column < columns; column++)
    {
        status = dcpLossReadInt32(input, &rawDimension);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    if (total > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (row = 0; row < rows; row++)
    {
        for (column = 0; column < columns; column++)
        {
            status = dcpLossReadDouble(input, &sampled[row * columns + column]);
            if (status != DCP_OK)
            {
                return status;
            }
        }
    }
    *rowsOut = rows;
    *columnsOut = columns;
    return DCP_OK;
}

DCP_Status DCP_DimSamplerReadDimensions(DCP_BitInput *input, dcpSize *dimensions, dcpSize capacity,
                                        dcpSize *countOut)
{
    dcpI32 rawRows;
    dcpI32 rawColumns;
    dcpI32 rawDimension;
    dcpSize columns;
    dcpSize index;
    DCP_Status status;

    if (input == DCP_NULL || countOut == DCP_NULL || (dimensions == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLossReadInt32(input, &rawRows);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossReadInt32(input, &rawColumns);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawRows < 0 || rawColumns < 0)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    columns = (dcpSize)rawColumns;
    if (columns > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < columns; index++)
    {
        status = dcpLossReadInt32(input, &rawDimension);
        if (status != DCP_OK)
        {
            return status;
        }
        if (rawDimension < 0)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        dimensions[index] = (dcpSize)rawDimension;
    }
    *countOut = columns;
    return DCP_OK;
}

DCP_Status DCP_DimSamplerFlatten(const double *matrix, dcpSize rows, dcpSize columns, double *flat)
{
    dcpSize total;
    dcpSize index;

    if (!dcpLossSizeMul(rows, columns, &total))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if ((matrix == DCP_NULL || flat == DCP_NULL) && total != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < total; index++)
    {
        flat[index] = matrix[index];
    }
    return DCP_OK;
}
