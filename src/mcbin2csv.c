#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>

#define FNAME_LEN (128)
#define META_BUFSIZE (32)
#define CHANNEL_BUFSIZE (32)
#define CHANNEL_PREFIX ("FILE_LOG_")
#define CHANNEL_PREFIX_LEN (9)
#define CHANNEL_TIMESTAMP ("FILE_LOG_TIMESTAMP")
#define CHANNEL_TIMESTAMP_LEN (18)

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
    EOL,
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
    [INAN01] = {.name = "INAN01", .enabled = 0, .type = INT16, .size = 2, .scale = 1241.2, .format = "%.6f", },
    [INAN02] = {.name = "INAN02", .enabled = 0, .type = INT16, .size = 2, .scale = 1241.2, .format = "%.6f", },
    [INAN03] = {.name = "INAN03", .enabled = 0, .type = INT16, .size = 2, .scale = 1241.2, .format = "%.6f", },
    [INAN04] = {.name = "INAN04", .enabled = 0, .type = INT16, .size = 2, .scale = 1241.2, .format = "%.6f", },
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
    [EOL] = {.name = "EOL", .enabled = 0, .type = INT16, .size = 2, .scale = 1.0, .format = "%.0f", },
};

int parse_frame_format(char* fname) {
    size_t bytes_per_frame = 0;

    FILE *fp = fopen(fname, "r");
    if (!fp) {
        perror("Failed to open file");
        return -1;
    }

    char buffer[META_BUFSIZE] = {0};
    unsigned channel_idx = 0;
    while (fgets(buffer, sizeof(buffer), fp)) {
        if (strncmp(buffer, CHANNEL_PREFIX, CHANNEL_PREFIX_LEN) == 0) {
            // Given e.g. "FILE_LOG_ACC1X 1" or "FILE_LOG_GYR1Z 0", determine if
            // corresponding channel is enabled or disabled.
            char *space = strchr(buffer, ' ');
            if (!space) {
                fprintf(stderr, "Failed to parse metadata file line: %s", buffer);
                bytes_per_frame = -1;
                goto cleanup;
            }
            char onoff = *(space + 1);
            if (onoff != '0' && onoff != '1') {
                fprintf(stderr, "Failed to parse metadata file line: %s", buffer);
                bytes_per_frame = -1;
                goto cleanup;
            }
            if (onoff == '1') {
                channels[channel_idx].enabled = 1;
                bytes_per_frame += channels[channel_idx].size;
            } else channels[channel_idx].enabled = 0;
            channel_idx++;
        }
    }

cleanup:
    fclose(fp);
    return bytes_per_frame;
}

static int is_little_endian() {
    uint16_t endian_test = 1;
    uint8_t* endian_ptr = (uint8_t*) &endian_test;
    return *endian_ptr == 1;
}

int main(int argc, char* argv[argc]) {
    if (!is_little_endian()) {
        fputs("This program only works on little-endian machines. Exiting.\n", stderr);
        return EXIT_FAILURE;
    }

    if (argc != 4) {
        fputs("Error: incorrect number of command line arguments.\n", stderr);
        fputs("Usage: mcbin2csv measurement.bin measurement.meta output.csv", stderr);
    }

    char* bin_fname = argv[1];
    char* meta_fname = argv[2];
    char* out_fname = argv[3];

    int exitcode = EXIT_SUCCESS;
    uint8_t* row = (void*)0;
    FILE* fp_in = (void*)0;
    FILE* fp_out = (void*)0;

    // Determines which channels are enabled and computes bytes per frame
    size_t bytes_per_frame = parse_frame_format(meta_fname);
    if (bytes_per_frame < 0) {
        exitcode = EXIT_FAILURE;
        fputs("Error reading metadata file.\n", stderr);
        goto cleanup;
    }

    // It will be helpful later to know the last enabled channel
    size_t last_channel = 0;
    for (size_t i = 0; i < NUM_CHANNELS; i++) {
        if (channels[i].enabled) last_channel = i;
    }

    row = calloc(bytes_per_frame, sizeof(uint8_t));
    uint32_t timestamp0 = 0;

    fp_in = fopen(bin_fname, "rb");
    fp_out = fopen(out_fname, "w");

    // Dedicated read of first timestamp to get offset for future times
    if (fread(&timestamp0, sizeof(uint32_t), 1, fp_in) == 0) {
        exitcode = EXIT_FAILURE;
        fputs("Error: empty file.\n", stderr);
        goto cleanup;
    }
    rewind(fp_in);

    // Print CSV header
    for (size_t c = 0; c < last_channel; c++) {
        if (channels[c].enabled) fprintf(fp_out, "%s,", channels[c].name);
    }
    fprintf(fp_out, "%s\n", channels[last_channel].name);

    unsigned bytes_processed;
    while (1) {
        if (fread(row, sizeof(uint8_t), bytes_per_frame, fp_in) < bytes_per_frame) break;
        bytes_processed = 0;
        for (size_t c = 0; c <= last_channel; c++) {
            if (!channels[c].enabled) continue;
            switch (channels[c].type) {
                case UINT32: {
                    uint32_t val = *((uint32_t*) (row + bytes_processed));
                    if (c == TIMESTAMP) val -= timestamp0;
                    fprintf(fp_out, channels[c].format, val/channels[c].scale);
                    bytes_processed += channels[c].size;
                    break;
                }
                case INT16: {
                    int16_t val = *((int16_t*) (row + bytes_processed));
                    fprintf(fp_out, channels[c].format, val/channels[c].scale);
                    bytes_processed += channels[c].size;
                    break;
                }
                default: {
                    exitcode = EXIT_FAILURE;
                    fprintf(stderr, "Error: unrecognized data type (%d) for channel %zu.", channels[c].type, c);
                    goto cleanup;
                };
            }
            // Print CSV separator, or new line for last channel
            fprintf(fp_out, "%s", c == last_channel ? "\n" : ",");
        }
    }

cleanup:
    if (fp_in) fclose(fp_in);
    if (fp_out) fclose(fp_out);
    free(row);
    return exitcode;
}
