
CC = gcc

CFLAGS = -O2 -Wall -I"C:/msys64/ucrt64/include"

LDFLAGS = -L"C:/msys64/ucrt64/lib"

LIBS = -lraylib -lopengl32 -lgdi32 -lwinmm

TARGET = sudoku.exe
SOURCE = src/main.c

all:
	$(CC) $(SOURCE) -o $(TARGET) $(CFLAGS) $(LDFLAGS) $(LIBS)

run: all
	./$(TARGET)

clean:
	del $(TARGET)
