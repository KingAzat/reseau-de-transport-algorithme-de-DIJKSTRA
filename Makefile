CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -Werror -g
TARGET  = reseau
SRCDIR  = src
SRCS    = $(SRCDIR)/main.c   \
          $(SRCDIR)/station.c \
          $(SRCDIR)/edge.c    \
          $(SRCDIR)/graph.c   \
          $(SRCDIR)/io.c
OBJS    = $(SRCS:.c=.o)

.PHONY: all clean valgrind

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(SRCDIR)/%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)

valgrind: $(TARGET)
	valgrind --leak-check=full --error-exitcode=1 ./$(TARGET) tests/example.net
