#!/usr/bin/env python

"""
This script is meant for investigating the structure of the binary data
file during development, since Python is easier to iterate in than C.

The actual "production" program for the binary -> CSV is `bin2csv.c`.

Scope of program: 

"""

import sys
from pathlib import Path
import warnings
import struct
import yaml
import numpy as np

CHANNEL_FORMAT_YAML = "channels.yaml"
CHANNEL_PREFIX = "FILE_LOG_"
LITTLE_ENDIAN = "<"
CHANNEL_ON = 1

DATA_DIR = Path("../data")
OUTPUT_DIR = Path("../out")


def get_metadata(meta_path):
    """ Returns metadata from measurement metadata file.

    Relevant part of metadata file looks something like this:

    FILE_LOG_ACC1X 1
    FILE_LOG_ACC1Y 1
    FILE_LOG_ACC1Z 1
    FILE_LOG_GYR1X 0
    FILE_LOG_GYR1Y 0
    FILE_LOG_GYR1Z 0

    Lines ending with 1 are "on".

    Identifies active channels, then returns relevant metadata.

    Returns
    -------
    metadata : dict
        Dictionary of measurement metadata with keys:
          - 'record_format': `struct`-compatible format string, e.g. "<Ihhhh"
          - 'record_size': size in bytes of one record (aka row/sample)
          - 'scale_factors': channel-wise scale factors to scaling raw sensor readings to floats
          - 'format_strings': channel-wise format strings for printing to CSV
          - 'csv_header': human-readable channel names for use as a CSV header
          - 'channel_names': equivalent of csv_header, but as a list of strings

    """
    channels = {}
    with open(meta_path, 'r') as file:
        for line in file:
            if not line.startswith(CHANNEL_PREFIX):
                continue
            parts = line.strip().split()
            assert len(parts) == 2, "Unexpected metadata file line: {}".format(line)
            name, val = parts[0], int(parts[1])
            channels[name.replace(CHANNEL_PREFIX, '')] = val

    with open(CHANNEL_FORMAT_YAML, "r") as file:
        format_dict = yaml.safe_load(file)

    # Build up record format...
    record_format = "<"  # little endian
    scale_factors = []
    format_strings = []
    channel_names = []
    for key in channels.keys():
        if channels.get(key) == CHANNEL_ON:
            channel_names.append(key)
            record_format += format_dict.get(key)['struct_format']
            scale_factors.append(format_dict.get(key)['scale'])
            format_strings.append(format_dict.get(key)['print_format'])
    csv_header = ",".join(channel_names)

    return {
      'record_format': record_format,
      'record_size': struct.calcsize(record_format),
      'scale_factors': scale_factors,
      'format_strings': format_strings,
      'channel_names': channel_names,
      'csv_header': csv_header,
    }

    return channels


def bin2arr(bin_path, metadata, scale=True, start_time_at_zero=True):
    """
    Returns a Numpy array containing the parsed data in the binary file
    (`bin_path`, `meta_path`).

    Parameters
    ----------
    bin_path : pathlib.Path
        Path of binary file.
    metadata : dict
        Dictionary holding measurement metadata.
    scale : bool
        Controls whether raw (integer) sensor value are multiplied by their
        scale factors to get "floating point" values.
    start_time_at_zero : bool
        If True, subtracts first timestamp value from timestamp channel, which
        effectively starts measurement time at zero>
        

    Returns
    -------
    data : ndarray
        2D Numpy array containing parsed values of binary data in bin_path.
        Data type is set to float64 homogeneously through to avoid having to
        use a structure array; It is up to the client to interpret these as the
        appropriate data type if desired; I'm not using strict type enforcement
        here because the point of this script is fast prototyping.
        
    """
    data = []

    with open(bin_path, 'rb') as bin_file:
        while True:
            record = bin_file.read(metadata['record_size'])
            if not record:
                break
            data.append(struct.unpack(metadata['record_format'], record))

    arr = np.array(data, dtype=np.float64)
    if scale:
        arr /= metadata['scale_factors']

    if start_time_at_zero:
        arr[:, 0] -= arr[0, 0]

    return arr


def ndarray2csv(csv_path, arr, metadata):
    """
    Writes the data in ndarray `arr` to the CSV file `csv_path`.

    Parameters
    ----------
    arr : ndarray
        2D ndarray as returned by bin2arr
    csv_path : pathlib.Path
        Path of output CSV file.
    metadata : dict
        Dictionary holding measurement metadata; see `get_metadata`.

    """
    np.savetxt(csv_path, arr, delimiter=",", header=metadata['csv_header'], fmt=metadata['format_strings'])


def get_scale_factors(parsed, reference):
    """
    Used to find scale factors by which raw integer sensor values are
    divided to get human-facing "decimal" values.

    The function performs element-by-element division of parallel data points
    in the Numpy arrays `parsed` and `reference`, and uses np.nanmean to ignore
    NaNs caused by divide by zero errors from rows with zeros.

    Parameters
    ----------
    parsed : ndarray
        2D Numpy array containing parsed but unscaled values of binary data.
    reference : ndarray
        2D Numpy array containing scaled, referential values for the original
        binary data from which `parsed` was parsed.

    """
    return np.nanmean(parsed/reference, axis=0)


def find_scale_factors():
    """
    Meant to be used in the initial research phase to find scale factors used
    to convert raw ADC values to calibrated floating point values.

    Output is one scale factor per MC sensor channel, e.g. 

        [1000000.000000, 1000.000000, 256.000000, 1.000000, 1241.212209, 1241.211969, 1241.212106, 1241.211844, 2666.666667, 2666.666667, 2666.666667, 16000.000000, 16000.000000, 16000.000000, 1.000000]

    These values can then be hardcoded and used for all future data.

    Both prints scale factors to console and saves to a text file.

    """
    meta_path = DATA_DIR / "data.meta"
    bin_path = DATA_DIR / "data.bin"
    data_path = DATA_DIR / "data.csv"
    output_path = OUTPUT_DIR / "scale-factors.txt"

    metadata = get_metadata(meta_path)
    parsed = bin2arr(bin_path, metadata, scale=False, start_time_at_zero=True)
    reference = np.loadtxt(data_path, delimiter=',')

    scale_factors = get_scale_factors(parsed, reference)

    with open(output_path, 'w') as file:
        for i in range(len(scale_factors)):
            line = "{}: {:.3f}\n".format(metadata['channel_names'][i], scale_factors[i])
            print(line, end='')
            file.write(line)
    print("Wrote scale factors to {}".format(output_path))


def parse(bin_path, meta_path, scale=True, start_time_at_zero=True):
    """ Parses the inputted binary data

    Parameters
    ----------
    bin_path : pathlib.Path
        Path of binary data file.
    meta_path : pathlib.Path
        Metadata associated with data in `bin_path`.
    scale : bool
        Controls whether raw (integer) sensor value are multiplied by their
        scale factors to get "floating point" values.
    start_time_at_zero : bool
        If True, subtracts first timestamp value from timestamp channel, which
        effectively starts measurement time at zero>

    Returns
    -------
    parsed : ndarray
        2D Numpy array of data parsed from binary data in `bin_path`.

    """
    scale = scale
    start_time_at_zero = start_time_at_zero
    metadata = get_metadata(meta_path)
    return bin2arr(bin_path, metadata, scale=scale, start_time_at_zero=start_time_at_zero)
    

def main():
    bin_path = DATA_DIR / "data.bin"
    meta_path = DATA_DIR / "data.meta"
    output_path = OUTPUT_DIR / "data-parsed.csv"
    reference_path = DATA_DIR / "data.csv"

    scale = True
    start_time_at_zero = True
    save_csv = False

    parsed = parse(bin_path, meta_path, scale=scale, start_time_at_zero=start_time_at_zero)

    # Save as CSV
    metadata = get_metadata(meta_path)
    ndarray2csv(output_path, parsed, metadata)
    print("Wrote output to {}".format(output_path))

    # Test correctness of parsing
    reference = np.loadtxt(reference_path, delimiter=',')

    if start_time_at_zero:
        reference[:, 0] -= reference[0, 0]

    diff = reference - parsed
    decimals = 6

    print("\nDifferences between parsed and reference:")
    print(np.round(np.mean(diff, axis=0)))


if __name__ == "__main__":
    # find_scale_factors()
    main()

