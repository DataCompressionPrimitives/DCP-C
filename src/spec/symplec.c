#include "dcp/spec/symplec.h"

#include <float.h>

struct DCP_SymplecticResult
{
    const DCP_Allocator *allocator;
    dcpSize dimensions;
    double *positions;
    double *velocities;
    double initialEnergy;
    double finalEnergy;
    double initialMomentum;
    double finalMomentum;
};

static DCP_Status dcpSymplecticSelectAllocator(const DCP_Allocator *requested,
                                               const DCP_Allocator **selected)
{
    const DCP_Allocator *choice;

    if (selected == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    choice = requested;
    if (choice == DCP_NULL)
    {
        choice = DCP_DefaultAllocator();
    }
    if (choice == DCP_NULL || choice->allocate == DCP_NULL || choice->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *selected = choice;
    return DCP_OK;
}

static double dcpSymplecticKinetic(const double *velocities, dcpSize dimensions)
{
    double energy;
    dcpSize dimension;

    energy = 0.0;
    for (dimension = 0; dimension < dimensions; dimension++)
    {
        energy += 0.5 * velocities[dimension] * velocities[dimension];
    }
    return energy;
}

static double dcpSymplecticPotential(const double *positions, dcpSize dimensions,
                                     DCP_SymplecticAccelerationFn acceleration, void *userData,
                                     dcpSize step)
{
    double energy;
    dcpSize dimension;
    double force;

    energy = 0.0;
    for (dimension = 0; dimension < dimensions; dimension++)
    {
        force = acceleration(userData, step, dimension, positions);
        energy += -0.5 * positions[dimension] * force;
    }
    return energy;
}

static double dcpSymplecticMomentum(const double *velocities, dcpSize dimensions)
{
    double momentum;
    dcpSize dimension;

    momentum = 0.0;
    for (dimension = 0; dimension < dimensions; dimension++)
    {
        momentum += velocities[dimension];
    }
    return momentum;
}

DCP_Status DCP_SymplecticIntegratorSimulate(const double *initialPositions,
                                            const double *initialVelocities, dcpSize dimensions,
                                            dcpSize steps, double timeStep,
                                            DCP_SymplecticAccelerationFn acceleration,
                                            void *userData, const DCP_Allocator *allocator,
                                            DCP_SymplecticResult **resultOut)
{
    const DCP_Allocator *selected;
    DCP_SymplecticResult *result;
    dcpSize index;
    dcpSize step;
    dcpSize dimension;
    DCP_Status status;

    if (resultOut == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *resultOut = DCP_NULL;
    if (initialPositions == DCP_NULL || initialVelocities == DCP_NULL || acceleration == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!(timeStep > 0.0) || !(timeStep <= DBL_MAX))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (dimensions > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = dcpSymplecticSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    result = (DCP_SymplecticResult *)DCP_AllocatorAllocate(selected, sizeof(DCP_SymplecticResult));
    if (result == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    result->allocator = selected;
    result->dimensions = dimensions;
    result->positions = DCP_NULL;
    result->velocities = DCP_NULL;
    result->initialEnergy = 0.0;
    result->finalEnergy = 0.0;
    result->initialMomentum = 0.0;
    result->finalMomentum = 0.0;
    if (dimensions != 0)
    {
        result->positions = (double *)DCP_AllocatorAllocate(selected, dimensions * sizeof(double));
        if (result->positions == DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, result);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        result->velocities = (double *)DCP_AllocatorAllocate(selected, dimensions * sizeof(double));
        if (result->velocities == DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, result->positions);
            DCP_AllocatorDeallocate(selected, result);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
        for (index = 0; index < dimensions; index++)
        {
            result->positions[index] = initialPositions[index];
            result->velocities[index] = initialVelocities[index];
        }
    }
    result->initialEnergy =
        dcpSymplecticKinetic(result->velocities, dimensions) +
        dcpSymplecticPotential(result->positions, dimensions, acceleration, userData, 0);
    result->initialMomentum = dcpSymplecticMomentum(result->velocities, dimensions);
    for (step = 0; step < steps; step++)
    {
        for (dimension = 0; dimension < dimensions; dimension++)
        {
            result->velocities[dimension] +=
                acceleration(userData, step, dimension, result->positions) * timeStep;
        }
        for (dimension = 0; dimension < dimensions; dimension++)
        {
            result->positions[dimension] += result->velocities[dimension] * timeStep;
        }
    }
    result->finalEnergy =
        dcpSymplecticKinetic(result->velocities, dimensions) +
        dcpSymplecticPotential(result->positions, dimensions, acceleration, userData, steps);
    result->finalMomentum = dcpSymplecticMomentum(result->velocities, dimensions);
    *resultOut = result;
    return DCP_OK;
}

void DCP_SymplecticResultDestroy(DCP_SymplecticResult *result)
{
    if (result == DCP_NULL)
    {
        return;
    }
    if (result->positions != DCP_NULL)
    {
        DCP_AllocatorDeallocate(result->allocator, result->positions);
    }
    if (result->velocities != DCP_NULL)
    {
        DCP_AllocatorDeallocate(result->allocator, result->velocities);
    }
    DCP_AllocatorDeallocate(result->allocator, result);
}

DCP_Status DCP_SymplecticResultDimensions(const DCP_SymplecticResult *result, dcpSize *dimensions)
{
    if (result == DCP_NULL || dimensions == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *dimensions = result->dimensions;
    return DCP_OK;
}

DCP_Status DCP_SymplecticResultPositions(const DCP_SymplecticResult *result, double *positions)
{
    dcpSize index;

    if (result == DCP_NULL || (positions == DCP_NULL && result->dimensions != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < result->dimensions; index++)
    {
        positions[index] = result->positions[index];
    }
    return DCP_OK;
}

DCP_Status DCP_SymplecticResultVelocities(const DCP_SymplecticResult *result, double *velocities)
{
    dcpSize index;

    if (result == DCP_NULL || (velocities == DCP_NULL && result->dimensions != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < result->dimensions; index++)
    {
        velocities[index] = result->velocities[index];
    }
    return DCP_OK;
}

DCP_Status DCP_SymplecticResultInitialEnergy(const DCP_SymplecticResult *result, double *energy)
{
    if (result == DCP_NULL || energy == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *energy = result->initialEnergy;
    return DCP_OK;
}

DCP_Status DCP_SymplecticResultFinalEnergy(const DCP_SymplecticResult *result, double *energy)
{
    if (result == DCP_NULL || energy == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *energy = result->finalEnergy;
    return DCP_OK;
}

DCP_Status DCP_SymplecticResultInitialMomentum(const DCP_SymplecticResult *result, double *momentum)
{
    if (result == DCP_NULL || momentum == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *momentum = result->initialMomentum;
    return DCP_OK;
}

DCP_Status DCP_SymplecticResultFinalMomentum(const DCP_SymplecticResult *result, double *momentum)
{
    if (result == DCP_NULL || momentum == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *momentum = result->finalMomentum;
    return DCP_OK;
}
