CC = gcc
CFLAGS = -Wall -Wextra -O2 -g
INCLUDES = -Iinclude

SRCS = src/main.c src/lexer.c src/parser.c src/exec.c src/builtin.c src/utils.c src/signal.c
OBJS = $(SRCS:.c=.o)

TARGET = minish

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
