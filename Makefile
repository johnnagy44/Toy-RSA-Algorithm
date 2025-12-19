CC      = gcc
CFLAGS  = -O3 -std=c11 -Wall -Wextra -Iinc
TARGET  = RSA

SRC = \
    src/main.c \
    src/hex_io.c \
    src/number_theory.c \
    src/montgomery.c \
    src/rsa.c

OBJ = $(SRC:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all clean
