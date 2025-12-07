CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -g
INCLUDES = -Iinclude
SRCDIR = src
OBJDIR = obj
BINDIR = bin

DAEMON_SRCS = $(SRCDIR)/main_daemon.c $(SRCDIR)/config.c $(SRCDIR)/physics.c \
              $(SRCDIR)/aircraft_db.c $(SRCDIR)/daemon.c $(SRCDIR)/server.c \
              $(SRCDIR)/json_proto.c $(SRCDIR)/utils.c

CLIENT_SRCS = $(SRCDIR)/main_client.c $(SRCDIR)/json_proto.c

DAEMON_OBJS = $(DAEMON_SRCS:$(SRCDIR)/%.c=$(OBJDIR)/%.o)
CLIENT_OBJS = $(CLIENT_SRCS:$(SRCDIR)/%.c=$(OBJDIR)/%.o)

.PHONY: all clean daemon client directories

all: directories daemon client

directories:
	@mkdir -p $(OBJDIR) $(BINDIR)

daemon: directories $(BINDIR)/lift_daemon

client: directories $(BINDIR)/lift_client

$(BINDIR)/lift_daemon: $(DAEMON_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ -lm

$(BINDIR)/lift_client: $(CLIENT_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(OBJDIR)/%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -rf $(OBJDIR) $(BINDIR)

