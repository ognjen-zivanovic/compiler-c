CC = gcc
CFLAGS = -Wall -Iinclude -fsanitize=address -g 
SRC = $(wildcard src/*.c)
OBJ = $(SRC:.c=.o)
TARGET = bin/compiler

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) -o $@  $^ $(CFLAGS)

clean:
	rm -f $(OBJ) $(TARGET)

