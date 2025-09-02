SRC_DIR := src
BIN_DIR := bin
INCLUDE_DIR := include

CC := gcc
CFLAGS := -I$(INCLUDE_DIR) -Wall

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

mcbin2csv: $(BIN_DIR)
	$(CC) $(CFLAGS) $(SRC_DIR)/mcbin2csv.c -o $(BIN_DIR)/mcbin2csv
