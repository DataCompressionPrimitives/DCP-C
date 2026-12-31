#include "dcp/loss/eigsamp.h"

#include "lossutil.h"

typedef struct dcpEigenProjection
{
    dcpSize rows;
    dcpSize dimension;
    dcpSize components;
    double *mean;
    double *basis;
    double *projections;
} dcpEigenProjection;

static void dcpEigenFreeProjection(const DCP_Allocator *allocator, dcpEigenProjection *projection)
{
    DCP_AllocatorDeallocate(allocator, projection->mean);
    DCP_AllocatorDeallocate(allocator, projection->basis);
    DCP_AllocatorDeallocate(allocator, projection->projections);
    projection->mean = DCP_NULL;
    projection->basis = DCP_NULL;
    projection->projections = DCP_NULL;
}

static DCP_Status dcpEigenCompute(const double *data, dcpSize rows, dcpSize dimension,
                                  dcpSize components, const DCP_Allocator *allocator,
                                  dcpEigenProjection *projection)
{
    double *covariance;
    double *vector;
    double *next;
    dcpSize row;
    dcpSize first;
    dcpSize second;
    dcpSize dim;
    dcpSize component;
    dcpSize iteration;
    double centeredFirst;
    double sum;
    double norm;
    double eigenvalue;
    dcpSize total;

    projection->rows = 0;
    projection->dimension = 0;
    projection->components = 0;
    projection->mean = DCP_NULL;
    projection->basis = DCP_NULL;
    projection->projections = DCP_NULL;
    if (rows == 0)
    {
        return DCP_OK;
    }
    if (data == DCP_NULL || dimension == 0 || components > dimension)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpLossSizeMul(rows, dimension, &total) || total > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (!dcpLossSizeMul(dimension, dimension, &total) || total > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (!dcpLossSizeMul(rows, components, &total) || total > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (!dcpLossSizeMul(components, dimension, &total) || total > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    projection->rows = rows;
    projection->dimension = dimension;
    projection->components = components;
    projection->mean = (double *)DCP_AllocatorAllocate(allocator, dimension * sizeof(double));
    covariance = (double *)DCP_AllocatorAllocate(allocator, dimension * dimension * sizeof(double));
    vector = (double *)DCP_AllocatorAllocate(allocator, dimension * sizeof(double));
    next = (double *)DCP_AllocatorAllocate(allocator, dimension * sizeof(double));
    if (components != 0)
    {
        projection->basis =
            (double *)DCP_AllocatorAllocate(allocator, components * dimension * sizeof(double));
    }
    if (rows != 0 && components != 0)
    {
        projection->projections =
            (double *)DCP_AllocatorAllocate(allocator, rows * components * sizeof(double));
    }
    if (projection->mean == DCP_NULL || covariance == DCP_NULL || vector == DCP_NULL ||
        next == DCP_NULL || (components != 0 && projection->basis == DCP_NULL) ||
        (rows != 0 && components != 0 && projection->projections == DCP_NULL))
    {
        DCP_AllocatorDeallocate(allocator, covariance);
        DCP_AllocatorDeallocate(allocator, vector);
        DCP_AllocatorDeallocate(allocator, next);
        dcpEigenFreeProjection(allocator, projection);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (dim = 0; dim < dimension; dim++)
    {
        projection->mean[dim] = 0.0;
    }
    for (row = 0; row < rows; row++)
    {
        for (dim = 0; dim < dimension; dim++)
        {
            projection->mean[dim] += data[row * dimension + dim];
        }
    }
    for (dim = 0; dim < dimension; dim++)
    {
        projection->mean[dim] /= (double)rows;
    }
    for (first = 0; first < dimension * dimension; first++)
    {
        covariance[first] = 0.0;
    }
    for (row = 0; row < rows; row++)
    {
        for (first = 0; first < dimension; first++)
        {
            centeredFirst = data[row * dimension + first] - projection->mean[first];
            for (second = first; second < dimension; second++)
            {
                covariance[first * dimension + second] +=
                    centeredFirst * (data[row * dimension + second] - projection->mean[second]);
            }
        }
    }
    for (first = 0; first < dimension; first++)
    {
        for (second = first; second < dimension; second++)
        {
            covariance[first * dimension + second] /= (double)rows;
            covariance[second * dimension + first] = covariance[first * dimension + second];
        }
    }
    for (component = 0; component < components; component++)
    {
        for (dim = 0; dim < dimension; dim++)
        {
            vector[dim] = 0.0;
        }
        vector[component % dimension] = 1.0;
        for (iteration = 0; iteration < 64; iteration++)
        {
            for (dim = 0; dim < dimension; dim++)
            {
                sum = 0.0;
                for (second = 0; second < dimension; second++)
                {
                    sum += covariance[dim * dimension + second] * vector[second];
                }
                next[dim] = sum;
            }
            sum = 0.0;
            for (dim = 0; dim < dimension; dim++)
            {
                sum += next[dim] * next[dim];
            }
            norm = dcpLossSqrt(sum);
            if (norm < 1e-12)
            {
                for (dim = 0; dim < dimension; dim++)
                {
                    vector[dim] = 0.0;
                }
                break;
            }
            for (dim = 0; dim < dimension; dim++)
            {
                vector[dim] = next[dim] / norm;
            }
        }
        for (dim = 0; dim < dimension; dim++)
        {
            sum = 0.0;
            for (second = 0; second < dimension; second++)
            {
                sum += covariance[dim * dimension + second] * vector[second];
            }
            next[dim] = sum;
        }
        sum = 0.0;
        for (dim = 0; dim < dimension; dim++)
        {
            sum += vector[dim] * next[dim];
        }
        eigenvalue = sum;
        for (dim = 0; dim < dimension; dim++)
        {
            projection->basis[component * dimension + dim] = vector[dim];
        }
        for (first = 0; first < dimension; first++)
        {
            for (second = 0; second < dimension; second++)
            {
                covariance[first * dimension + second] -=
                    eigenvalue * vector[first] * vector[second];
            }
        }
    }
    if (components != 0)
    {
        for (row = 0; row < rows; row++)
        {
            for (component = 0; component < components; component++)
            {
                sum = 0.0;
                for (dim = 0; dim < dimension; dim++)
                {
                    sum += (data[row * dimension + dim] - projection->mean[dim]) *
                           projection->basis[component * dimension + dim];
                }
                projection->projections[row * components + component] = sum;
            }
        }
    }
    DCP_AllocatorDeallocate(allocator, covariance);
    DCP_AllocatorDeallocate(allocator, vector);
    DCP_AllocatorDeallocate(allocator, next);
    return DCP_OK;
}

DCP_Status DCP_EigenSamplerSample(const double *data, dcpSize rows, dcpSize dimension,
                                  dcpSize components, double *sampled)
{
    const DCP_Allocator *allocator;
    dcpEigenProjection projection;
    dcpSize row;
    dcpSize dim;
    dcpSize component;
    dcpSize total;
    DCP_Status status;

    if ((data == DCP_NULL && rows != 0) || (sampled == DCP_NULL && rows != 0 && dimension != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    allocator = DCP_DefaultAllocator();
    status = dcpEigenCompute(data, rows, dimension, components, allocator, &projection);
    if (status != DCP_OK)
    {
        return status;
    }
    if (projection.rows == 0)
    {
        return DCP_OK;
    }
    if (!dcpLossSizeMul(projection.rows, projection.dimension, &total))
    {
        dcpEigenFreeProjection(allocator, &projection);
        return DCP_ERROR_OVERFLOW;
    }
    for (row = 0; row < projection.rows; row++)
    {
        for (dim = 0; dim < projection.dimension; dim++)
        {
            sampled[row * projection.dimension + dim] = projection.mean[dim];
        }
        for (component = 0; component < projection.components; component++)
        {
            for (dim = 0; dim < projection.dimension; dim++)
            {
                sampled[row * projection.dimension + dim] +=
                    projection.projections[row * projection.components + component] *
                    projection.basis[component * projection.dimension + dim];
            }
        }
    }
    dcpEigenFreeProjection(allocator, &projection);
    return DCP_OK;
}

DCP_Status DCP_EigenSamplerWrite(DCP_BitOutput *output, const double *data, dcpSize rows,
                                 dcpSize dimension, dcpSize components)
{
    const DCP_Allocator *allocator;
    dcpEigenProjection projection;
    dcpSize row;
    dcpSize component;
    DCP_Status status;

    if (output == DCP_NULL || (data == DCP_NULL && rows != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    allocator = DCP_DefaultAllocator();
    status = dcpEigenCompute(data, rows, dimension, components, allocator, &projection);
    if (status != DCP_OK)
    {
        return status;
    }
    if (projection.rows > (dcpSize)0x7FFFFFFFU || projection.dimension > (dcpSize)0x7FFFFFFFU ||
        projection.components > (dcpSize)0x7FFFFFFFU)
    {
        dcpEigenFreeProjection(allocator, &projection);
        return DCP_ERROR_OVERFLOW;
    }
    status = dcpLossWriteInt32(output, (dcpI32)projection.rows);
    if (status == DCP_OK)
    {
        status = dcpLossWriteInt32(output, (dcpI32)projection.dimension);
    }
    if (status == DCP_OK)
    {
        status = dcpLossWriteInt32(output, (dcpI32)projection.components);
    }
    if (status == DCP_OK && !(projection.rows == 0 && projection.dimension == 0))
    {
        status = dcpLossWriteDoubles(output, projection.mean, projection.dimension);
        if (status == DCP_OK)
        {
            for (component = 0; component < projection.components; component++)
            {
                status =
                    dcpLossWriteDoubles(output, projection.basis + component * projection.dimension,
                                        projection.dimension);
                if (status != DCP_OK)
                {
                    break;
                }
            }
        }
        if (status == DCP_OK)
        {
            for (row = 0; row < projection.rows; row++)
            {
                if (projection.components == 0)
                {
                    status = dcpLossWriteDoubles(output, DCP_NULL, 0);
                }
                else
                {
                    status = dcpLossWriteDoubles(
                        output, projection.projections + row * projection.components,
                        projection.components);
                }
                if (status != DCP_OK)
                {
                    break;
                }
            }
        }
    }
    dcpEigenFreeProjection(allocator, &projection);
    return status;
}

DCP_Status DCP_EigenSamplerRead(DCP_BitInput *input, double *data, dcpSize capacity,
                                dcpSize *rowsOut, dcpSize *columnsOut)
{
    dcpI32 rawRows;
    dcpI32 rawDimension;
    dcpI32 rawComponents;
    dcpSize rows;
    dcpSize dimension;
    dcpSize components;
    dcpSize total;
    const DCP_Allocator *allocator;
    double *mean;
    double *basis;
    double *projections;
    dcpSize row;
    dcpSize dim;
    dcpSize component;
    DCP_Status status;

    if (input == DCP_NULL || rowsOut == DCP_NULL || columnsOut == DCP_NULL ||
        (data == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLossReadInt32(input, &rawRows);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossReadInt32(input, &rawDimension);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossReadInt32(input, &rawComponents);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawRows == 0 && rawDimension == 0)
    {
        *rowsOut = 0;
        *columnsOut = 0;
        return DCP_OK;
    }
    if (rawRows < 0 || rawDimension < 1 || rawComponents < 0 || rawComponents > rawDimension)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    rows = (dcpSize)rawRows;
    dimension = (dcpSize)rawDimension;
    components = (dcpSize)rawComponents;
    if (!dcpLossSizeMul(rows, dimension, &total))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (total > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    if (dimension > ((dcpSize)-1) / sizeof(double) ||
        (components != 0 && (!dcpLossSizeMul(components, dimension, &total) ||
                             total > ((dcpSize)-1) / sizeof(double))) ||
        (components != 0 && rows != 0 &&
         (!dcpLossSizeMul(rows, components, &total) || total > ((dcpSize)-1) / sizeof(double))))
    {
        return DCP_ERROR_OVERFLOW;
    }
    allocator = DCP_DefaultAllocator();
    mean = (double *)DCP_AllocatorAllocate(allocator, dimension * sizeof(double));
    basis = DCP_NULL;
    projections = DCP_NULL;
    if (components != 0)
    {
        basis = (double *)DCP_AllocatorAllocate(allocator, components * dimension * sizeof(double));
    }
    if (components != 0 && rows != 0)
    {
        projections =
            (double *)DCP_AllocatorAllocate(allocator, rows * components * sizeof(double));
    }
    if (mean == DCP_NULL || (components != 0 && basis == DCP_NULL) ||
        (components != 0 && rows != 0 && projections == DCP_NULL))
    {
        DCP_AllocatorDeallocate(allocator, mean);
        DCP_AllocatorDeallocate(allocator, basis);
        DCP_AllocatorDeallocate(allocator, projections);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = dcpLossReadDoublesFixed(input, mean, dimension);
    if (status == DCP_OK)
    {
        for (component = 0; component < components; component++)
        {
            status = dcpLossReadDoublesFixed(input, basis + component * dimension, dimension);
            if (status != DCP_OK)
            {
                break;
            }
        }
    }
    if (status == DCP_OK)
    {
        for (row = 0; row < rows; row++)
        {
            if (components == 0)
            {
                status = dcpLossReadDoublesFixed(input, DCP_NULL, 0);
            }
            else
            {
                status = dcpLossReadDoublesFixed(input, projections + row * components, components);
            }
            if (status != DCP_OK)
            {
                break;
            }
        }
    }
    if (status == DCP_OK)
    {
        for (row = 0; row < rows; row++)
        {
            for (dim = 0; dim < dimension; dim++)
            {
                data[row * dimension + dim] = mean[dim];
            }
            for (component = 0; component < components; component++)
            {
                for (dim = 0; dim < dimension; dim++)
                {
                    data[row * dimension + dim] += projections[row * components + component] *
                                                   basis[component * dimension + dim];
                }
            }
        }
    }
    DCP_AllocatorDeallocate(allocator, mean);
    DCP_AllocatorDeallocate(allocator, basis);
    DCP_AllocatorDeallocate(allocator, projections);
    if (status != DCP_OK)
    {
        return status;
    }
    *rowsOut = rows;
    *columnsOut = dimension;
    return DCP_OK;
}
