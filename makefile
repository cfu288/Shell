CC = gcc
RM = rm
# -g: Debugging; -Wall: compiler warnings
CFLAGS = -g -Wall 
TARGET = cs350sh
all:$(TARGET)

$(TARGET): $(TARGET).c
	$(CC) $(CFLAGS) -o $(TARGET) $(TARGET).c
	$(CC) $(CFLAGS) -o prog prog.c
	$(CC) $(CFLAGS) -o in in.c

clean:
	$(RM) $(TARGET) prog in
