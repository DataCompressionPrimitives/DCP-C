#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void printUsage(const char *program)
{
    fprintf(stderr, "usage: %s <coverage.info> [--line <percent>] [--branch <percent>]\n", program);
}

int main(int argc, char **argv)
{
    const char *path;
    double lineFloor;
    double branchFloor;
    unsigned long lf;
    unsigned long lh;
    unsigned long brf;
    unsigned long brh;
    double linePercent;
    double branchPercent;
    char line[256];
    FILE *file;
    int index;

    path = NULL;
    lineFloor = 80.0;
    branchFloor = 70.0;
    for (index = 1; index < argc; index++)
    {
        if (strcmp(argv[index], "--line") == 0 && index + 1 < argc)
        {
            index++;
            lineFloor = atof(argv[index]);
        }
        else if (strcmp(argv[index], "--branch") == 0 && index + 1 < argc)
        {
            index++;
            branchFloor = atof(argv[index]);
        }
        else if (path == NULL && argv[index][0] != '-')
        {
            path = argv[index];
        }
        else
        {
            printUsage(argv[0]);
            return 2;
        }
    }
    if (path == NULL)
    {
        printUsage(argv[0]);
        return 2;
    }
    file = fopen(path, "r");
    if (file == NULL)
    {
        fprintf(stderr, "cannot open %s\n", path);
        return 2;
    }

    lf = 0;
    lh = 0;
    brf = 0;
    brh = 0;
    while (fgets(line, (int)sizeof(line), file) != NULL)
    {
        if (strncmp(line, "LF:", 3) == 0)
        {
            lf += strtoul(line + 3, NULL, 10);
        }
        else if (strncmp(line, "LH:", 3) == 0)
        {
            lh += strtoul(line + 3, NULL, 10);
        }
        else if (strncmp(line, "BRF:", 4) == 0)
        {
            brf += strtoul(line + 4, NULL, 10);
        }
        else if (strncmp(line, "BRH:", 4) == 0)
        {
            brh += strtoul(line + 4, NULL, 10);
        }
    }
    fclose(file);

    linePercent = lf == 0 ? 100.0 : (100.0 * (double)lh) / (double)lf;
    branchPercent = brf == 0 ? 100.0 : (100.0 * (double)brh) / (double)brf;
    printf("line coverage: %.2f%% (%lu/%lu), floor %.2f%%\n", linePercent, lh, lf, lineFloor);
    printf("branch coverage: %.2f%% (%lu/%lu), floor %.2f%%\n", branchPercent, brh, brf,
           branchFloor);
    if (linePercent < lineFloor || branchPercent < branchFloor)
    {
        return 1;
    }
    return 0;
}
