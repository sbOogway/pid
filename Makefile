# Compiler
CC = cc
# Compiler flags
CFLAGS = -Wall -g
# Source files
# SRC = main.c file1.c file2.c
SRC = $(wildcard src/*.c src/lib/*.c src/lib/devices/*.c)
# Object files
OBJ = $(SRC:.c=.o)
# Target executable
TARGET = pid

# Default rule
all: $(TARGET)

# Linking the object files to create the executable
$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET)

# Compiling source files to object files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean rule
clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all clean