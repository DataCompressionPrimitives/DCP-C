#include "dcp/loss/polyq.h"

#include "dcp/loss/regress.h"
#include "lossutil.h"

static double dcpPolyPower(dcpSize base, dcpSize exponent)
{
    double result;
    dcpSize index;

    result = 1.0;
    for (index = 0; index < exponent; index++)
    {
        result *= (double)base;
    }
    return result;
}

DCP_Status DCP_PolynomialFit(const double *values, dcpSize count, dcpU32 degree,
                             double *coefficients, dcpSize capacity)
{
    dcpSize dimension;
    double matrix[9][10];
    dcpSize row;
    dcpSize column;
    dcpSize index;
    double sum;
    dcpSize pivot;
    dcpSize search;
    double divisor;
    double factor;
    dcpSize entry;
    dcpSize columnIndex;

    if ((values == DCP_NULL && count != 0) || coefficients == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (degree > 8U)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (capacity < (dcpSize)degree + 1)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    if (degree == 1U)
    {
        return DCP_RegressionFitLinear(values, count, &coefficients[0], &coefficients[1]);
    }
    dimension = (dcpSize)degree + 1;
    for (row = 0; row < dimension; row++)
    {
        for (column = 0; column < dimension; column++)
        {
            sum = 0.0;
            for (index = 0; index < count; index++)
            {
                sum += dcpPolyPower(index, row + column);
            }
            matrix[row][column] = sum;
        }
        sum = 0.0;
        for (index = 0; index < count; index++)
        {
            sum += values[index] * dcpPolyPower(index, row);
        }
        matrix[row][dimension] = sum;
    }
    for (columnIndex = 0; columnIndex < dimension; columnIndex++)
    {
        pivot = columnIndex;
        for (search = columnIndex + 1; search < dimension; search++)
        {
            if (dcpLossAbsDouble(matrix[search][columnIndex]) >
                dcpLossAbsDouble(matrix[pivot][columnIndex]))
            {
                pivot = search;
            }
        }
        if (dcpLossAbsDouble(matrix[pivot][columnIndex]) < 1e-12)
        {
            continue;
        }
        if (pivot != columnIndex)
        {
            for (entry = 0; entry <= dimension; entry++)
            {
                double temporary;
                temporary = matrix[columnIndex][entry];
                matrix[columnIndex][entry] = matrix[pivot][entry];
                matrix[pivot][entry] = temporary;
            }
        }
        divisor = matrix[columnIndex][columnIndex];
        for (entry = columnIndex; entry <= dimension; entry++)
        {
            matrix[columnIndex][entry] /= divisor;
        }
        for (row = 0; row < dimension; row++)
        {
            if (row == columnIndex)
            {
                continue;
            }
            factor = matrix[row][columnIndex];
            if (factor == 0.0)
            {
                continue;
            }
            for (entry = columnIndex; entry <= dimension; entry++)
            {
                matrix[row][entry] -= factor * matrix[columnIndex][entry];
            }
        }
    }
    for (index = 0; index < dimension; index++)
    {
        coefficients[index] = matrix[index][dimension];
    }
    return DCP_OK;
}

DCP_Status DCP_PolynomialEvaluate(const double *coefficients, dcpSize coefficientCount,
                                  dcpSize count, double *values)
{
    dcpSize index;
    dcpSize coefficientIndex;
    double value;
    double power;

    if (coefficients == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < count; index++)
    {
        value = 0.0;
        power = 1.0;
        for (coefficientIndex = 0; coefficientIndex < coefficientCount; coefficientIndex++)
        {
            value += coefficients[coefficientIndex] * power;
            power *= (double)index;
        }
        values[index] = value;
    }
    return DCP_OK;
}

DCP_Status DCP_PolynomialWrite(DCP_BitOutput *output, const double *values, dcpSize count,
                               dcpU32 degree)
{
    double coefficients[9];
    DCP_Status status;

    if (output == DCP_NULL || (values == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (degree > 8U)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count > (dcpSize)0x7FFFFFFFU)
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = DCP_PolynomialFit(values, count, degree, coefficients, (dcpSize)degree + 1);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossWriteInt32(output, (dcpI32)count);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossWriteInt32(output, (dcpI32)degree);
    if (status != DCP_OK)
    {
        return status;
    }
    return dcpLossWriteDoubles(output, coefficients, (dcpSize)degree + 1);
}

DCP_Status DCP_PolynomialRead(DCP_BitInput *input, double *values, dcpSize capacity, dcpSize *count)
{
    dcpI32 rawCount;
    dcpI32 rawDegree;
    dcpI32 rawCoefficientCount;
    dcpSize storedCount;
    double coefficients[9];
    dcpSize index;
    dcpSize coefficientIndex;
    double value;
    double power;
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
    status = dcpLossReadInt32(input, &rawDegree);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCount < 0 || rawDegree < 0 || rawDegree > 8)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = dcpLossReadInt32(input, &rawCoefficientCount);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCoefficientCount < 0 || rawCoefficientCount != rawDegree + 1)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    for (index = 0; index < (dcpSize)rawCoefficientCount; index++)
    {
        status = dcpLossReadDouble(input, &coefficients[index]);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    storedCount = (dcpSize)rawCount;
    if (storedCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < storedCount; index++)
    {
        value = 0.0;
        power = 1.0;
        for (coefficientIndex = 0; coefficientIndex < (dcpSize)rawCoefficientCount;
             coefficientIndex++)
        {
            value += coefficients[coefficientIndex] * power;
            power *= (double)index;
        }
        values[index] = value;
    }
    *count = storedCount;
    return DCP_OK;
}
