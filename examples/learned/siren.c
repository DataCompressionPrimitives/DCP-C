#include "dcp/dcp.h"

#include <stdio.h>

#define SIREN_HIDDEN 16
#define SIREN_EPOCHS 1500
#define SIREN_LEARNING_RATE 0.05
#define SIREN_TRAIN_SAMPLES 65
#define SIREN_PI 3.14159265358979323846

typedef struct SirenModel
{
    dcpI8 inputWeights[SIREN_HIDDEN];
    dcpI8 inputBiases[SIREN_HIDDEN];
    dcpI8 outputWeights[SIREN_HIDDEN];
    double initialLoss;
    double finalLoss;
} SirenModel;

static dcpI64 sirenRoundI64(double value)
{
    double shifted;
    dcpI64 truncated;

    if (!(value == value))
    {
        return 0;
    }
    shifted = value + 0.5;
    if (shifted >= 9223372036854775808.0)
    {
        return DCP_I64_MAX;
    }
    if (shifted <= -9223372036854775808.0)
    {
        return DCP_I64_MIN;
    }
    truncated = (dcpI64)shifted;
    if (shifted >= 0.0)
    {
        return truncated;
    }
    if ((double)truncated == shifted)
    {
        return truncated;
    }
    return truncated - 1;
}

static void sirenSinCos(double x, double *sine, double *cosine)
{
    static const double halfPi1 = 1.57079632673412561417e+00;
    static const double halfPi2 = 6.07710050650619224932e-11;
    static const double halfPi3 = 2.02226624879595063154e-21;
    double qd;
    double r;
    double r2;
    double s;
    double c;
    double resultSin;
    double resultCos;
    dcpI64 q;
    dcpI64 quadrant;

    qd = x / (halfPi1 + halfPi2 + halfPi3);
    if (qd >= 0.0)
    {
        qd = qd + 0.5;
    }
    else
    {
        qd = qd - 0.5;
    }
    q = (dcpI64)qd;
    r = x - (double)q * halfPi1;
    r = r - (double)q * halfPi2;
    r = r - (double)q * halfPi3;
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
    *sine = resultSin;
    *cosine = resultCos;
}

static double sirenSin(double x)
{
    double s;
    double c;

    s = 0.0;
    c = 0.0;
    sirenSinCos(x, &s, &c);
    return s;
}

static double sirenCos(double x)
{
    double s;
    double c;

    s = 0.0;
    c = 0.0;
    sirenSinCos(x, &s, &c);
    return c;
}

static dcpI8 sirenQuantize(double value)
{
    double clamped;
    double scaled;
    dcpI64 rounded;

    clamped = value;
    if (clamped < -1.5)
    {
        clamped = -1.5;
    }
    if (clamped > 1.5)
    {
        clamped = 1.5;
    }
    scaled = (clamped + 1.5) / 3.0 * 255.0 - 128.0;
    rounded = sirenRoundI64(scaled);
    return (dcpI8)rounded;
}

static double sirenDequantize(dcpI8 value)
{
    dcpU32 byteValue;

    byteValue = (dcpU32)(dcpU8)value;
    return (((double)byteValue + 128.0) / 255.0) * 3.0 - 1.5;
}

static double sirenLoss(const double *inputWeights, const double *inputBiases,
                        const double *outputWeights, const double *inputs, const double *targets)
{
    double loss;
    double prediction;
    double preActivation;
    double error;
    double sine;
    double cosine;
    dcpSize sample;
    dcpSize neuron;

    loss = 0.0;
    for (sample = 0; sample < (dcpSize)SIREN_TRAIN_SAMPLES; sample++)
    {
        prediction = 0.0;
        for (neuron = 0; neuron < (dcpSize)SIREN_HIDDEN; neuron++)
        {
            preActivation = inputWeights[neuron] * inputs[sample] + inputBiases[neuron];
            sirenSinCos(preActivation, &sine, &cosine);
            prediction += outputWeights[neuron] * sine;
        }
        error = prediction - targets[sample];
        loss += error * error;
    }
    return loss / (double)SIREN_TRAIN_SAMPLES;
}

static void sirenTrain(SirenModel *model)
{
    double inputWeights[SIREN_HIDDEN];
    double inputBiases[SIREN_HIDDEN];
    double outputWeights[SIREN_HIDDEN];
    double inputs[SIREN_TRAIN_SAMPLES];
    double targets[SIREN_TRAIN_SAMPLES];
    double inputGradient[SIREN_HIDDEN];
    double biasGradient[SIREN_HIDDEN];
    double outputGradient[SIREN_HIDDEN];
    double activations[SIREN_HIDDEN];
    double cosActivations[SIREN_HIDDEN];
    dcpSize neuron;
    dcpSize sample;
    dcpSize epoch;
    double initialLoss;
    double finalLoss;
    double x;
    double prediction;
    double preActivation;
    double sine;
    double cosine;
    double error;
    double derivative;
    double scale;

    for (neuron = 0; neuron < (dcpSize)SIREN_HIDDEN; neuron++)
    {
        inputWeights[neuron] = SIREN_PI * (1.0 + (double)(neuron % 4U) * 0.5);
        inputBiases[neuron] = sirenSin((double)neuron * 1.7) * 0.5;
        outputWeights[neuron] = sirenCos((double)neuron * 0.9) / (double)SIREN_HIDDEN;
    }
    for (sample = 0; sample < (dcpSize)SIREN_TRAIN_SAMPLES; sample++)
    {
        inputs[sample] = -1.0 + 2.0 * (double)sample / (double)(SIREN_TRAIN_SAMPLES - 1);
        targets[sample] = sirenSin(SIREN_PI * inputs[sample]);
    }
    initialLoss = sirenLoss(inputWeights, inputBiases, outputWeights, inputs, targets);
    for (epoch = 0; epoch < (dcpSize)SIREN_EPOCHS; epoch++)
    {
        for (neuron = 0; neuron < (dcpSize)SIREN_HIDDEN; neuron++)
        {
            inputGradient[neuron] = 0.0;
            biasGradient[neuron] = 0.0;
            outputGradient[neuron] = 0.0;
        }
        for (sample = 0; sample < (dcpSize)SIREN_TRAIN_SAMPLES; sample++)
        {
            x = inputs[sample];
            prediction = 0.0;
            for (neuron = 0; neuron < (dcpSize)SIREN_HIDDEN; neuron++)
            {
                preActivation = inputWeights[neuron] * x + inputBiases[neuron];
                sirenSinCos(preActivation, &sine, &cosine);
                activations[neuron] = sine;
                cosActivations[neuron] = cosine;
                prediction += outputWeights[neuron] * sine;
            }
            error = prediction - targets[sample];
            for (neuron = 0; neuron < (dcpSize)SIREN_HIDDEN; neuron++)
            {
                outputGradient[neuron] += error * activations[neuron];
                derivative = outputWeights[neuron] * cosActivations[neuron];
                inputGradient[neuron] += error * derivative * x;
                biasGradient[neuron] += error * derivative;
            }
        }
        scale = SIREN_LEARNING_RATE / (double)SIREN_TRAIN_SAMPLES;
        for (neuron = 0; neuron < (dcpSize)SIREN_HIDDEN; neuron++)
        {
            outputWeights[neuron] -= scale * outputGradient[neuron];
            inputWeights[neuron] -= scale * inputGradient[neuron];
            inputBiases[neuron] -= scale * biasGradient[neuron];
        }
    }
    finalLoss = sirenLoss(inputWeights, inputBiases, outputWeights, inputs, targets);
    model->initialLoss = initialLoss;
    model->finalLoss = finalLoss;
    for (neuron = 0; neuron < (dcpSize)SIREN_HIDDEN; neuron++)
    {
        model->inputWeights[neuron] = sirenQuantize(inputWeights[neuron]);
        model->inputBiases[neuron] = sirenQuantize(inputBiases[neuron]);
        model->outputWeights[neuron] = sirenQuantize(outputWeights[neuron]);
    }
}

static double sirenEvaluate(const SirenModel *model, double x)
{
    double sum;
    double inputWeight;
    double inputBias;
    double outputWeight;
    double sine;
    double cosine;
    dcpSize neuron;

    sum = 0.0;
    for (neuron = 0; neuron < (dcpSize)SIREN_HIDDEN; neuron++)
    {
        inputWeight = sirenDequantize(model->inputWeights[neuron]);
        inputBias = sirenDequantize(model->inputBiases[neuron]);
        outputWeight = sirenDequantize(model->outputWeights[neuron]);
        sirenSinCos(inputWeight * x + inputBias, &sine, &cosine);
        sum += outputWeight * sine;
    }
    return sum;
}

int main(void)
{
    SirenModel model;
    double sample;
    double target;

    sirenTrain(&model);
    sample = sirenEvaluate(&model, 0.25);
    target = sirenSin(SIREN_PI * 0.25);
    printf("SIREN coordinate demo: parameters=%d loss %.6f -> %.6f f(0.25)=%.6f target=%.6f\n",
           SIREN_HIDDEN * 3, model.initialLoss, model.finalLoss, sample, target);
    return 0;
}
