# Makefile for UDP Traffic Generator
# No sudo required - uses standard system libraries

CC = gcc
CFLAGS = -Wall -Wextra -O3 -march=native -pthread
LDFLAGS = -lcurl -ljson-c -pthread

TARGET = udp_traffic_gen
SOURCES = main.c utils.c payload.c memory.c socket.c thread.c
OBJECTS = $(SOURCES:.c=.o)
HEADERS = common.h

.PHONY: all clean install

all: $(TARGET)

$(TARGET): $(OBJECTS)
	@echo "Linking $(TARGET)..."
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS) $(LDFLAGS)
	@echo "Build complete: $(TARGET)"

%.o: %.c $(HEADERS)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	@echo "Cleaning build files..."
	rm -f $(OBJECTS) $(TARGET)
	@echo "Clean complete"

install: $(TARGET)
	@echo "Installation:"
	@echo "  Copy $(TARGET) to your desired location"
	@echo "  Example: cp $(TARGET) /usr/local/bin/"
	@echo "  Note: Installation to system directories requires sudo"

run: $(TARGET)
	@echo "Running $(TARGET)..."
	./$(TARGET)

# Debug build
debug: CFLAGS = -Wall -Wextra -g -pthread -DDEBUG
debug: clean $(TARGET)
	@echo "Debug build complete"

# Check for memory leaks (requires valgrind)
memcheck: $(TARGET)
	valgrind --leak-check=full --show-leak-kinds=all ./$(TARGET)

# Show build info
info:
	@echo "UDP Traffic Generator Build Configuration"
	@echo "========================================"
	@echo "Compiler: $(CC)"
	@echo "CFLAGS: $(CFLAGS)"
	@echo "LDFLAGS: $(LDFLAGS)"
	@echo "Target: $(TARGET)"
	@echo "Sources: $(SOURCES)"
	@echo ""
	@echo "Available targets:"
	@echo "  make          - Build the program"
	@echo "  make clean    - Remove build files"
	@echo "  make debug    - Build with debug symbols"
	@echo "  make run      - Build and run the program"
	@echo "  make memcheck - Run with valgrind (if installed)"
	@echo "  make info     - Show this information"
