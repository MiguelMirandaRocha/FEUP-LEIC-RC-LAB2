CC = gcc
CFLAGS = -Wall -Wextra

BIN = bin
SRC = src

.PHONY: all clean
all: $(BIN)/download

$(BIN)/download: $(SRC)/*.c $(SRC)/*.h
	mkdir -p $(BIN)
	$(CC) $(CFLAGS) -o $@ $(SRC)/*.c

clean:
	rm -rf $(BIN)
