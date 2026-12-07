# BR-DRUM LV2 Plugin
# Standalone build using pkg-config

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -fPIC -DPIC
CFLAGS += $(shell pkg-config --cflags lv2)
CFLAGS += -I../.. -I../../core

LDFLAGS = -shared
LIBS = $(shell pkg-config --libs lv2) -lm -L../../build/core -lbr-drum-core

TARGET = br-drum.lv2/br-drum.so
BUNDLE = br-drum.lv2

SRCS = plugin.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	mkdir -p $(BUNDLE)
	$(CC) $(LDFLAGS) -o $@ $^ $(LIBS)
	cp manifest.ttl $(BUNDLE)/

$(OBJS): %.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
	rm -rf $(BUNDLE)

install: $(TARGET)
	mkdir -p ~/.lv2
	cp -r $(BUNDLE) ~/.lv2/

.PHONY: all clean install