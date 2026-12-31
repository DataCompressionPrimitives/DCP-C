#include "../internal/dcpmath.h"

/* pi/2 split so that q * (halfPi1 + halfPi2 + halfPi3) is accurate. */
static const double dcpMathHalfPi1 = 1.57079632673412561417e+00;
static const double dcpMathHalfPi2 = 6.07710050650619224932e-11;
static const double dcpMathHalfPi3 = 2.02226624879595063154e-21;

void dcpMathSinCos(double x, double *sine, double *cosine)
{
    double qd;
    double r;
    double r2;
    double s;
    double c;
    double resultSin;
    double resultCos;
    dcpI64 q;
    dcpI64 quadrant;

    qd = x / (dcpMathHalfPi1 + dcpMathHalfPi2 + dcpMathHalfPi3);
    if (qd >= 0.0)
    {
        qd = qd + 0.5;
    }
    else
    {
        qd = qd - 0.5;
    }
    q = (dcpI64)qd;

    r = x - (double)q * dcpMathHalfPi1;
    r = r - (double)q * dcpMathHalfPi2;
    r = r - (double)q * dcpMathHalfPi3;

    r2 = r * r;
    s = r * (1.0 +
             r2 * (-1.0 / 6.0 +
                   r2 * (1.0 / 120.0 + r2 * (-1.0 / 5040.0 +
                                             r2 * (1.0 / 362880.0 +
                                                   r2 * (-1.0 / 39916800.0 +
                                                         r2 * (1.0 / 6227020800.0 +
                                                               r2 * (-1.0 / 1307674368000.0))))))));
    c = 1.0 + r2 * (-1.0 / 2.0 +
                    r2 * (1.0 / 24.0 +
                          r2 * (-1.0 / 720.0 +
                                r2 * (1.0 / 40320.0 + r2 * (-1.0 / 3628800.0 +
                                                            r2 * (1.0 / 479001600.0 +
                                                                  r2 * (-1.0 / 87178291200.0)))))));

    quadrant = q % 4;
    if (quadrant < 0)
    {
        quadrant += 4;
    }
    if (quadrant == 0)
    {
        resultSin = s;
        resultCos = c;
    }
    else if (quadrant == 1)
    {
        resultSin = c;
        resultCos = -s;
    }
    else if (quadrant == 2)
    {
        resultSin = -s;
        resultCos = -c;
    }
    else
    {
        resultSin = -c;
        resultCos = s;
    }
    if (sine != 0)
    {
        *sine = resultSin;
    }
    if (cosine != 0)
    {
        *cosine = resultCos;
    }
}

double dcpMathSin(double x)
{
    double s;
    double c;

    s = 0.0;
    c = 0.0;
    dcpMathSinCos(x, &s, &c);
    return s;
}

double dcpMathCos(double x)
{
    double s;
    double c;

    s = 0.0;
    c = 0.0;
    dcpMathSinCos(x, &s, &c);
    return c;
}

double dcpMathSqrt(double x)
{
    double y;
    dcpU32 iteration;

    if (x <= 0.0)
    {
        return 0.0;
    }
    y = x > 1.0 ? x : 1.0;
    for (iteration = 0; iteration < 80; iteration++)
    {
        y = 0.5 * (y + x / y);
    }
    return y;
}
