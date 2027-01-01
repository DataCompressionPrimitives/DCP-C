/*!
 * @file dcp/spec/symplec.h
 * @brief Symplectic linear transform helpers.
 * @ingroup dcp_spec
 */

#ifndef DCP_SPEC_SYMPLECTIC_INTEGRATOR_H
#define DCP_SPEC_SYMPLECTIC_INTEGRATOR_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque symplectic simulation result.
 */
typedef struct DCP_SymplecticResult DCP_SymplecticResult;

/**
 * @brief Callback computing acceleration for a simulation step.
 */
typedef double (*DCP_SymplecticAccelerationFn)(void *userData, dcpSize step, dcpSize dimension,
                                               const double *positions);

/**
 * @brief Simulates a system with a symplectic integrator.
 * @param initialPositions Initial position coordinates.
 * @param initialVelocities Initial velocity coordinates.
 * @param dimensions Number of dimensions.
 * @param steps Number of simulation steps.
 * @param timeStep Integration time step.
 * @param acceleration Acceleration callback.
 * @param userData Context passed to acceleration.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @param resultOut Receives the simulation result.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymplecticIntegratorSimulate(
    const double *initialPositions, const double *initialVelocities, dcpSize dimensions,
    dcpSize steps, double timeStep, DCP_SymplecticAccelerationFn acceleration, void *userData,
    const DCP_Allocator *allocator, DCP_SymplecticResult **resultOut);
/**
 * @brief Destroys a symplectic simulation result.
 * @param result Result to destroy.
 */
DCP_API void DCP_SymplecticResultDestroy(DCP_SymplecticResult *result);
/**
 * @brief Returns the number of dimensions in a simulation result.
 * @param result Result to inspect.
 * @param dimensions Receives the dimension count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymplecticResultDimensions(const DCP_SymplecticResult *result,
                                                  dcpSize *dimensions);
/**
 * @brief Copies the final positions from a simulation result.
 * @param result Result to inspect.
 * @param positions Receives the final positions.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymplecticResultPositions(const DCP_SymplecticResult *result,
                                                 double *positions);
/**
 * @brief Copies the final velocities from a simulation result.
 * @param result Result to inspect.
 * @param velocities Receives the final velocities.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymplecticResultVelocities(const DCP_SymplecticResult *result,
                                                  double *velocities);
/**
 * @brief Returns the initial energy of a simulation.
 * @param result Result to inspect.
 * @param energy Receives the initial energy.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymplecticResultInitialEnergy(const DCP_SymplecticResult *result,
                                                     double *energy);
/**
 * @brief Returns the final energy of a simulation.
 * @param result Result to inspect.
 * @param energy Receives the final energy.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymplecticResultFinalEnergy(const DCP_SymplecticResult *result,
                                                   double *energy);
/**
 * @brief Returns the initial momentum of a simulation.
 * @param result Result to inspect.
 * @param momentum Receives the initial momentum.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymplecticResultInitialMomentum(const DCP_SymplecticResult *result,
                                                       double *momentum);
/**
 * @brief Returns the final momentum of a simulation.
 * @param result Result to inspect.
 * @param momentum Receives the final momentum.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_API DCP_Status DCP_SymplecticResultFinalMomentum(const DCP_SymplecticResult *result,
                                                     double *momentum);

DCP_END_EXTERN_C

#endif
