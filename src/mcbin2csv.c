#include "mcbin2csv.h"

/**
 * Reads metadata file, determines which channels are enabled, and returns the
 * number of bytes in a frame of measurement data. corresponding byte format of
 */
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

int parse(char* bin_fname, char* meta_fname, char* out_fname) {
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
    fprintf(fp_out, "# ");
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

int main(int argc, char* argv[argc]) {
    if (!is_little_endian()) {
        fputs("This program only works on little-endian machines. Exiting.\n", stderr);
        return EXIT_FAILURE;
    }

    if (argc != 4) {
        fputs("Error: incorrect number of command line arguments.\n", stderr);
        fputs("Usage: mcbin2csv measurement.bin measurement.meta output.csv\n", stderr);
        return EXIT_FAILURE;
    }

    char* bin_fname = argv[1];
    char* meta_fname = argv[2];
    char* out_fname = argv[3];

    return parse(bin_fname, meta_fname, out_fname);
}
