/*
 * Multi-Threaded Download Manager
 * Operating Systems Project - Fall 2025
 * 
 * Team Members:
 *   - Rana Ubaid Ur Rehman (2023-CS-615)
 *   - Monis Hussain (2023-CS-639)
 *   - Muhammad Rateeb (2023-CS-607)
 * 
 * This header file contains all structure definitions and function declarations
 * for the download manager system.
 */

#ifndef DOWNLOAD_MANAGER_H
#define DOWNLOAD_MANAGER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <signal.h>
#include <time.h>
#include <errno.h>

/* ============== CONSTANTS ============== */
#define MAX_TASKS 100
#define MAX_URL_LENGTH 256
#define MAX_FILENAME_LENGTH 128
#define MAX_WORKER_THREADS 5
#define DEFAULT_WORKER_THREADS 3
#define DOWNLOAD_CHUNK_SIZE 1024
#define PROGRESS_BAR_WIDTH 50
#define SHM_KEY 0x1234

/* ============== ENUMS ============== */

/* Task status enumeration */
typedef enum {
    TASK_PENDING,       /* Task is waiting in queue */
    TASK_RUNNING,       /* Task is currently being processed */
    TASK_PAUSED,        /* Task is paused */
    TASK_COMPLETED,     /* Task completed successfully */
    TASK_FAILED         /* Task failed */
} TaskStatus;

/* Priority levels for CPU scheduling */
typedef enum {
    PRIORITY_LOW = 1,
    PRIORITY_MEDIUM = 5,
    PRIORITY_HIGH = 10,
    PRIORITY_CRITICAL = 20
} PriorityLevel;

/* ============== STRUCTURES ============== */

/*
 * Download Task Structure
 * Represents a single download task with all its properties
 * Demonstrates: Dynamic Memory Allocation
 */
typedef struct DownloadTask {
    int task_id;                          /* Unique task identifier */
    char url[MAX_URL_LENGTH];             /* Download URL (simulated) */
    char filename[MAX_FILENAME_LENGTH];   /* Output filename */
    long file_size;                       /* Total file size in bytes */
    long downloaded_bytes;                /* Bytes downloaded so far */
    int priority;                         /* Priority level (1-20) */
    TaskStatus status;                    /* Current task status */
    time_t start_time;                    /* Download start time */
    time_t end_time;                      /* Download end time */
    int assigned_thread;                  /* Thread ID processing this task */
} DownloadTask;

/*
 * Task Queue Structure (Priority Queue)
 * Implements priority-based CPU scheduling
 * Demonstrates: CPU Scheduling Algorithm
 */
typedef struct TaskQueue {
    DownloadTask* tasks[MAX_TASKS];       /* Array of task pointers */
    int count;                            /* Number of tasks in queue */
    int front;                            /* Front index */
    int rear;                             /* Rear index */
    pthread_mutex_t queue_mutex;          /* Mutex for queue protection */
    pthread_cond_t queue_not_empty;       /* Condition: queue has tasks */
    pthread_cond_t queue_not_full;        /* Condition: queue has space */
} TaskQueue;

/*
 * Thread Pool Structure
 * Manages worker threads for concurrent downloads
 * Demonstrates: Threading Concepts
 */
typedef struct ThreadPool {
    pthread_t workers[MAX_WORKER_THREADS];  /* Worker thread IDs */
    int thread_count;                        /* Number of active threads */
    int active_downloads;                    /* Currently active downloads */
    int shutdown;                            /* Shutdown flag */
    sem_t download_semaphore;                /* Limits concurrent downloads */
    pthread_mutex_t pool_mutex;              /* Mutex for pool state */
} ThreadPool;

/*
 * Shared Memory Progress Structure
 * Shared between parent and child processes
 * Demonstrates: Inter-Process Communication (IPC)
 */
typedef struct SharedProgress {
    long total_bytes_downloaded;          /* Total bytes across all tasks */
    long total_bytes_to_download;         /* Total bytes expected */
    int completed_tasks;                   /* Number of completed tasks */
    int total_tasks;                       /* Total number of tasks */
    int active_processes;                  /* Number of active child processes */
    pthread_mutex_t shm_mutex;             /* Mutex for shared memory */
    int tasks_status[MAX_TASKS];           /* Status of each task */
    long tasks_progress[MAX_TASKS];        /* Progress of each task */
} SharedProgress;

/*
 * Download Manager Structure
 * Main structure that coordinates all components
 */
typedef struct DownloadManager {
    TaskQueue* task_queue;                /* Priority task queue */
    ThreadPool* thread_pool;              /* Worker thread pool */
    SharedProgress* shared_progress;       /* Shared memory for IPC */
    int shm_id;                           /* Shared memory ID */
    int next_task_id;                     /* Counter for task IDs */
    int is_running;                       /* Manager running state */
} DownloadManager;

/* ============== FUNCTION DECLARATIONS ============== */

/* ---- Scheduler Functions (scheduler.c) ---- */
/* Demonstrates: CPU Scheduling */
TaskQueue* scheduler_init(void);
void scheduler_destroy(TaskQueue* queue);
int scheduler_add_task(TaskQueue* queue, DownloadTask* task);
DownloadTask* scheduler_get_next_task(TaskQueue* queue);
void scheduler_reorder_by_priority(TaskQueue* queue);
void scheduler_display_queue(TaskQueue* queue);
int scheduler_get_pending_count(TaskQueue* queue);

/* ---- Thread Pool Functions (thread_pool.c) ---- */
/* Demonstrates: Threads */
ThreadPool* threadpool_init(int num_threads);
void threadpool_destroy(ThreadPool* pool);
void threadpool_start(ThreadPool* pool, TaskQueue* queue, SharedProgress* progress);
void threadpool_stop(ThreadPool* pool);
void* worker_thread_function(void* arg);

/* ---- IPC Functions (ipc.c) ---- */
/* Demonstrates: Inter-Process Communication, fork(), exec() */
SharedProgress* ipc_init_shared_memory(int* shm_id);
void ipc_destroy_shared_memory(SharedProgress* shm, int shm_id);
void ipc_update_progress(SharedProgress* progress, int task_id, long bytes);
void ipc_mark_task_complete(SharedProgress* progress, int task_id);
void ipc_display_global_progress(SharedProgress* progress);
pid_t ipc_fork_batch_processor(DownloadTask** tasks, int task_count, SharedProgress* progress);
pid_t ipc_fork_exec_worker(int task_id, const char* filename, long file_size, int shm_id);
void ipc_process_with_exec(DownloadTask** tasks, int task_count, int shm_id, SharedProgress* progress);
int ipc_wait_for_children(void);

/* ---- Synchronization Functions (sync.c) ---- */
/* Demonstrates: Mutexes and Semaphores */
int sync_init_mutex(pthread_mutex_t* mutex);
int sync_destroy_mutex(pthread_mutex_t* mutex);
int sync_lock(pthread_mutex_t* mutex);
int sync_unlock(pthread_mutex_t* mutex);
int sync_trylock(pthread_mutex_t* mutex);
int sync_init_semaphore(sem_t* sem, int value);
int sync_destroy_semaphore(sem_t* sem);
int sync_wait_semaphore(sem_t* sem);
int sync_post_semaphore(sem_t* sem);
int sync_trywait_semaphore(sem_t* sem);
int sync_get_semaphore_value(sem_t* sem);
int sync_init_condition(pthread_cond_t* cond);
int sync_destroy_condition(pthread_cond_t* cond);
int sync_wait_condition(pthread_cond_t* cond, pthread_mutex_t* mutex);
int sync_signal_condition(pthread_cond_t* cond);
int sync_broadcast_condition(pthread_cond_t* cond);
void sync_demo_mutex(void);
void sync_demo_semaphore(void);

/* ---- Download Manager Functions (download_manager.c) ---- */
DownloadManager* dm_init(int num_threads);
void dm_destroy(DownloadManager* manager);
DownloadTask* dm_create_task(const char* url, const char* filename, 
                              long file_size, int priority);
void dm_free_task(DownloadTask* task);
int dm_add_download(DownloadManager* manager, DownloadTask* task);
void dm_start(DownloadManager* manager);
void dm_stop(DownloadManager* manager);
void dm_display_status(DownloadManager* manager);
void dm_simulate_download(DownloadTask* task, SharedProgress* progress);
void dm_process_batch(DownloadManager* manager, int batch_size);

/* ---- Utility Functions ---- */
void print_progress_bar(int percentage, int width);
void print_task_info(DownloadTask* task);
const char* status_to_string(TaskStatus status);
const char* priority_to_string(int priority);
void clear_screen(void);
void print_header(void);
void print_menu(void);

#endif /* DOWNLOAD_MANAGER_H */
