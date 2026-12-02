CC      := gcc
CFLAGS  := -O2 -Wall -Wextra -std=c11
LDFLAGS := -lm

TARGET  := eme_planner
SRCS    := eme_planner.c
OBJS    := $(SRCS:.c=.o)

# Handle Windows executable extension if compiling under MinGW/Cygwin
ifeq ($(OS),Windows_NT)
    TARGET := $(TARGET).exe
    RM     := del /Q
else
    RM     := rm -f
endif

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	$(RM) $(OBJS) $(TARGET)
