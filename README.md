# Multi-Threaded Download Manager

## Operating Systems Semester Project - Fall 2025

### University of Engineering and Technology, Lahore
### Department of Computer Science, New Campus

---

## Team Members

| Name | Roll Number |
|------|-------------|
| Rana Ubaid Ur Rehman | 2023-CS-615 |
| Monis Hussain | 2023-CS-639 |
| Muhammad Rateeb | 2023-CS-607 |

**Submitted To:** Mariyam Manzoor

---

## Project Overview

This project implements a **Multi-Threaded Download Manager** that demonstrates core Operating System concepts. The system simulates concurrent file downloads with priority-based scheduling, multi-threading, process creation, inter-process communication, and synchronization mechanisms.

---

## OS Concepts Implemented

### 1. CPU Scheduling (Priority-Based)
- **File:** `scheduler.c`
- **Implementation:** Priority queue where tasks with higher priority values are executed first
- **Features:**
  - Priority levels: LOW(1), MEDIUM(5), HIGH(10), CRITICAL(20)
  - Higher priority downloads execute before lower priority ones
  - Dynamic reordering when new tasks are added

### 2. Threads (POSIX Threads)
- **File:** `thread_pool.c`
- **Implementation:** Thread pool pattern with configurable worker threads (3-5)
- **Features:**
  - `pthread_create()` for thread creation
  - `pthread_join()` for thread synchronization
  - Concurrent download processing

### 3. Memory Management (Dynamic Allocation)
- **File:** `download_manager.c`
- **Implementation:** Dynamic memory allocation for tasks and data structures
- **Features:**
  - `malloc()` for allocating download tasks
  - `free()` for releasing completed tasks
  - Proper memory cleanup on shutdown

### 4. Process Creation (fork())
- **File:** `ipc.c`
- **Implementation:** Fork child processes for batch processing
- **Features:**
  - `fork()` creates child processes
  - Parent-child process hierarchy
  - `wait()` for process synchronization
  - Batch processing of download tasks

### 5. Inter-Process Communication (Shared Memory)
- **File:** `ipc.c`
- **Implementation:** System V Shared Memory for progress tracking
- **Features:**
  - `shmget()` to create shared memory segment
  - `shmat()` to attach shared memory
  - Global progress visible across all processes
  - Process-safe mutex in shared memory

### 6. Synchronization (Mutexes & Semaphores)
- **File:** `sync.c`
- **Implementation:** POSIX synchronization primitives
- **Features:**
  - **Mutexes:** Protect critical sections (task queue, shared data)
  - **Semaphores:** Limit concurrent downloads
  - **Condition Variables:** Thread signaling

---

## Project Structure

```
lab/
├── download_manager.h     # Header file with structures and declarations
├── download_manager.c     # Core manager implementation
├── scheduler.c            # Priority-based CPU scheduling
├── thread_pool.c          # Thread pool for concurrent downloads
├── ipc.c                  # Inter-Process Communication (Shared Memory, fork)
├── sync.c                 # Synchronization primitives (Mutex, Semaphore)
├── main.c                 # Main application with interactive menu
├── Makefile               # Build automation
└── README.md              # This file
```

---

## Building the Project

### Prerequisites
- Linux operating system
- GCC compiler
- POSIX threads library (pthread)

### Compilation

```bash
# Simple build
make

# Build with debug symbols
make debug

# Clean build artifacts
make clean

# Rebuild from scratch
make rebuild
```

### Manual Compilation
```bash
gcc -Wall -g -o download_manager main.c download_manager.c scheduler.c thread_pool.c ipc.c sync.c -lpthread -lrt
```

---

## Running the Project

```bash
# Run with default 3 worker threads
./download_manager

# Run with specific number of threads (1-5)
./download_manager 5

# Using Makefile
make run      # Default threads
make run3     # 3 threads
make run5     # 5 threads
```

---

## Usage Guide

### Main Menu Options

1. **Add Download Task** - Add a custom download with filename, size, and priority
2. **Add Sample Tasks** - Add 8 pre-configured tasks for demonstration
3. **View Task Queue** - Display all tasks sorted by priority
4. **View Global Progress** - Show shared memory progress (IPC demo)
5. **Start Download Manager** - Begin processing with worker threads
6. **Stop Download Manager** - Stop all downloads gracefully
7. **Process Batch (Fork)** - Use child processes for batch downloads
8. **Demonstrate Synchronization** - Interactive mutex/semaphore demo
9. **View Manager Status** - Display overall system status
0. **Exit** - Cleanup and exit

### Demonstration Flow

1. Start the program: `./download_manager`
2. Add sample tasks (Option 2)
3. View the priority-sorted queue (Option 3)
4. Start the download manager (Option 5) - Watch threads process tasks
5. Or use batch processing (Option 7) - Watch fork() create child processes
6. View global progress (Option 4) - See shared memory IPC
7. Try synchronization demo (Option 8) - Learn mutex/semaphore usage

---

## Code Documentation

### Key Data Structures

```c
// Download Task - represents a single download
typedef struct DownloadTask {
    int task_id;
    char url[256];
    char filename[128];
    long file_size;
    long downloaded_bytes;
    int priority;
    TaskStatus status;
} DownloadTask;

// Thread Pool - manages worker threads
typedef struct ThreadPool {
    pthread_t workers[5];
    int thread_count;
    sem_t download_semaphore;  // Limits concurrent downloads
    pthread_mutex_t pool_mutex;
} ThreadPool;

// Shared Progress - IPC through shared memory
typedef struct SharedProgress {
    long total_bytes_downloaded;
    int completed_tasks;
    pthread_mutex_t shm_mutex;  // Process-shared mutex
} SharedProgress;
```

### Key Functions

| Function | File | OS Concept |
|----------|------|------------|
| `scheduler_add_task()` | scheduler.c | CPU Scheduling |
| `worker_thread_function()` | thread_pool.c | Threads |
| `dm_create_task()` | download_manager.c | Memory Management |
| `ipc_fork_batch_processor()` | ipc.c | Process Creation (fork) |
| `ipc_init_shared_memory()` | ipc.c | IPC (Shared Memory) |
| `sync_lock()` / `sync_unlock()` | sync.c | Mutex Synchronization |
| `sync_wait_semaphore()` | sync.c | Semaphore Synchronization |

---

## Sample Output

```
╔══════════════════════════════════════════════════════════════════════════════╗
║                   MULTI-THREADED DOWNLOAD MANAGER                            ║
║                      Operating Systems Project                               ║
║                           Fall 2025                                          ║
║    Team: Rana Ubaid (615) | Monis Hussain (639) | Muhammad Rateeb (607)     ║
╚══════════════════════════════════════════════════════════════════════════════╝

[SCHEDULER] Task queue initialized successfully
[THREAD POOL] Initialized with 3 worker threads
[IPC] Shared memory initialized (ID: 12345, Size: 1024 bytes)

╔══════════════════════════════════════════════════════════════════════════════╗
║                              MAIN MENU                                       ║
╠══════════════════════════════════════════════════════════════════════════════╣
║  1. Add Download Task                                                        ║
║  2. Add Sample Tasks (Demo)                                                  ║
║  ...                                                                         ║
╚══════════════════════════════════════════════════════════════════════════════╝
```

---

## Testing

### Test Scenarios

1. **Priority Scheduling Test**
   - Add tasks with different priorities
   - Verify higher priority tasks execute first

2. **Concurrent Download Test**
   - Add multiple tasks
   - Start download manager
   - Verify multiple threads process concurrently

3. **Fork/IPC Test**
   - Add tasks and use batch processing
   - Verify child processes created
   - Check shared memory progress updates

4. **Synchronization Test**
   - Run synchronization demo
   - Observe mutex and semaphore behavior

### Memory Leak Check
```bash
make memcheck
```

---

## References

1. Operating System Concepts - Silberschatz, Galvin, Gagne
2. POSIX Threads Programming - Lawrence Livermore National Laboratory
3. Linux System Programming - Robert Love
4. Unix Network Programming - W. Richard Stevens

---

## License

This project is developed for educational purposes as part of the Operating Systems course (CSC-300L) at UET Lahore.

---

## Acknowledgments

- Instructor: Mariyam Manzoor
- Department of Computer Science, UET Lahore

---

*Last Updated: December 2025*
