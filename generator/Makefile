CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -Wno-unused-parameter
SOURCES := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)

all: bin/wfc_smb bin/wfc_sml bin/wfc_ki

bin/wfc_smb: $(SOURCES) $(HEADERS)
	@mkdir -p bin
	$(CC) $(CFLAGS) -o $@ $(SOURCES) -lm

bin/wfc_sml: $(SOURCES) $(HEADERS)
	@mkdir -p bin
	$(CC) $(CFLAGS) -DTILE_ROWS=16 -o $@ $(SOURCES) -lm

bin/wfc_ki: $(SOURCES) $(HEADERS)
	@mkdir -p bin
	$(CC) $(CFLAGS) -DGAME_KI -DTILE_ROWS=16 -o $@ $(SOURCES) -lm

clean:
	rm -rf bin

.PHONY: all clean
