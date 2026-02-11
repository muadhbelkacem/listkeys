CC = gcc
CFLAGS = -Wall -Wextra
SRC = main.c
TARGET_DIR = build
TARGET = $(TARGET_DIR)/listkeys
PREFIX = /usr/local

.PHONY: all clean run install uninstall

all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p $(TARGET_DIR)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

run: all
	./$(TARGET) examples/app.json

install: all
	mkdir -p $(DESTDIR)$(PREFIX)/bin
	cp -f $(TARGET) $(DESTDIR)$(PREFIX)/bin/listkeys
	chmod 755 $(DESTDIR)$(PREFIX)/bin/listkeys

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/listkeys

clean:
	rm -rf $(TARGET_DIR)
