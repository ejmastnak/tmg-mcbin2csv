#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>

// To hold a line from metadata file
#define META_BUFSIZE (32)

// To hold name of a channel, e.g. "FILE_LOG_TIMESTAMP"
#define CHANNEL_BUFSIZE (32)

// Magic prefix for channel names in metadata file
#define CHANNEL_PREFIX ("FILE_LOG_")
#define CHANNEL_PREFIX_LEN (9)

typedef enum channel_id channel_id;
enum channel_id {
    TIMESTAMP,
    BATVOLT,
    SYSTEMP,
    EXTRIG,
    INAN01,
    INAN02,
    INAN03,
    INAN04,
    ACC1X,
    ACC1Y,
    ACC1Z,
    GYR1X,
    GYR1Y,
    GYR1Z,
    GYR1T,
    MAG1X,
    MAG1Y,
    MAG1Z,
    ACC2X,
    ACC2Y,
    ACC2Z,
    CHECKSUM,
    ENDMARKER,
    NUM_CHANNELS,
};

typedef enum type_id type_id;
enum type_id { UINT32, INT16, };

typedef struct channel channel;
struct channel {
    char name[CHANNEL_BUFSIZE];
    int enabled;
    type_id type;
    unsigned size;
    double scale;
    char* format;
};

channel channels[NUM_CHANNELS] = {
    [TIMESTAMP] = {.name = "TIMESTAMP", .enabled = 0, .type = UINT32, .size = 4, .scale = 1.0e6, .format = "%.6f", },
    [BATVOLT] = {.name = "BATVOLT", .enabled = 0, .type = INT16, .size = 2, .scale = 1000.0, .format = "%.3f", },
    [SYSTEMP] = {.name = "SYSTEMP", .enabled = 0, .type = INT16, .size = 2, .scale = 256.0, .format = "%.3f", },
    [EXTRIG] = {.name = "EXTRIG", .enabled = 0, .type = INT16, .size = 2, .scale = 1.0, .format = "%.0f", },
    [INAN01] = {.name = "INAN01", .enabled = 0, .type = INT16, .size = 2, .scale = 1241.212, .format = "%.3f", },
    [INAN02] = {.name = "INAN02", .enabled = 0, .type = INT16, .size = 2, .scale = 1241.212, .format = "%.3f", },
    [INAN03] = {.name = "INAN03", .enabled = 0, .type = INT16, .size = 2, .scale = 1241.212, .format = "%.3f", },
    [INAN04] = {.name = "INAN04", .enabled = 0, .type = INT16, .size = 2, .scale = 1241.212, .format = "%.3f", },
    [ACC1X] = {.name = "ACC1X", .enabled = 0, .type = INT16, .size = 2, .scale = 2666.667, .format = "%.3f", },
    [ACC1Y] = {.name = "ACC1Y", .enabled = 0, .type = INT16, .size = 2, .scale = 2666.667, .format = "%.3f", },
    [ACC1Z] = {.name = "ACC1Z", .enabled = 0, .type = INT16, .size = 2, .scale = 2666.667, .format = "%.3f", },
    [GYR1X] = {.name = "GYR1X", .enabled = 0, .type = INT16, .size = 2, .scale = 14.376, .format = "%.3f", },
    [GYR1Y] = {.name = "GYR1Y", .enabled = 0, .type = INT16, .size = 2, .scale = 14.376, .format = "%.3f", },
    [GYR1Z] = {.name = "GYR1Z", .enabled = 0, .type = INT16, .size = 2, .scale = 14.376, .format = "%.3f", },
    [GYR1T] = {.name = "GYR1T", .enabled = 0, .type = INT16, .size = 2, .scale = 1.0, .format = "%.3f", },
    [MAG1X] = {.name = "MAG1X", .enabled = 0, .type = INT16, .size = 2, .scale = 1.0, .format = "%.3f", },
    [MAG1Y] = {.name = "MAG1Y", .enabled = 0, .type = INT16, .size = 2, .scale = 1.0, .format = "%.3f", },
    [MAG1Z] = {.name = "MAG1Z", .enabled = 0, .type = INT16, .size = 2, .scale = 1.0, .format = "%.3f", },
    [ACC2X] = {.name = "ACC2X", .enabled = 0, .type = INT16, .size = 2, .scale = 16000.0, .format = "%.3f", },
    [ACC2Y] = {.name = "ACC2Y", .enabled = 0, .type = INT16, .size = 2, .scale = 16000.0, .format = "%.3f", },
    [ACC2Z] = {.name = "ACC2Z", .enabled = 0, .type = INT16, .size = 2, .scale = 16000.0, .format = "%.3f", },
    [CHECKSUM] = {.name = "CHECKSUM", .enabled = 0, .type = INT16, .size = 2, .scale = 1.0, .format = "%.0f", },
    [ENDMARKER] = {.name = "ENDMARKER", .enabled = 0, .type = INT16, .size = 2, .scale = 1.0, .format = "%.0f", },
};

