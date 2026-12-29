# ╔══════════════════════════════════════╗
# ║       C-CASINO — Makefile            ║
# ╚══════════════════════════════════════╝

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -O2 -D_XOPEN_SOURCE=500
LDFLAGS =
INCLUDE = -Iinclude

SRCDIR  = src
BUILDDIR = build
TARGET  = casino

SOURCES = $(SRCDIR)/main.c \
          $(SRCDIR)/card.c   \
          $(SRCDIR)/tui.c    \
          $(SRCDIR)/blackjack.c

OBJECTS = $(patsubst $(SRCDIR)/%.c,$(BUILDDIR)/%.o,$(SOURCES))

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^

$(BUILDDIR)/%.o: $(SRCDIR)/%.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $(INCLUDE) -c $< -o $@

$(BUILDDIR):
	mkdir -p $(BUILDDIR)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILDDIR) $(TARGET)
