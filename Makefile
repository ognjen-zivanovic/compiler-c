CC = gcc
CFLAGS = -Wall -Iinclude -fsanitize=address -g 
SRC = $(wildcard src/*.c)
OBJ = $(SRC:.c=.o)
TARGET = bin/compiler

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) -o bin/$@  $^ $(CFLAGS)

clean:
	rm -f $(OBJ) $(TARGET)

run: $(TARGET) 
	 ./$(TARGET) input/lexer >bin/program.s && as -o bin/program.o bin/program.s && gcc -no-pie -fno-lto -fsanitize=address -o bin/program bin/program.o && ./bin/program 
