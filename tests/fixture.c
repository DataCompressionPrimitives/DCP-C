#include "dcp/dcp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef DCP_FIXTURE_DIR
#define DCP_FIXTURE_DIR "tests/fixtures"
#endif

#define FIXTURE_LINE_MAX 4096
#define FIXTURE_MAX_BYTES 1024

static int gFailures = 0;

#define CHECK(condition)                                                                           \
    do                                                                                             \
    {                                                                                              \
        if (!(condition))                                                                          \
        {                                                                                          \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);                            \
            gFailures++;                                                                           \
        }                                                                                          \
    } while (0)

static char *trimText(char *text)
{
    size_t length;

    while (*text == ' ' || *text == '\t')
    {
        text++;
    }
    length = strlen(text);
    while (length > 0 && (text[length - 1] == ' ' || text[length - 1] == '\t' ||
                          text[length - 1] == '\r' || text[length - 1] == '\n'))
    {
        text[length - 1] = '\0';
        length--;
    }
    return text;
}

static int joinPath(char *destination, size_t capacity, const char *directory, const char *name)
{
    size_t directoryLength;
    size_t nameLength;

    directoryLength = strlen(directory);
    nameLength = strlen(name);
    if (directoryLength + nameLength + 2 > capacity)
    {
        return 0;
    }
    memcpy(destination, directory, directoryLength);
    destination[directoryLength] = '/';
    memcpy(destination + directoryLength + 1, name, nameLength + 1);
    return 1;
}

static int openFixture(const char *name, FILE **out)
{
    static const char *directories[] = {DCP_FIXTURE_DIR, "tests/fixtures", "../tests/fixtures",
                                        "../../tests/fixtures", "fixtures"};
    char path[1024];
    size_t index;

    *out = DCP_NULL;
    for (index = 0; index < sizeof(directories) / sizeof(directories[0]); index++)
    {
        if (joinPath(path, sizeof(path), directories[index], name))
        {
            *out = fopen(path, "rb");
            if (*out != DCP_NULL)
            {
                return 1;
            }
        }
    }
    printf("FAIL could not open fixture %s (DCP_FIXTURE_DIR=%s)\n", name, DCP_FIXTURE_DIR);
    gFailures++;
    return 0;
}

static int hexNibble(char value)
{
    if (value >= '0' && value <= '9')
    {
        return (int)(value - '0');
    }
    if (value >= 'a' && value <= 'f')
    {
        return (int)(value - 'a') + 10;
    }
    if (value >= 'A' && value <= 'F')
    {
        return (int)(value - 'A') + 10;
    }
    return -1;
}

static int parseHex(const char *hex, dcpU8 *bytes, dcpSize capacity, dcpSize *length)
{
    size_t hexLength;
    dcpSize index;
    int high;
    int low;

    hexLength = strlen(hex);
    if ((hexLength % 2U) != 0U || hexLength / 2U > (size_t)capacity)
    {
        return 0;
    }
    for (index = 0; index < (dcpSize)(hexLength / 2U); index++)
    {
        high = hexNibble(hex[index * 2U]);
        low = hexNibble(hex[index * 2U + 1U]);
        if (high < 0 || low < 0)
        {
            return 0;
        }
        bytes[index] = (dcpU8)((high << 4) | low);
    }
    *length = (dcpSize)(hexLength / 2U);
    return 1;
}

static int outputMatchesBits(DCP_BitOutput *output, const char *expected)
{
    DCP_BitInput *input;
    dcpU8 bit;
    size_t index;

    if (DCP_BitOutputFlushBits(output) != DCP_OK)
    {
        return 0;
    }
    if (DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output), DCP_BitOutputSize(output)) !=
        DCP_OK)
    {
        return 0;
    }
    for (index = 0; expected[index] != '\0'; index++)
    {
        if (DCP_BitInputReadBit(input, &bit) != DCP_OK)
        {
            DCP_DestroyBitInput(input);
            return 0;
        }
        if (bit != (dcpU8)(expected[index] == '1' ? 1 : 0))
        {
            DCP_DestroyBitInput(input);
            return 0;
        }
    }
    DCP_DestroyBitInput(input);
    return 1;
}

static int splitFields(char *text, char *fields[], int maxFields)
{
    int count;
    char *cursor;

    count = 0;
    cursor = text;
    while (*cursor != '\0')
    {
        while (*cursor == ' ' || *cursor == '\t')
        {
            cursor++;
        }
        if (*cursor == '\0')
        {
            break;
        }
        if (count >= maxFields)
        {
            return 0;
        }
        fields[count] = cursor;
        count++;
        while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t')
        {
            cursor++;
        }
        if (*cursor != '\0')
        {
            *cursor = '\0';
            cursor++;
        }
    }
    return count;
}

static int parseNumbers(const char *text, unsigned long *numbers, int maxCount, int *count)
{
    char buffer[256];
    char *cursor;
    char *end;
    size_t length;
    int parsed;

    length = strlen(text);
    if (length == 0 || length >= sizeof(buffer))
    {
        return 0;
    }
    memcpy(buffer, text, length + 1);
    parsed = 0;
    cursor = buffer;
    while (*cursor != '\0')
    {
        if (parsed >= maxCount || *cursor == ',')
        {
            return 0;
        }
        numbers[parsed] = strtoul(cursor, &end, 10);
        if (end == cursor)
        {
            return 0;
        }
        if (*end != ',' && *end != '\0')
        {
            return 0;
        }
        parsed++;
        if (*end == ',')
        {
            cursor = end + 1;
            if (*cursor == '\0')
            {
                return 0;
            }
        }
        else
        {
            cursor = end;
        }
    }
    *count = parsed;
    return 1;
}

static int readLine(FILE *file, char *line, int capacity)
{
    if (fgets(line, capacity, file) == DCP_NULL)
    {
        return 0;
    }
    trimText(line);
    return 1;
}

typedef DCP_Status (*FixtureEncodeFn)(DCP_BitOutput *, DCP_BitInput *, dcpSize);
typedef DCP_Status (*FixtureDecodeFn)(DCP_BitInput *, DCP_BitOutput *, dcpSize);

static void checkSimpleCodec(const char *name, FixtureEncodeFn encode, FixtureDecodeFn decode,
                             const dcpU8 *input, dcpSize inputLength, const dcpU8 *expected,
                             dcpSize expectedLength)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitOutput *decoded;
    DCP_BitInput *encodedStream;

    encoded = DCP_NULL;
    inputStream = DCP_NULL;
    encodedStream = DCP_NULL;
    decoded = DCP_NULL;
    if (DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) != DCP_OK ||
        DCP_CreateByteArrayBitInput(&inputStream, input, inputLength) != DCP_OK)
    {
        printf("FAIL %s: create streams\n", name);
        gFailures++;
        DCP_DestroyBitInput(inputStream);
        DCP_DestroyBitOutput(encoded);
        return;
    }
    if (encode(encoded, inputStream, inputLength) != DCP_OK ||
        DCP_BitOutputFlushBits(encoded) != DCP_OK)
    {
        printf("FAIL %s: encode\n", name);
        gFailures++;
    }
    else
    {
        CHECK(DCP_BitOutputSize(encoded) == expectedLength);
        if (expectedLength != 0)
        {
            CHECK(memcmp(DCP_BitOutputData(encoded), expected, (size_t)expectedLength) == 0);
        }
    }
    DCP_DestroyBitInput(inputStream);
    if (DCP_CreateByteArrayBitInput(&encodedStream, expected, expectedLength) != DCP_OK ||
        DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) != DCP_OK)
    {
        printf("FAIL %s: create decode streams\n", name);
        gFailures++;
        DCP_DestroyBitInput(encodedStream);
        DCP_DestroyBitOutput(decoded);
        DCP_DestroyBitOutput(encoded);
        return;
    }
    if (decode(encodedStream, decoded, inputLength) != DCP_OK ||
        DCP_BitOutputFlushBits(decoded) != DCP_OK)
    {
        printf("FAIL %s: decode\n", name);
        gFailures++;
    }
    else
    {
        CHECK(DCP_BitOutputSize(decoded) == inputLength);
        if (inputLength != 0)
        {
            CHECK(memcmp(DCP_BitOutputData(decoded), input, (size_t)inputLength) == 0);
        }
    }
    DCP_DestroyBitInput(encodedStream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
}

static void checkGoldenPrimitive(const char *algorithm, const char *args, const char *expected)
{
    unsigned long numbers[8];
    int count;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    DCP_Status status;
    dcpU64 value;
    dcpU32 value32;
    dcpU32 nextParameter;
    dcpU32 blocks[8];
    dcpU32 steps[8];
    dcpSize index;
    int i;

    count = 0;
    if (!parseNumbers(args, numbers, 8, &count) || count == 0)
    {
        printf("FAIL golden args: %s %s\n", algorithm, args);
        gFailures++;
        return;
    }
    output = DCP_NULL;
    input = DCP_NULL;
    if (DCP_CreateByteArrayBitOutput(&output, DCP_NULL) != DCP_OK)
    {
        printf("FAIL golden create output: %s\n", algorithm);
        gFailures++;
        return;
    }
    status = DCP_OK;
    value = (dcpU64)numbers[0];
    value32 = (dcpU32)numbers[0];
    nextParameter = 0;
    if (strcmp(algorithm, "elias_gamma") == 0 && count == 1)
    {
        status = DCP_EliasGammaWrite(output, value);
    }
    else if (strcmp(algorithm, "elias_delta") == 0 && count == 1)
    {
        status = DCP_EliasDeltaWrite(output, value);
    }
    else if (strcmp(algorithm, "elias_omega") == 0 && count == 1)
    {
        status = DCP_EliasOmegaWrite(output, value);
    }
    else if (strcmp(algorithm, "fibonacci") == 0 && count == 1)
    {
        status = DCP_FibonacciWrite(output, value);
    }
    else if (strcmp(algorithm, "golomb") == 0 && count == 2)
    {
        status = DCP_GolombIntegerWrite(output, (dcpU64)numbers[1], value);
    }
    else if (strcmp(algorithm, "gamma_golomb") == 0 && count == 2)
    {
        status = DCP_GammaGolombIntegerWrite(output, (dcpU64)numbers[1], value);
    }
    else if (strcmp(algorithm, "rice") == 0 && count == 2)
    {
        status = DCP_RiceIntegerWrite(output, (dcpU32)numbers[1], value);
    }
    else if (strcmp(algorithm, "exponential_golomb") == 0 && count == 2)
    {
        status = DCP_ExponentialGolombIntegerWrite(output, (dcpU32)numbers[1], value);
    }
    else if (strcmp(algorithm, "adaptive_rice") == 0 && count == 3)
    {
        status = DCP_AdaptiveRiceIntegerWrite(output, (dcpU32)numbers[1], value, &nextParameter);
        CHECK(nextParameter == (dcpU32)numbers[2]);
    }
    else if (strcmp(algorithm, "unary") == 0 && count == 1)
    {
        status = DCP_UnaryIntegerWrite(output, value32);
    }
    else if (strcmp(algorithm, "even_rodeh") == 0 && count == 1)
    {
        status = DCP_EvenRodehWrite(output, value);
    }
    else if (strcmp(algorithm, "levenstein") == 0 && count == 1)
    {
        status = DCP_LevensteinWrite(output, value);
    }
    else if (strcmp(algorithm, "comma") == 0 && count == 2)
    {
        status = DCP_CommaWrite(output, (dcpU32)numbers[1], value);
    }
    else if (strcmp(algorithm, "taboo") == 0 && count == 3)
    {
        status = DCP_TabooWrite(output, (dcpU32)numbers[1], (dcpU64)numbers[2], value);
    }
    else if (strcmp(algorithm, "escape") == 0 && count >= 3)
    {
        for (i = 0; i < count - 1; i++)
        {
            blocks[i] = (dcpU32)numbers[i + 1];
        }
        status = DCP_EscapeWrite(output, blocks, (dcpU32)(count - 1), value);
    }
    else if (strcmp(algorithm, "start_stop") == 0 && count >= 3)
    {
        for (i = 0; i < count - 1; i++)
        {
            steps[i] = (dcpU32)numbers[i + 1];
        }
        status = DCP_StartStopWrite(output, steps, (dcpU32)(count - 1), value);
    }
    else if (strcmp(algorithm, "boldi") == 0 && count == 2)
    {
        status = DCP_BoldiVignaWrite(output, (dcpU32)numbers[1], value);
    }
    else
    {
        printf("FAIL unknown primitive: %s %s\n", algorithm, args);
        gFailures++;
        DCP_DestroyBitOutput(output);
        return;
    }
    CHECK(status == DCP_OK);
    CHECK(outputMatchesBits(output, expected));
    if (DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output), DCP_BitOutputSize(output)) !=
        DCP_OK)
    {
        printf("FAIL golden decode input: %s\n", algorithm);
        gFailures++;
        DCP_DestroyBitOutput(output);
        return;
    }
    if (strcmp(algorithm, "elias_gamma") == 0)
    {
        status = DCP_EliasGammaRead(input, &value);
        CHECK(status == DCP_OK && value == (dcpU64)numbers[0]);
    }
    else if (strcmp(algorithm, "elias_delta") == 0)
    {
        status = DCP_EliasDeltaRead(input, &value);
        CHECK(status == DCP_OK && value == (dcpU64)numbers[0]);
    }
    else if (strcmp(algorithm, "elias_omega") == 0)
    {
        status = DCP_EliasOmegaRead(input, &value);
        CHECK(status == DCP_OK && value == (dcpU64)numbers[0]);
    }
    else if (strcmp(algorithm, "fibonacci") == 0)
    {
        status = DCP_FibonacciRead(input, &value);
        CHECK(status == DCP_OK && value == (dcpU64)numbers[0]);
    }
    else if (strcmp(algorithm, "golomb") == 0)
    {
        status = DCP_GolombIntegerRead(input, (dcpU64)numbers[1], &value);
        CHECK(status == DCP_OK && value == (dcpU64)numbers[0]);
    }
    else if (strcmp(algorithm, "gamma_golomb") == 0)
    {
        status = DCP_GammaGolombIntegerRead(input, (dcpU64)numbers[1], &value);
        CHECK(status == DCP_OK && value == (dcpU64)numbers[0]);
    }
    else if (strcmp(algorithm, "rice") == 0)
    {
        status = DCP_RiceIntegerRead(input, (dcpU32)numbers[1], &value);
        CHECK(status == DCP_OK && value == (dcpU64)numbers[0]);
    }
    else if (strcmp(algorithm, "exponential_golomb") == 0)
    {
        status = DCP_ExponentialGolombIntegerRead(input, (dcpU32)numbers[1], &value);
        CHECK(status == DCP_OK && value == (dcpU64)numbers[0]);
    }
    else if (strcmp(algorithm, "adaptive_rice") == 0)
    {
        status = DCP_AdaptiveRiceIntegerRead(input, (dcpU32)numbers[1], &value, &nextParameter);
        CHECK(status == DCP_OK && value == (dcpU64)numbers[0]);
        CHECK(nextParameter == (dcpU32)numbers[2]);
    }
    else if (strcmp(algorithm, "unary") == 0)
    {
        status = DCP_UnaryIntegerRead(input, &value32);
        CHECK(status == DCP_OK && value32 == (dcpU32)numbers[0]);
    }
    else if (strcmp(algorithm, "even_rodeh") == 0)
    {
        status = DCP_EvenRodehRead(input, &value);
        CHECK(status == DCP_OK && value == (dcpU64)numbers[0]);
    }
    else if (strcmp(algorithm, "levenstein") == 0)
    {
        status = DCP_LevensteinRead(input, &value);
        CHECK(status == DCP_OK && value == (dcpU64)numbers[0]);
    }
    else if (strcmp(algorithm, "comma") == 0)
    {
        status = DCP_CommaRead(input, (dcpU32)numbers[1], &value);
        CHECK(status == DCP_OK && value == (dcpU64)numbers[0]);
    }
    else if (strcmp(algorithm, "taboo") == 0)
    {
        status = DCP_TabooRead(input, (dcpU32)numbers[1], (dcpU64)numbers[2], &value);
        CHECK(status == DCP_OK && value == (dcpU64)numbers[0]);
    }
    else if (strcmp(algorithm, "escape") == 0)
    {
        for (i = 0; i < count - 1; i++)
        {
            blocks[i] = (dcpU32)numbers[i + 1];
        }
        status = DCP_EscapeRead(input, blocks, (dcpU32)(count - 1), &value);
        CHECK(status == DCP_OK && value == (dcpU64)numbers[0]);
    }
    else if (strcmp(algorithm, "start_stop") == 0)
    {
        for (i = 0; i < count - 1; i++)
        {
            steps[i] = (dcpU32)numbers[i + 1];
        }
        status = DCP_StartStopRead(input, steps, (dcpU32)(count - 1), &value);
        CHECK(status == DCP_OK && value == (dcpU64)numbers[0]);
    }
    else if (strcmp(algorithm, "boldi") == 0)
    {
        status = DCP_BoldiVignaRead(input, (dcpU32)numbers[1], &value);
        CHECK(status == DCP_OK && value == (dcpU64)numbers[0]);
    }
    (void)index;
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
}

static void testGoldenFixture(void)
{
    FILE *file;
    char line[FIXTURE_LINE_MAX];
    char leftBuffer[FIXTURE_LINE_MAX];
    char *fields[4];
    char *equals;
    char *algorithm;
    char *args;
    char *expected;
    dcpU8 inputBytes[FIXTURE_MAX_BYTES];
    dcpU8 expectedBytes[FIXTURE_MAX_BYTES];
    dcpSize inputLength;
    dcpSize expectedLength;
    int fieldCount;

    if (!openFixture("golden.txt", &file))
    {
        return;
    }
    while (readLine(file, line, FIXTURE_LINE_MAX))
    {
        if (line[0] == '\0' || line[0] == '#')
        {
            continue;
        }
        equals = strchr(line, '=');
        if (equals == DCP_NULL)
        {
            printf("FAIL golden line without equals: %s\n", line);
            gFailures++;
            continue;
        }
        *equals = '\0';
        expected = trimText(equals + 1);
        memcpy(leftBuffer, line, strlen(line) + 1);
        fieldCount = splitFields(trimText(leftBuffer), fields, 4);
        if (fieldCount != 2)
        {
            printf("FAIL golden fields: %s\n", line);
            gFailures++;
            continue;
        }
        algorithm = fields[0];
        args = fields[1];
        if (strcmp(algorithm, "run_length") == 0 || strcmp(algorithm, "move_to_front") == 0 ||
            strcmp(algorithm, "stream_delta") == 0)
        {
            if (!parseHex(args, inputBytes, FIXTURE_MAX_BYTES, &inputLength) ||
                !parseHex(expected, expectedBytes, FIXTURE_MAX_BYTES, &expectedLength))
            {
                printf("FAIL golden hex: %s %s\n", algorithm, args);
                gFailures++;
                continue;
            }
            if (strcmp(algorithm, "run_length") == 0)
            {
                checkSimpleCodec(algorithm, DCP_RunLengthEncode, DCP_RunLengthDecode, inputBytes,
                                 inputLength, expectedBytes, expectedLength);
            }
            else if (strcmp(algorithm, "move_to_front") == 0)
            {
                checkSimpleCodec(algorithm, DCP_MoveToFrontEncode, DCP_MoveToFrontDecode,
                                 inputBytes, inputLength, expectedBytes, expectedLength);
            }
            else
            {
                checkSimpleCodec(algorithm, DCP_StreamDeltaEncode, DCP_StreamDeltaDecode,
                                 inputBytes, inputLength, expectedBytes, expectedLength);
            }
        }
        else
        {
            checkGoldenPrimitive(algorithm, args, expected);
        }
    }
    fclose(file);
}

static void checkFixtureCodec(const char *name, const char *paramKey, const char *paramValue,
                              const dcpU8 *input, dcpSize inputLength, const dcpU8 *expected,
                              dcpSize expectedLength)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitOutput *decoded;
    DCP_BitInput *encodedStream;
    DCP_Status status;
    dcpU32 param;
    DCP_TansSpreadMode mode;

    encoded = DCP_NULL;
    decoded = DCP_NULL;
    inputStream = DCP_NULL;
    encodedStream = DCP_NULL;
    param = 0;
    mode = DCP_TANS_SPREAD_FAST;
    if (paramKey != DCP_NULL)
    {
        if (strcmp(paramKey, "mode") == 0)
        {
            mode = strcmp(paramValue, "contiguous") == 0 ? DCP_TANS_SPREAD_CONTIGUOUS
                                                         : DCP_TANS_SPREAD_FAST;
        }
        else
        {
            param = (dcpU32)strtoul(paramValue, DCP_NULL, 10);
        }
    }
    if (DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) != DCP_OK ||
        DCP_CreateByteArrayBitInput(&inputStream, input, inputLength) != DCP_OK)
    {
        printf("FAIL codec streams: %s\n", name);
        gFailures++;
        DCP_DestroyBitInput(inputStream);
        DCP_DestroyBitOutput(encoded);
        return;
    }
    if (strcmp(name, "tunstall") == 0)
    {
        status = DCP_TunstallEncode(encoded, inputStream, inputLength, param);
    }
    else if (strcmp(name, "ians") == 0)
    {
        status = DCP_InterleavedAnsEncode(encoded, inputStream, inputLength, param);
    }
    else if (strcmp(name, "tans") == 0)
    {
        status = DCP_TansEncode(encoded, inputStream, inputLength, mode);
    }
    else if (strcmp(name, "ngram") == 0)
    {
        status = DCP_NgramEncode(encoded, inputStream, inputLength, param);
    }
    else if (strcmp(name, "ctw") == 0)
    {
        status = DCP_CtwEncode(encoded, inputStream, inputLength, param);
    }
    else if (strcmp(name, "fsst") == 0)
    {
        status = DCP_FsstEncode(encoded, inputStream, inputLength, DCP_NULL);
    }
    else
    {
        printf("FAIL unknown codec: %s\n", name);
        gFailures++;
        DCP_DestroyBitInput(inputStream);
        DCP_DestroyBitOutput(encoded);
        return;
    }
    DCP_DestroyBitInput(inputStream);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    if (DCP_BitOutputSize(encoded) != expectedLength ||
        (expectedLength != 0 &&
         memcmp(DCP_BitOutputData(encoded), expected, (size_t)expectedLength) != 0))
    {
        printf("FAIL codec golden mismatch: %s\n", name);
        gFailures++;
    }
    if (DCP_CreateByteArrayBitInput(&encodedStream, expected, expectedLength) != DCP_OK ||
        DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) != DCP_OK)
    {
        printf("FAIL codec decode streams: %s\n", name);
        gFailures++;
        DCP_DestroyBitInput(encodedStream);
        DCP_DestroyBitOutput(decoded);
        DCP_DestroyBitOutput(encoded);
        return;
    }
    if (strcmp(name, "tunstall") == 0)
    {
        status = DCP_TunstallDecode(encodedStream, decoded, inputLength);
    }
    else if (strcmp(name, "ians") == 0)
    {
        status = DCP_InterleavedAnsDecode(encodedStream, decoded, inputLength, param);
    }
    else if (strcmp(name, "tans") == 0)
    {
        status = DCP_TansDecode(encodedStream, decoded, inputLength, mode);
    }
    else if (strcmp(name, "ngram") == 0)
    {
        status = DCP_NgramDecode(encodedStream, decoded, inputLength);
    }
    else if (strcmp(name, "ctw") == 0)
    {
        status = DCP_CtwDecode(encodedStream, decoded, inputLength);
    }
    else
    {
        status = DCP_FsstDecode(encodedStream, decoded, inputLength, DCP_NULL);
    }
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
    CHECK(DCP_BitOutputSize(decoded) == inputLength);
    if (inputLength != 0)
    {
        CHECK(memcmp(DCP_BitOutputData(decoded), input, (size_t)inputLength) == 0);
    }
    DCP_DestroyBitInput(encodedStream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
}

static void testCodecsFixture(void)
{
    FILE *file;
    char line[FIXTURE_LINE_MAX];
    char leftBuffer[FIXTURE_LINE_MAX];
    char *fields[8];
    char *equals;
    char *name;
    char *paramKey;
    char *paramValue;
    char *inputHex;
    char *expectedHex;
    const char *paramEquals;
    dcpU8 input[FIXTURE_MAX_BYTES];
    dcpU8 expected[FIXTURE_MAX_BYTES];
    dcpSize inputLength;
    dcpSize expectedLength;
    int fieldCount;
    int index;

    if (!openFixture("codecs.txt", &file))
    {
        return;
    }
    while (readLine(file, line, FIXTURE_LINE_MAX))
    {
        if (line[0] == '\0' || line[0] == '#')
        {
            continue;
        }
        equals = strrchr(line, '=');
        if (equals == DCP_NULL)
        {
            printf("FAIL codecs line without equals: %s\n", line);
            gFailures++;
            continue;
        }
        *equals = '\0';
        expectedHex = trimText(equals + 1);
        memcpy(leftBuffer, line, strlen(line) + 1);
        fieldCount = splitFields(trimText(leftBuffer), fields, 8);
        if (fieldCount < 2)
        {
            printf("FAIL codecs fields: %s\n", line);
            gFailures++;
            continue;
        }
        name = fields[0];
        paramKey = DCP_NULL;
        paramValue = DCP_NULL;
        inputHex = DCP_NULL;
        for (index = 1; index < fieldCount; index++)
        {
            paramEquals = strchr(fields[index], '=');
            if (paramEquals != DCP_NULL)
            {
                paramKey = fields[index];
                fields[index][(size_t)(paramEquals - fields[index])] = '\0';
                paramValue = (char *)(paramEquals + 1);
            }
            else
            {
                inputHex = fields[index];
            }
        }
        if (inputHex == DCP_NULL || !parseHex(inputHex, input, FIXTURE_MAX_BYTES, &inputLength) ||
            !parseHex(expectedHex, expected, FIXTURE_MAX_BYTES, &expectedLength))
        {
            printf("FAIL codecs hex: %s\n", line);
            gFailures++;
            continue;
        }
        if (strcmp(name, "huffman") == 0)
        {
            checkSimpleCodec(name, DCP_HuffmanEncode, DCP_HuffmanDecode, input, inputLength,
                             expected, expectedLength);
        }
        else if (strcmp(name, "shannon_fano") == 0)
        {
            checkSimpleCodec(name, DCP_ShannonFanoEncode, DCP_ShannonFanoDecode, input, inputLength,
                             expected, expectedLength);
        }
        else if (strcmp(name, "canonical_huffman") == 0)
        {
            checkSimpleCodec(name, DCP_CanonicalHuffmanEncode, DCP_CanonicalHuffmanDecode, input,
                             inputLength, expected, expectedLength);
        }
        else if (strcmp(name, "bwt") == 0)
        {
            checkSimpleCodec(name, DCP_BurrowsWheelerEncode, DCP_BurrowsWheelerDecode, input,
                             inputLength, expected, expectedLength);
        }
        else if (strcmp(name, "lz") == 0)
        {
            checkSimpleCodec(name, DCP_LzEncode, DCP_LzDecode, input, inputLength, expected,
                             expectedLength);
        }
        else if (strcmp(name, "lzw") == 0)
        {
            checkSimpleCodec(name, DCP_LzwEncode, DCP_LzwDecode, input, inputLength, expected,
                             expectedLength);
        }
        else if (strcmp(name, "bpe") == 0)
        {
            checkSimpleCodec(name, DCP_BpeEncode, DCP_BpeDecode, input, inputLength, expected,
                             expectedLength);
        }
        else if (strcmp(name, "adaptive_huffman") == 0)
        {
            checkSimpleCodec(name, DCP_AdaptiveHuffmanEncode, DCP_AdaptiveHuffmanDecode, input,
                             inputLength, expected, expectedLength);
        }
        else if (strcmp(name, "arithmetic") == 0)
        {
            checkSimpleCodec(name, DCP_ArithmeticEncode, DCP_ArithmeticDecode, input, inputLength,
                             expected, expectedLength);
        }
        else if (strcmp(name, "range") == 0)
        {
            checkSimpleCodec(name, DCP_RangeEncode, DCP_RangeDecode, input, inputLength, expected,
                             expectedLength);
        }
        else if (strcmp(name, "ans") == 0)
        {
            checkSimpleCodec(name, DCP_AnsEncode, DCP_AnsDecode, input, inputLength, expected,
                             expectedLength);
        }
        else if (strcmp(name, "ppm") == 0)
        {
            checkSimpleCodec(name, DCP_PpmEncode, DCP_PpmDecode, input, inputLength, expected,
                             expectedLength);
        }
        else if (strcmp(name, "acb") == 0)
        {
            checkSimpleCodec(name, DCP_AcbEncode, DCP_AcbDecode, input, inputLength, expected,
                             expectedLength);
        }
        else if (strcmp(name, "cabac") == 0)
        {
            checkSimpleCodec(name, DCP_CabacEncode, DCP_CabacDecode, input, inputLength, expected,
                             expectedLength);
        }
        else if (strcmp(name, "dmc") == 0)
        {
            checkSimpleCodec(name, DCP_DmcEncode, DCP_DmcDecode, input, inputLength, expected,
                             expectedLength);
        }
        else if (strcmp(name, "snappy") == 0)
        {
            checkSimpleCodec(name, DCP_SnappyEncode, DCP_SnappyDecode, input, inputLength, expected,
                             expectedLength);
        }
        else if (strcmp(name, "zstd") == 0)
        {
            checkSimpleCodec(name, DCP_ZstdEncode, DCP_ZstdDecode, input, inputLength, expected,
                             expectedLength);
        }
        else if (strcmp(name, "brotli") == 0)
        {
            checkSimpleCodec(name, DCP_BrotliEncode, DCP_BrotliDecode, input, inputLength, expected,
                             expectedLength);
        }
        else if (strcmp(name, "tunstall") == 0 || strcmp(name, "ians") == 0 ||
                 strcmp(name, "tans") == 0 || strcmp(name, "ngram") == 0 ||
                 strcmp(name, "ctw") == 0 || strcmp(name, "fsst") == 0)
        {
            checkFixtureCodec(name, paramKey, paramValue, input, inputLength, expected,
                              expectedLength);
        }
        else
        {
            printf("FAIL unknown codecs algorithm: %s\n", name);
            gFailures++;
        }
    }
    fclose(file);
}

static void testCoreFixture(void)
{
    FILE *file;
    char line[FIXTURE_LINE_MAX];
    char leftBuffer[FIXTURE_LINE_MAX];
    char *fields[4];
    char *equals;
    char *helper;
    char *inputHex;
    char *expected;
    dcpU8 input[FIXTURE_MAX_BYTES];
    dcpSize inputLength;
    dcpU64 crc;
    DCP_Crc *crcContext;
    dcpU8 digest[DCP_SHA256_DIGEST_SIZE];
    char hex[80];
    int fieldCount;

    if (!openFixture("core.txt", &file))
    {
        return;
    }
    while (readLine(file, line, FIXTURE_LINE_MAX))
    {
        if (line[0] == '\0' || line[0] == '#')
        {
            continue;
        }
        equals = strchr(line, '=');
        if (equals == DCP_NULL)
        {
            printf("FAIL core line without equals: %s\n", line);
            gFailures++;
            continue;
        }
        *equals = '\0';
        expected = trimText(equals + 1);
        memcpy(leftBuffer, line, strlen(line) + 1);
        fieldCount = splitFields(trimText(leftBuffer), fields, 4);
        if (fieldCount != 2)
        {
            printf("FAIL core fields: %s\n", line);
            gFailures++;
            continue;
        }
        helper = fields[0];
        inputHex = fields[1];
        if (!parseHex(inputHex, input, FIXTURE_MAX_BYTES, &inputLength))
        {
            printf("FAIL core hex: %s\n", line);
            gFailures++;
            continue;
        }
        if (strcmp(helper, "crc32") == 0)
        {
            crcContext = DCP_NULL;
            CHECK(DCP_CrcCreateCrc32(&crcContext, DCP_NULL) == DCP_OK);
            if (crcContext != DCP_NULL)
            {
                CHECK(DCP_CrcCompute(crcContext, input, inputLength, &crc) == DCP_OK);
                CHECK(strlen(expected) == 8U);
                CHECK((unsigned long)(crc & (dcpU64)0xFFFFFFFFUL) ==
                      strtoul(expected, DCP_NULL, 16));
                DCP_CrcDestroy(crcContext);
            }
        }
        else if (strcmp(helper, "sha256") == 0)
        {
            CHECK(DCP_Sha256Digest(input, inputLength, digest) == DCP_OK);
            CHECK(DCP_Sha256Hex(digest, DCP_SHA256_DIGEST_SIZE, hex, sizeof(hex)) == DCP_OK);
            CHECK(strcmp(hex, expected) == 0);
        }
        else
        {
            printf("FAIL unknown core helper: %s\n", helper);
            gFailures++;
        }
    }
    fclose(file);
}

static void checkByteFixtureRoundTrips(const dcpU8 *input, dcpSize length)
{
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitOutput *decoded;
    DCP_BitInput *encodedStream;

    encoded = DCP_NULL;
    inputStream = DCP_NULL;
    encodedStream = DCP_NULL;
    decoded = DCP_NULL;
    if (DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) != DCP_OK ||
        DCP_CreateByteArrayBitInput(&inputStream, input, length) != DCP_OK)
    {
        gFailures++;
        DCP_DestroyBitInput(inputStream);
        DCP_DestroyBitOutput(encoded);
        return;
    }
    CHECK(DCP_HuffmanEncode(encoded, inputStream, length) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    DCP_DestroyBitInput(inputStream);
    if (DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded),
                                    DCP_BitOutputSize(encoded)) == DCP_OK &&
        DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK)
    {
        CHECK(DCP_HuffmanDecode(encodedStream, decoded, length) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(decoded) == length);
        if (length != 0)
        {
            CHECK(memcmp(DCP_BitOutputData(decoded), input, (size_t)length) == 0);
        }
    }
    DCP_DestroyBitInput(encodedStream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
}

static void testBytesFixture(void)
{
    FILE *file;
    char line[FIXTURE_LINE_MAX];
    dcpU8 bytes[FIXTURE_MAX_BYTES];
    dcpSize length;
    dcpU64 digestValue;
    DCP_Crc *crcContext;

    if (!openFixture("bytes.hex", &file))
    {
        return;
    }
    crcContext = DCP_NULL;
    CHECK(DCP_CrcCreateCrc32(&crcContext, DCP_NULL) == DCP_OK);
    while (readLine(file, line, FIXTURE_LINE_MAX))
    {
        if (line[0] == '\0' || line[0] == '#')
        {
            continue;
        }
        if (!parseHex(line, bytes, FIXTURE_MAX_BYTES, &length))
        {
            printf("FAIL bytes.hex line: %s\n", line);
            gFailures++;
            continue;
        }
        if (crcContext != DCP_NULL)
        {
            CHECK(DCP_CrcCompute(crcContext, bytes, length, &digestValue) == DCP_OK);
        }
        checkByteFixtureRoundTrips(bytes, length);
    }
    DCP_CrcDestroy(crcContext);
    fclose(file);
}

static void testStringsFixture(void)
{
    FILE *file;
    char line[FIXTURE_LINE_MAX];
    char strings[16][256];
    int count;
    dcpSize length;
    int index;

    if (!openFixture("strings.txt", &file))
    {
        return;
    }
    count = 0;
    while (readLine(file, line, FIXTURE_LINE_MAX) && count < 16)
    {
        if (line[0] == '\0')
        {
            continue;
        }
        length = (dcpSize)strlen(line);
        CHECK(length < sizeof(strings[0]));
        memcpy(strings[count], line, (size_t)length + 1);
        count++;
    }
    fclose(file);
    CHECK(count >= 10);
    CHECK(strcmp(strings[1], "hello hello hello") == 0);
    for (index = 0; index < count; index++)
    {
        checkByteFixtureRoundTrips((const dcpU8 *)strings[index], (dcpSize)strlen(strings[index]));
    }
}

static void testDictionaryFixture(void)
{
    static const char dictionary[] =
        "dictionary shared web assets with rolling matches and stable digests.";
    static const char prefix[] = "HTTP shared dictionary content: ";
    static const char suffix[] = " with change.";
    dcpU8 content[512];
    size_t contentLength;
    DCP_SharedDictionaryHint hint;
    DCP_BitOutput *encoded;
    DCP_BitInput *inputStream;
    DCP_BitInput *encodedStream;
    DCP_BitOutput *decoded;
    DCP_Status status;

    contentLength = 0;
    memcpy(content + contentLength, prefix, sizeof(prefix) - 1);
    contentLength += sizeof(prefix) - 1;
    memcpy(content + contentLength, dictionary, sizeof(dictionary) - 1);
    contentLength += sizeof(dictionary) - 1;
    memcpy(content + contentLength, suffix, sizeof(suffix) - 1);
    contentLength += sizeof(suffix) - 1;

    CHECK(DCP_SharedDictionaryHintInit(&hint, (const dcpU8 *)dictionary, sizeof(dictionary) - 1,
                                       (dcpU64)contentLength) == DCP_OK);
    encoded = DCP_NULL;
    decoded = DCP_NULL;
    inputStream = DCP_NULL;
    encodedStream = DCP_NULL;
    if (DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) != DCP_OK ||
        DCP_CreateByteArrayBitInput(&inputStream, content, (dcpSize)contentLength) != DCP_OK)
    {
        gFailures++;
        DCP_DestroyBitInput(inputStream);
        DCP_DestroyBitOutput(encoded);
        DCP_SharedDictionaryHintDestroy(&hint);
        return;
    }
    status = DCP_DcbEncode(encoded, inputStream, &hint);
    CHECK(status == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
    DCP_DestroyBitInput(inputStream);
    inputStream = DCP_NULL;
    if (status == DCP_OK &&
        DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded),
                                    DCP_BitOutputSize(encoded)) == DCP_OK &&
        DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK)
    {
        CHECK(DCP_DcbDecode(encodedStream, decoded, &hint) == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
        CHECK(DCP_BitOutputSize(decoded) == (dcpSize)contentLength);
        CHECK(memcmp(DCP_BitOutputData(decoded), content, contentLength) == 0);
    }
    DCP_DestroyBitInput(encodedStream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);

    encoded = DCP_NULL;
    decoded = DCP_NULL;
    encodedStream = DCP_NULL;
    inputStream = DCP_NULL;
    if (DCP_CreateByteArrayBitOutput(&encoded, DCP_NULL) == DCP_OK &&
        DCP_CreateByteArrayBitInput(&inputStream, content, (dcpSize)contentLength) == DCP_OK)
    {
        status = DCP_DczEncode(encoded, inputStream, &hint);
        CHECK(status == DCP_OK);
        CHECK(DCP_BitOutputFlushBits(encoded) == DCP_OK);
        DCP_DestroyBitInput(inputStream);
        inputStream = DCP_NULL;
        if (status == DCP_OK &&
            DCP_CreateByteArrayBitInput(&encodedStream, DCP_BitOutputData(encoded),
                                        DCP_BitOutputSize(encoded)) == DCP_OK &&
            DCP_CreateByteArrayBitOutput(&decoded, DCP_NULL) == DCP_OK)
        {
            CHECK(DCP_DczDecode(encodedStream, decoded, &hint) == DCP_OK);
            CHECK(DCP_BitOutputFlushBits(decoded) == DCP_OK);
            CHECK(DCP_BitOutputSize(decoded) == (dcpSize)contentLength);
            CHECK(memcmp(DCP_BitOutputData(decoded), content, contentLength) == 0);
        }
    }
    else
    {
        gFailures++;
    }
    DCP_DestroyBitInput(inputStream);
    DCP_DestroyBitInput(encodedStream);
    DCP_DestroyBitOutput(decoded);
    DCP_DestroyBitOutput(encoded);
    DCP_SharedDictionaryHintDestroy(&hint);
}

static void testCoreHelpers(void)
{
    DCP_Bit bit;
    DCP_BitBuffer *buffer;
    DCP_BitBuffer *sub;
    DCP_BitBuffer *joined;
    char text[32];
    dcpSize textLength;
    dcpU32 digits;
    dcpU32 bits;
    dcpU64 maximum;
    DCP_AdaptiveFrequencyModel *model;
    dcpU32 frequencies[256];
    dcpU32 cumulative[256];
    dcpU64 counts[256];
    dcpU32 symbol;
    dcpU32 index;
    DCP_BitOutput *output;
    DCP_BitInput *input;
    DCP_ArithmeticEncoder *encoder;
    DCP_ArithmeticDecoder *decoder;
    dcpU64 value;
    dcpU64 total;
    DCP_RoaringBitmap *bitmap;
    DCP_RoaringBitmap *bitmapRead;

    bit = DCP_BitFromInt(1);
    CHECK(DCP_BitValue(bit) == DCP_TRUE);
    CHECK(DCP_BitIntValue(bit) == 1);
    CHECK(DCP_BitCharValue(bit) == '1');
    CHECK(DCP_BitFromBool(DCP_FALSE).value == 0);
    CHECK(DCP_BitFromString("0").value == 0);
    CHECK(DCP_BitFromChar('1', &bit) == DCP_OK);
    CHECK(DCP_BitFromChar('2', &bit) == DCP_ERROR_INVALID_ARGUMENT);

    buffer = DCP_NULL;
    sub = DCP_NULL;
    joined = DCP_NULL;
    CHECK(DCP_BitBufferCreateFromString(&buffer, "1011", DCP_NULL) == DCP_OK);
    CHECK(DCP_BitBufferSizeInBits(buffer) == 4);
    CHECK(DCP_BitBufferSet(buffer, 1, DCP_BitFromInt(1)) == DCP_OK);
    CHECK(DCP_BitBufferToString(buffer, text, sizeof(text), &textLength) == DCP_OK);
    CHECK(textLength == 4 && strcmp(text, "1111") == 0);
    CHECK(DCP_BitBufferSubBuffer(buffer, 1, 3, &sub, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitBufferAppend(buffer, sub, &joined, DCP_NULL) == DCP_OK);
    CHECK(DCP_BitBufferSizeInBits(joined) == 6);
    DCP_BitBufferDestroy(joined);
    DCP_BitBufferDestroy(sub);
    DCP_BitBufferDestroy(buffer);

    CHECK(DCP_EntropyDigitsToHold(999, 10, &digits) == DCP_OK && digits == 3);
    CHECK(DCP_EntropyBitsToHoldU64(255, &bits) == DCP_OK && bits == 8);
    CHECK(DCP_EntropyBitsToHold(-7, &bits) == DCP_OK && bits == 4);
    CHECK(DCP_EntropyMaximumValue(8, &maximum) == DCP_OK && maximum == 255);

    model = DCP_NULL;
    CHECK(DCP_AdaptiveFrequencyModelCreate(&model, DCP_NULL) == DCP_OK);
    CHECK(DCP_AdaptiveFrequencyModelTotal(model) == 256);
    CHECK(DCP_AdaptiveFrequencyModelFrequency(model, 65) == 1);
    CHECK(DCP_AdaptiveFrequencyModelSymbolFor(model, 0, &symbol) == DCP_OK && symbol == 0);
    CHECK(DCP_AdaptiveFrequencyModelUpdate(model, 65) == DCP_OK);
    CHECK(DCP_AdaptiveFrequencyModelTotal(model) == 257);
    CHECK(DCP_AdaptiveFrequencyModelFrequency(model, 65) == 2);
    DCP_AdaptiveFrequencyModelDestroy(model);

    for (index = 0; index < 256U; index++)
    {
        counts[index] = 0;
    }
    counts[65] = 1;
    counts[66] = 3;
    CHECK(DCP_AnsFrequencyNormalize(counts, 4, frequencies) == DCP_OK);
    CHECK(frequencies[65] + frequencies[66] == DCP_ANS_TOTAL_FREQUENCY);
    CHECK(DCP_AnsFrequencyCumulative(frequencies, cumulative) == DCP_OK);
    CHECK(cumulative[0] == 0);
    CHECK(cumulative[255] == DCP_ANS_TOTAL_FREQUENCY - frequencies[255]);

    output = DCP_NULL;
    input = DCP_NULL;
    encoder = DCP_NULL;
    decoder = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_ArithmeticEncoderCreate(&encoder, output, DCP_NULL) == DCP_OK);
    for (index = 0; index < 64U; index++)
    {
        CHECK(DCP_ArithmeticEncoderEncode(encoder, (index & 1U) ? 1U : 0U, (index & 1U) ? 2U : 1U,
                                          2U) == DCP_OK);
    }
    CHECK(DCP_ArithmeticEncoderFinish(encoder) == DCP_OK);
    DCP_ArithmeticEncoderDestroy(encoder);
    CHECK(DCP_BitOutputWriteBits64(output, 32, 0) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_ArithmeticDecoderCreate(&decoder, input, DCP_NULL) == DCP_OK);
    total = 2;
    for (index = 0; index < 64U; index++)
    {
        CHECK(DCP_ArithmeticDecoderValue(decoder, total, &value) == DCP_OK);
        if ((index & 1U) != 0U)
        {
            CHECK(value == 1);
            CHECK(DCP_ArithmeticDecoderUpdate(decoder, 1, 2, total) == DCP_OK);
        }
        else
        {
            CHECK(value == 0);
            CHECK(DCP_ArithmeticDecoderUpdate(decoder, 0, 1, total) == DCP_OK);
        }
    }
    DCP_ArithmeticDecoderDestroy(decoder);
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);

    bitmap = DCP_NULL;
    bitmapRead = DCP_NULL;
    CHECK(DCP_RoaringBitmapCreate(&bitmap, DCP_NULL) == DCP_OK);
    CHECK(DCP_RoaringBitmapAdd(bitmap, 0) == DCP_OK);
    CHECK(DCP_RoaringBitmapAdd(bitmap, 65535) == DCP_OK);
    CHECK(DCP_RoaringBitmapAdd(bitmap, 65536) == DCP_OK);
    CHECK(DCP_RoaringBitmapAdd(bitmap, 0xFFFFFFFFU) == DCP_OK);
    output = DCP_NULL;
    input = DCP_NULL;
    CHECK(DCP_CreateByteArrayBitOutput(&output, DCP_NULL) == DCP_OK);
    CHECK(DCP_RoaringBitmapWrite(output, bitmap) == DCP_OK);
    CHECK(DCP_BitOutputFlushBits(output) == DCP_OK);
    CHECK(DCP_CreateByteArrayBitInput(&input, DCP_BitOutputData(output),
                                      DCP_BitOutputSize(output)) == DCP_OK);
    CHECK(DCP_RoaringBitmapRead(&bitmapRead, input, DCP_NULL) == DCP_OK);
    CHECK(bitmapRead != DCP_NULL);
    if (bitmapRead != DCP_NULL)
    {
        dcpU64 cardinality;
        CHECK(DCP_RoaringBitmapCardinality(bitmapRead, &cardinality) == DCP_OK);
        CHECK(cardinality == 4);
        DCP_RoaringBitmapDestroy(bitmapRead);
    }
    DCP_DestroyBitInput(input);
    DCP_DestroyBitOutput(output);
    DCP_RoaringBitmapDestroy(bitmap);
}

int main(void)
{
    testGoldenFixture();
    testCodecsFixture();
    testCoreFixture();
    testBytesFixture();
    testStringsFixture();
    testDictionaryFixture();
    testCoreHelpers();

    if (gFailures != 0)
    {
        printf("%d fixture test(s) failed\n", gFailures);
        return 1;
    }
    printf("all fixture tests passed\n");
    return 0;
}
