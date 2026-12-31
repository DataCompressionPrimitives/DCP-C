#include "dcp/sym/trie.h"

#define DCP_TRIE_NO_NODE ((dcpSize) - 1)

typedef struct dcpTrieNode
{
    dcpI32 token;
    dcpI32 code;
    dcpBool terminal;
    dcpSize firstChild;
    dcpSize nextSibling;
} dcpTrieNode;

struct DCP_Trie
{
    const DCP_Allocator *allocator;
    dcpTrieNode *nodes;
    dcpSize count;
    dcpSize capacity;
    dcpSize terminalCount;
};

static DCP_Status dcpTrieSelectAllocator(const DCP_Allocator *requested,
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

static DCP_Status dcpTrieReserve(DCP_Trie *trie, dcpSize required)
{
    dcpTrieNode *nodes;
    dcpSize newCapacity;
    dcpSize index;

    if (required <= trie->capacity)
    {
        return DCP_OK;
    }
    if (required > ((dcpSize)-1) / sizeof(dcpTrieNode))
    {
        return DCP_ERROR_OVERFLOW;
    }
    newCapacity = trie->capacity == 0 ? (dcpSize)8 : trie->capacity;
    while (newCapacity < required)
    {
        if (newCapacity > ((dcpSize)-1) / 2)
        {
            newCapacity = required;
            break;
        }
        newCapacity *= 2;
    }
    nodes =
        (dcpTrieNode *)DCP_AllocatorAllocate(trie->allocator, newCapacity * sizeof(dcpTrieNode));
    if (nodes == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < trie->count; index++)
    {
        nodes[index] = trie->nodes[index];
    }
    if (trie->nodes != DCP_NULL)
    {
        DCP_AllocatorDeallocate(trie->allocator, trie->nodes);
    }
    trie->nodes = nodes;
    trie->capacity = newCapacity;
    return DCP_OK;
}

static dcpSize dcpTrieFindChild(const DCP_Trie *trie, dcpSize node, dcpI32 token)
{
    dcpSize child;

    child = trie->nodes[node].firstChild;
    while (child != DCP_TRIE_NO_NODE)
    {
        if (trie->nodes[child].token == token)
        {
            return child;
        }
        child = trie->nodes[child].nextSibling;
    }
    return DCP_TRIE_NO_NODE;
}

static dcpSize dcpTrieFindNode(const DCP_Trie *trie, const dcpI32 *tokens, dcpSize length)
{
    dcpSize node;
    dcpSize index;
    dcpSize child;

    node = 0;
    for (index = 0; index < length; index++)
    {
        child = dcpTrieFindChild(trie, node, tokens[index]);
        if (child == DCP_TRIE_NO_NODE)
        {
            return DCP_TRIE_NO_NODE;
        }
        node = child;
    }
    return node;
}

DCP_Status DCP_TrieCreate(DCP_Trie **out, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_Trie *trie;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = dcpTrieSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    trie = (DCP_Trie *)DCP_AllocatorAllocate(selected, sizeof(DCP_Trie));
    if (trie == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    trie->allocator = selected;
    trie->nodes = DCP_NULL;
    trie->count = 0;
    trie->capacity = 0;
    trie->terminalCount = 0;
    status = dcpTrieReserve(trie, 1);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(selected, trie);
        return status;
    }
    trie->nodes[0].token = 0;
    trie->nodes[0].code = -1;
    trie->nodes[0].terminal = DCP_FALSE;
    trie->nodes[0].firstChild = DCP_TRIE_NO_NODE;
    trie->nodes[0].nextSibling = DCP_TRIE_NO_NODE;
    trie->count = 1;
    *out = trie;
    return DCP_OK;
}

void DCP_TrieDestroy(DCP_Trie *trie)
{
    if (trie == DCP_NULL)
    {
        return;
    }
    if (trie->nodes != DCP_NULL)
    {
        DCP_AllocatorDeallocate(trie->allocator, trie->nodes);
    }
    DCP_AllocatorDeallocate(trie->allocator, trie);
}

DCP_Status DCP_TrieInsert(DCP_Trie *trie, const dcpI32 *tokens, dcpSize length, dcpI32 code)
{
    dcpSize node;
    dcpSize index;
    dcpSize child;
    dcpSize created;
    DCP_Status status;

    if (trie == DCP_NULL || tokens == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    node = 0;
    for (index = 0; index < length; index++)
    {
        child = dcpTrieFindChild(trie, node, tokens[index]);
        if (child == DCP_TRIE_NO_NODE)
        {
            status = dcpTrieReserve(trie, trie->count + 1);
            if (status != DCP_OK)
            {
                return status;
            }
            created = trie->count;
            trie->nodes[created].token = tokens[index];
            trie->nodes[created].code = -1;
            trie->nodes[created].terminal = DCP_FALSE;
            trie->nodes[created].firstChild = DCP_TRIE_NO_NODE;
            trie->nodes[created].nextSibling = trie->nodes[node].firstChild;
            trie->nodes[node].firstChild = created;
            trie->count++;
            child = created;
        }
        node = child;
    }
    if (trie->nodes[node].terminal == 0)
    {
        trie->nodes[node].terminal = DCP_TRUE;
        trie->terminalCount++;
    }
    trie->nodes[node].code = code;
    return DCP_OK;
}

DCP_Status DCP_TrieContains(const DCP_Trie *trie, const dcpI32 *tokens, dcpSize length,
                            dcpBool *contains)
{
    dcpSize node;

    if (trie == DCP_NULL || contains == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (tokens == DCP_NULL)
    {
        *contains = DCP_FALSE;
        return DCP_OK;
    }
    node = dcpTrieFindNode(trie, tokens, length);
    if (node != DCP_TRIE_NO_NODE && trie->nodes[node].terminal != 0)
    {
        *contains = DCP_TRUE;
    }
    else
    {
        *contains = DCP_FALSE;
    }
    return DCP_OK;
}

DCP_Status DCP_TrieStartsWith(const DCP_Trie *trie, const dcpI32 *tokens, dcpSize length,
                              dcpBool *startsWith)
{
    if (trie == DCP_NULL || startsWith == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (tokens == DCP_NULL)
    {
        *startsWith = DCP_FALSE;
        return DCP_OK;
    }
    if (dcpTrieFindNode(trie, tokens, length) != DCP_TRIE_NO_NODE)
    {
        *startsWith = DCP_TRUE;
    }
    else
    {
        *startsWith = DCP_FALSE;
    }
    return DCP_OK;
}

DCP_Status DCP_TrieCodeFor(const DCP_Trie *trie, const dcpI32 *tokens, dcpSize length, dcpI32 *code)
{
    dcpSize node;

    if (trie == DCP_NULL || code == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (tokens == DCP_NULL)
    {
        *code = -1;
        return DCP_OK;
    }
    node = dcpTrieFindNode(trie, tokens, length);
    if (node != DCP_TRIE_NO_NODE && trie->nodes[node].terminal != 0)
    {
        *code = trie->nodes[node].code;
    }
    else
    {
        *code = -1;
    }
    return DCP_OK;
}

DCP_Status DCP_TrieLongestPrefixLength(const DCP_Trie *trie, const dcpI32 *tokens,
                                       dcpSize tokensLength, dcpSize offset, dcpSize *prefixLength)
{
    dcpSize node;
    dcpSize length;
    dcpSize child;

    if (trie == DCP_NULL || tokens == DCP_NULL || prefixLength == DCP_NULL || offset > tokensLength)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    node = 0;
    length = 0;
    while (offset + length < tokensLength)
    {
        child = dcpTrieFindChild(trie, node, tokens[offset + length]);
        if (child == DCP_TRIE_NO_NODE)
        {
            break;
        }
        node = child;
        length++;
    }
    *prefixLength = length;
    return DCP_OK;
}

DCP_Status DCP_TrieClear(DCP_Trie *trie)
{
    if (trie == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (trie->count > 0)
    {
        trie->nodes[0].token = 0;
        trie->nodes[0].code = -1;
        trie->nodes[0].terminal = DCP_FALSE;
        trie->nodes[0].firstChild = DCP_TRIE_NO_NODE;
        trie->nodes[0].nextSibling = DCP_TRIE_NO_NODE;
        trie->count = 1;
    }
    trie->terminalCount = 0;
    return DCP_OK;
}

DCP_Status DCP_TrieSize(const DCP_Trie *trie, dcpSize *size)
{
    if (trie == DCP_NULL || size == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *size = trie->terminalCount;
    return DCP_OK;
}
