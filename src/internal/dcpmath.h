#ifndef DCP_INTERNAL_MATH_H
#define DCP_INTERNAL_MATH_H

/*
 * Local double-precision math helpers for the signal transforms.
 * They avoid a libm dependency.  sin/cos use quadrant reduction with
 * Cody-Waite pi/2 constants and Taylor polynomials on [-pi/4, pi/4];
 * sqrt uses Newton iteration.  Results are within a few units in the
 * last place of the platform double-precision libm for the argument
 * ranges used by the transforms.
 */

#include "dcp/types.h"

#define DCP_MATH_PI 3.14159265358979323846

double dcpMathSin(double x);
double dcpMathCos(double x);
void dcpMathSinCos(double x, double *sine, double *cosine);
double dcpMathSqrt(double x);

#endif
