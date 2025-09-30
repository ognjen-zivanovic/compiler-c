CC = gcc
CFLAGS = -Wall -Iinclude -fsanitize=address -g 
SRC = $(wildcard src/*.c)
OBJ = $(patsubst src/%.c, bin/%.o, $(SRC))
TARGET = bin/compiler

all: $(TARGET)
$(TARGET): $(OBJ)
	$(CC) -o $@ $^ $(CFLAGS)

bin/%.o: src/%.c | bin
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f bin/*.o $(TARGET) bin/program.s bin/program.o bin/program

run: $(TARGET) 
	 ./$(TARGET) input/compiler >bin/program.s && as -o bin/program.o bin/program.s && gcc -no-pie -fno-lto -fsanitize=address -o bin/program bin/program.o && ./bin/program 
