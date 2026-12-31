#include "dcp/sym/symbol.h"

void DCP_SymbolInit(DCP_Symbol *symbol, dcpI32 indexValue)
{
    if (symbol == DCP_NULL)
    {
        return;
    }
    symbol->indexValue = indexValue;
    symbol->occurrences = 0;
}

dcpI32 DCP_SymbolIndexValue(const DCP_Symbol *symbol)
{
    if (symbol == DCP_NULL)
    {
        return 0;
    }
    return symbol->indexValue;
}

dcpI32 DCP_SymbolIncrementAndGet(DCP_Symbol *symbol)
{
    if (symbol == DCP_NULL)
    {
        return 0;
    }
    symbol->occurrences++;
    return symbol->occurrences;
}

dcpI32 DCP_SymbolNumberOfOccurrences(const DCP_Symbol *symbol)
{
    if (symbol == DCP_NULL)
    {
        return 0;
    }
    return symbol->occurrences;
}

dcpI32 DCP_SymbolKey(const DCP_Symbol *symbol)
{
    if (symbol == DCP_NULL)
    {
        return 0;
    }
    return symbol->indexValue;
}
