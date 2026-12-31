#include "dcp/media/lathyp.h"

#include "dcp/prim/decimal.h"

#include "mathutil.h"

static dcpBool dcpLatentHyperpriorScaleIsValid(double scale)
{
    if (!(scale > 0.0))
    {
        return DCP_FALSE;
    }
    return dcpMediaDoubleFinite(scale);
}

DCP_Status DCP_LatentHyperpriorInit(DCP_LatentHyperprior *hyperprior, double scale)
{
    if (hyperprior == DCP_NULL || !dcpLatentHyperpriorScaleIsValid(scale))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    hyperprior->scale = scale;
    return DCP_OK;
}

double DCP_LatentHyperpriorScale(const DCP_LatentHyperprior *hyperprior)
{
    return hyperprior == DCP_NULL ? 0.0 : hyperprior->scale;
}

DCP_Status DCP_LatentHyperpriorWrite(const DCP_LatentHyperprior *hyperprior, DCP_BitOutput *output)
{
    DCP_Decimal value;
    DCP_Status status;

    if (hyperprior == DCP_NULL || output == DCP_NULL ||
        !dcpLatentHyperpriorScaleIsValid(hyperprior->scale))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_DecimalInitFromDouble(&value, hyperprior->scale);
    if (status != DCP_OK)
    {
        return status;
    }
    return DCP_DecimalWrite(output, &value);
}

DCP_Status DCP_LatentHyperpriorRead(DCP_BitInput *input, DCP_LatentHyperprior *out)
{
    DCP_Decimal value;
    DCP_Status status;
    double scale;

    if (input == DCP_NULL || out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    DCP_DecimalInit(&value);
    status = DCP_DecimalRead(input, DCP_DECIMAL_FORMAT_IEEE_754_DOUBLE_64, &value);
    if (status != DCP_OK)
    {
        return status;
    }
    scale = 0.0;
    status = DCP_DecimalToDouble(&value, &scale);
    if (status != DCP_OK)
    {
        return status;
    }
    if (!dcpLatentHyperpriorScaleIsValid(scale))
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    out->scale = scale;
    return DCP_OK;
}
