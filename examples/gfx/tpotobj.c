#include "tpotobj.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static DCP_Status teapotGrowVertices(TeapotMesh *mesh, dcpSize *capacity, dcpSize required)
{
    const DCP_Allocator *allocator;
    dcpSize newCapacity;
    double *grown;
    dcpSize index;

    if (required <= *capacity)
    {
        return DCP_OK;
    }
    allocator = DCP_DefaultAllocator();
    newCapacity = *capacity == 0 ? 64U : *capacity;
    while (newCapacity < required)
    {
        if (newCapacity > ((dcpSize)-1) / 2U)
        {
            return DCP_ERROR_OVERFLOW;
        }
        newCapacity *= 2U;
    }
    if (newCapacity > ((dcpSize)-1) / (3U * sizeof(double)))
    {
        return DCP_ERROR_OVERFLOW;
    }
    grown = (double *)DCP_AllocatorAllocate(allocator, newCapacity * 3U * sizeof(double));
    if (grown == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < mesh->vertexCount * 3U; index++)
    {
        grown[index] = mesh->vertices[index];
    }
    DCP_AllocatorDeallocate(allocator, mesh->vertices);
    mesh->vertices = grown;
    *capacity = newCapacity;
    return DCP_OK;
}

static DCP_Status teapotGrowFaces(TeapotMesh *mesh, dcpSize *capacity, dcpSize required)
{
    const DCP_Allocator *allocator;
    dcpSize newCapacity;
    dcpI32 *grown;
    dcpSize index;

    if (required <= *capacity)
    {
        return DCP_OK;
    }
    allocator = DCP_DefaultAllocator();
    newCapacity = *capacity == 0 ? 256U : *capacity;
    while (newCapacity < required)
    {
        if (newCapacity > ((dcpSize)-1) / 2U)
        {
            return DCP_ERROR_OVERFLOW;
        }
        newCapacity *= 2U;
    }
    if (newCapacity > ((dcpSize)-1) / (3U * sizeof(dcpI32)))
    {
        return DCP_ERROR_OVERFLOW;
    }
    grown = (dcpI32 *)DCP_AllocatorAllocate(allocator, newCapacity * 3U * sizeof(dcpI32));
    if (grown == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < mesh->triangleCount * 3U; index++)
    {
        grown[index] = mesh->faces[index];
    }
    DCP_AllocatorDeallocate(allocator, mesh->faces);
    mesh->faces = grown;
    *capacity = newCapacity;
    return DCP_OK;
}

static DCP_Status teapotAppendTriangle(TeapotMesh *mesh, dcpSize *capacity, dcpI32 a, dcpI32 b,
                                       dcpI32 c)
{
    DCP_Status status;

    status = teapotGrowFaces(mesh, capacity, mesh->triangleCount + 1U);
    if (status != DCP_OK)
    {
        return status;
    }
    mesh->faces[mesh->triangleCount * 3U] = a;
    mesh->faces[mesh->triangleCount * 3U + 1U] = b;
    mesh->faces[mesh->triangleCount * 3U + 2U] = c;
    mesh->triangleCount++;
    return DCP_OK;
}

static DCP_Status teapotLoadStream(FILE *file, TeapotMesh *mesh)
{
    char line[2048];
    dcpSize vertexCapacity;
    dcpSize faceCapacity;
    dcpSize vertexIndex;
    double x;
    double y;
    double z;
    char *end;
    char *cursor;
    dcpSize polyCount;
    dcpI64 polygon[256];
    char token[64];
    dcpSize tokenLength;
    dcpSize slash;
    long parsed;
    dcpI64 value;
    dcpSize i;
    dcpI32 a;
    dcpI32 b;
    dcpI32 c;
    DCP_Status status;

    vertexCapacity = 0;
    faceCapacity = 0;
    status = DCP_OK;
    while (status == DCP_OK && fgets(line, (int)sizeof(line), file) != NULL)
    {
        if (line[0] == 'v' && line[1] == ' ')
        {
            cursor = line + 2;
            x = strtod(cursor, &end);
            if (end == cursor)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            cursor = end;
            y = strtod(cursor, &end);
            if (end == cursor)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            cursor = end;
            z = strtod(cursor, &end);
            if (end == cursor)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            status = teapotGrowVertices(mesh, &vertexCapacity, mesh->vertexCount + 1U);
            if (status != DCP_OK)
            {
                break;
            }
            vertexIndex = mesh->vertexCount * 3U;
            mesh->vertices[vertexIndex] = x;
            mesh->vertices[vertexIndex + 1U] = y;
            mesh->vertices[vertexIndex + 2U] = z;
            mesh->vertexCount++;
        }
        else if (line[0] == 'f' && line[1] == ' ')
        {
            polyCount = 0;
            cursor = line + 2;
            while (*cursor != '\0')
            {
                while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' || *cursor == '\n')
                {
                    cursor++;
                }
                if (*cursor == '\0')
                {
                    break;
                }
                tokenLength = 0;
                while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t' && *cursor != '\r' &&
                       *cursor != '\n')
                {
                    if (tokenLength + 1U >= sizeof(token))
                    {
                        status = DCP_ERROR_MALFORMED_INPUT;
                        break;
                    }
                    token[tokenLength] = *cursor;
                    tokenLength++;
                    cursor++;
                }
                if (status != DCP_OK)
                {
                    break;
                }
                token[tokenLength] = '\0';
                slash = 0;
                while (slash < tokenLength && token[slash] != '/')
                {
                    slash++;
                }
                token[slash] = '\0';
                parsed = strtol(token, &end, 10);
                if (end == token || *end != '\0')
                {
                    status = DCP_ERROR_MALFORMED_INPUT;
                    break;
                }
                value = (dcpI64)parsed;
                if (value < 0)
                {
                    value = (dcpI64)mesh->vertexCount + value;
                }
                else
                {
                    value = value - 1;
                }
                if (value < 0 || value >= (dcpI64)mesh->vertexCount)
                {
                    status = DCP_ERROR_MALFORMED_INPUT;
                    break;
                }
                if (polyCount >= 256U)
                {
                    status = DCP_ERROR_OVERFLOW;
                    break;
                }
                polygon[polyCount] = value;
                polyCount++;
            }
            if (status != DCP_OK)
            {
                break;
            }
            mesh->faceCount++;
            for (i = 1; i + 1U < polyCount; i++)
            {
                a = (dcpI32)polygon[0];
                b = (dcpI32)polygon[i];
                c = (dcpI32)polygon[i + 1U];
                status = teapotAppendTriangle(mesh, &faceCapacity, a, b, c);
                if (status != DCP_OK)
                {
                    break;
                }
            }
        }
    }
    if (status == DCP_OK && ferror(file))
    {
        status = DCP_ERROR_INTERNAL;
    }
    return status;
}

static DCP_Status teapotLoadOpened(const char *path, TeapotMesh *mesh)
{
    FILE *file;
    DCP_Status status;

    file = fopen(path, "rb");
    if (file == NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = teapotLoadStream(file, mesh);
    fclose(file);
    return status;
}

DCP_Status TeapotObjLoadFile(TeapotMesh *mesh, const char *path)
{
    DCP_Status status;

    if (mesh == DCP_NULL || path == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    memset(mesh, 0, sizeof(*mesh));
    status = teapotLoadOpened(path, mesh);
    if (status != DCP_OK)
    {
        TeapotMeshDestroy(mesh);
    }
    return status;
}

DCP_Status TeapotObjLoadDefault(TeapotMesh *mesh, const char *overridePath)
{
    static const char *candidates[3] = {"examples/gfx/teapot.obj", "gfx/teapot.obj", "teapot.obj"};
    DCP_Status status;
    dcpSize index;

    if (mesh == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    memset(mesh, 0, sizeof(*mesh));
    if (overridePath != DCP_NULL && overridePath[0] != '\0')
    {
        status = teapotLoadOpened(overridePath, mesh);
        if (status != DCP_OK)
        {
            TeapotMeshDestroy(mesh);
        }
        return status;
    }
    for (index = 0; index < 3U; index++)
    {
        status = teapotLoadOpened(candidates[index], mesh);
        if (status == DCP_OK)
        {
            return DCP_OK;
        }
        TeapotMeshDestroy(mesh);
        if (status != DCP_ERROR_INVALID_ARGUMENT)
        {
            return status;
        }
    }
    return DCP_ERROR_INVALID_ARGUMENT;
}

void TeapotMeshDestroy(TeapotMesh *mesh)
{
    const DCP_Allocator *allocator;

    if (mesh == DCP_NULL)
    {
        return;
    }
    allocator = DCP_DefaultAllocator();
    DCP_AllocatorDeallocate(allocator, mesh->vertices);
    DCP_AllocatorDeallocate(allocator, mesh->faces);
    memset(mesh, 0, sizeof(*mesh));
}