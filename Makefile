# Makefile for Multi-Threaded Download Manager
# Operating Systems Project - Fall 2025
# UET Lahore, Department of Computer Science

# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -g -pthread
LDFLAGS = -lpthread -lrt

# Source files
SOURCES = main.c download_manager.c scheduler.c thread_pool.c ipc.c sync.c
HEADERS = download_manager.h

# Object files
OBJECTS = $(SOURCES:.c=.o)

# Executable names
TARGET = download_manager
WORKER = download_worker

# Default target - build both executables
all: $(TARGET) $(WORKER)

# Link object files to create main executable
$(TARGET): $(OBJECTS)
	@echo "╔══════════════════════════════════════════════════════════╗"
	@echo "║          Linking Multi-Threaded Download Manager         ║"
	@echo "╚══════════════════════════════════════════════════════════╝"
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS) $(LDFLAGS)
	@echo "✓ Main executable built: ./$(TARGET)"

# Build the worker executable (for exec() demonstration)
$(WORKER): download_worker.c
	@echo "╔══════════════════════════════════════════════════════════╗"
	@echo "║          Building Download Worker (for exec())           ║"
	@echo "╚══════════════════════════════════════════════════════════╝"
	$(CC) $(CFLAGS) -o $(WORKER) download_worker.c $(LDFLAGS)
	@echo "✓ Worker executable built: ./$(WORKER)"
	@echo ""
	@echo "✓ Build successful!"
	@echo "  Run with: ./$(TARGET)"
	@echo "  Or with custom thread count: ./$(TARGET) <num_threads>"
	@echo ""

# Compile source files to object files
%.o: %.c $(HEADERS)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	@echo "Cleaning build artifacts..."
	rm -f $(OBJECTS) $(TARGET) $(WORKER)
	@echo "✓ Clean complete!"

# Rebuild from scratch
rebuild: clean all

# Run the program
run: $(TARGET)
	./$(TARGET)

# Run with specific number of threads
run3: $(TARGET)
	./$(TARGET) 3

run5: $(TARGET)
	./$(TARGET) 5

# Debug build with extra symbols
debug: CFLAGS += -DDEBUG -g3
debug: rebuild

# Check for memory leaks with Valgrind
memcheck: $(TARGET)
	valgrind --leak-check=full --show-leak-kinds=all ./$(TARGET)

# Display help
help:
	@echo ""
	@echo "╔══════════════════════════════════════════════════════════╗"
	@echo "║     Multi-Threaded Download Manager - Build System       ║"
	@echo "╠══════════════════════════════════════════════════════════╣"
	@echo "║ Available targets:                                       ║"
	@echo "║                                                          ║"
	@echo "║   make         - Build the project                       ║"
	@echo "║   make clean   - Remove build artifacts                  ║"
	@echo "║   make rebuild - Clean and rebuild                       ║"
	@echo "║   make run     - Build and run with default threads      ║"
	@echo "║   make run3    - Run with 3 worker threads               ║"
	@echo "║   make run5    - Run with 5 worker threads               ║"
	@echo "║   make debug   - Build with debug symbols                ║"
	@echo "║   make memcheck- Run with Valgrind memory checker        ║"
	@echo "║   make help    - Show this help message                  ║"
	@echo "║                                                          ║"
	@echo "╚══════════════════════════════════════════════════════════╝"
	@echo ""

# Phony targets
.PHONY: all clean rebuild run run3 run5 debug memcheck help
