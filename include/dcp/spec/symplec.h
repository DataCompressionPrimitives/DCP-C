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

typedef struct DCP_SymplecticResult DCP_SymplecticResult;

typedef double (*DCP_SymplecticAccelerationFn)(void *userData, dcpSize step, dcpSize dimension,
                                               const double *positions);

DCP_API DCP_Status DCP_SymplecticIntegratorSimulate(
    const double *initialPositions, const double *initialVelocities, dcpSize dimensions,
    dcpSize steps, double timeStep, DCP_SymplecticAccelerationFn acceleration, void *userData,
    const DCP_Allocator *allocator, DCP_SymplecticResult **resultOut);
DCP_API void DCP_SymplecticResultDestroy(DCP_SymplecticResult *result);
DCP_API DCP_Status DCP_SymplecticResultDimensions(const DCP_SymplecticResult *result,
                                                  dcpSize *dimensions);
DCP_API DCP_Status DCP_SymplecticResultPositions(const DCP_SymplecticResult *result,
                                                 double *positions);
DCP_API DCP_Status DCP_SymplecticResultVelocities(const DCP_SymplecticResult *result,
                                                  double *velocities);
DCP_API DCP_Status DCP_SymplecticResultInitialEnergy(const DCP_SymplecticResult *result,
                                                     double *energy);
DCP_API DCP_Status DCP_SymplecticResultFinalEnergy(const DCP_SymplecticResult *result,
                                                   double *energy);
DCP_API DCP_Status DCP_SymplecticResultInitialMomentum(const DCP_SymplecticResult *result,
                                                       double *momentum);
DCP_API DCP_Status DCP_SymplecticResultFinalMomentum(const DCP_SymplecticResult *result,
                                                     double *momentum);

DCP_END_EXTERN_C

#endif
