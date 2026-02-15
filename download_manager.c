/*
 * Download Manager Core - download_manager.c
 * Multi-Threaded Download Manager
 * 
 * This module implements the core download manager functionality:
 *   - Manager initialization and cleanup
 *   - Task creation with dynamic memory allocation
 *   - Download simulation with progress tracking
 *   - Batch processing using fork()
 * 
 * OS Concepts Demonstrated:
 *   - Dynamic Memory Allocation (malloc/free)
 *   - Integration of all OS concepts
 */

#include "download_manager.h"

/*
 * Initialize the Download Manager
 * Creates all necessary components: scheduler, thread pool, shared memory
 * 
 * @param num_threads: Number of worker threads to create
 * @return: Pointer to initialized DownloadManager, or NULL on failure
 */
DownloadManager* dm_init(int num_threads) {
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║          MULTI-THREADED DOWNLOAD MANAGER - INITIALIZATION                   ║\n");
    printf("╚══════════════════════════════════════════════════════════════════════════════╝\n\n");
    
    /* Allocate manager structure (Dynamic Memory Allocation) */
    DownloadManager* manager = (DownloadManager*)malloc(sizeof(DownloadManager));
    if (manager == NULL) {
        perror("Failed to allocate download manager");
        return NULL;
    }
    
    /* Initialize properties */
    manager->next_task_id = 1;
    manager->is_running = 0;
    
    /* Initialize scheduler (Priority Queue) */
    printf("Initializing Task Scheduler...\n");
    manager->task_queue = scheduler_init();
    if (manager->task_queue == NULL) {
        free(manager);
        return NULL;
    }
    
    /* Initialize thread pool */
    printf("Initializing Thread Pool...\n");
    manager->thread_pool = threadpool_init(num_threads);
    if (manager->thread_pool == NULL) {
        scheduler_destroy(manager->task_queue);
        free(manager);
        return NULL;
    }
    
    /* Initialize shared memory for IPC */
    printf("Initializing Shared Memory (IPC)...\n");
    manager->shared_progress = ipc_init_shared_memory(&manager->shm_id);
    if (manager->shared_progress == NULL) {
        threadpool_destroy(manager->thread_pool);
        scheduler_destroy(manager->task_queue);
        free(manager);
        return NULL;
    }
    
    /* Seed random number generator for simulations */
    srand(time(NULL));
    
    printf("\n[DOWNLOAD MANAGER] Initialization complete!\n");
    printf("   - Scheduler: Priority-based CPU scheduling\n");
    printf("   - Threads: %d worker threads\n", num_threads);
    printf("   - IPC: Shared memory enabled (ID: %d)\n", manager->shm_id);
    printf("   - Sync: Mutexes and Semaphores active\n\n");
    
    return manager;
}

/*
 * Destroy the Download Manager and free all resources
 * 
 * @param manager: Pointer to the download manager
 */
void dm_destroy(DownloadManager* manager) {
    if (manager == NULL) return;
    
    printf("\n[DOWNLOAD MANAGER] Shutting down...\n");
    
    /* Stop running downloads if any */
    if (manager->is_running) {
        dm_stop(manager);
    }
    
    /* Destroy components in reverse order of creation */
    if (manager->shared_progress != NULL) {
        ipc_destroy_shared_memory(manager->shared_progress, manager->shm_id);
    }
    
    if (manager->thread_pool != NULL) {
        threadpool_destroy(manager->thread_pool);
    }
    
    if (manager->task_queue != NULL) {
        scheduler_destroy(manager->task_queue);
    }
    
    /* Free manager structure */
    free(manager);
    printf("[DOWNLOAD MANAGER] Shutdown complete.\n");
}

/*
 * Create a new download task
 * Demonstrates Dynamic Memory Allocation
 * 
 * @param url: Download URL (simulated)
 * @param filename: Output filename
 * @param file_size: Size of file in bytes
 * @param priority: Task priority (1-20)
 * @return: Pointer to new task, or NULL on failure
 */
DownloadTask* dm_create_task(const char* url, const char* filename, 
                              long file_size, int priority) {
    /* Allocate task structure */
    DownloadTask* task = (DownloadTask*)malloc(sizeof(DownloadTask));
    if (task == NULL) {
        perror("Failed to allocate download task");
        return NULL;
    }
    
    /* Initialize task properties */
    task->task_id = 0;  /* Will be set when added to manager */
    
    /* Copy URL and filename (with bounds checking) */
    strncpy(task->url, url ? url : "", MAX_URL_LENGTH - 1);
    task->url[MAX_URL_LENGTH - 1] = '\0';
    
    strncpy(task->filename, filename ? filename : "download", MAX_FILENAME_LENGTH - 1);
    task->filename[MAX_FILENAME_LENGTH - 1] = '\0';
    
    /* Set size and priority */
    task->file_size = (file_size > 0) ? file_size : 1024;
    task->priority = (priority >= 1 && priority <= 20) ? priority : PRIORITY_MEDIUM;
    
    /* Initialize status */
    task->downloaded_bytes = 0;
    task->status = TASK_PENDING;
    task->start_time = 0;
    task->end_time = 0;
    task->assigned_thread = -1;
    
    return task;
}

/*
 * Free a download task
 * 
 * @param task: Pointer to task to free
 */
void dm_free_task(DownloadTask* task) {
    if (task != NULL) {
        free(task);
    }
}

/*
 * Add a download task to the manager
 * 
 * @param manager: Pointer to download manager
 * @param task: Pointer to task to add
 * @return: Task ID on success, -1 on failure
 */
int dm_add_download(DownloadManager* manager, DownloadTask* task) {
    if (manager == NULL || task == NULL) {
        return -1;
    }
    
    /* Assign unique task ID */
    task->task_id = manager->next_task_id++;
    
    /* Update shared memory with new task info */
    pthread_mutex_lock(&manager->shared_progress->shm_mutex);
    manager->shared_progress->total_tasks++;
    manager->shared_progress->total_bytes_to_download += task->file_size;
    pthread_mutex_unlock(&manager->shared_progress->shm_mutex);
    
    /* Add to scheduler queue */
    if (scheduler_add_task(manager->task_queue, task) != 0) {
        return -1;
    }
    
    printf("[DOWNLOAD MANAGER] Task %d added: %s (%ld bytes, priority %d)\n",
           task->task_id, task->filename, task->file_size, task->priority);
    
    return task->task_id;
}

/*
 * Start the download manager
 * Begins processing queued downloads with worker threads
 * 
 * @param manager: Pointer to download manager
 */
void dm_start(DownloadManager* manager) {
    if (manager == NULL) return;
    
    if (manager->is_running) {
        printf("[DOWNLOAD MANAGER] Already running!\n");
        return;
    }
    
    printf("\n[DOWNLOAD MANAGER] Starting download processing...\n");
    
    manager->is_running = 1;
    
    /* Start worker threads */
    threadpool_start(manager->thread_pool, manager->task_queue, 
                     manager->shared_progress);
}

/*
 * Stop the download manager
 * Gracefully stops all download processing
 * 
 * @param manager: Pointer to download manager
 */
void dm_stop(DownloadManager* manager) {
    if (manager == NULL) return;
    
    if (!manager->is_running) {
        printf("[DOWNLOAD MANAGER] Not running.\n");
        return;
    }
    
    printf("\n[DOWNLOAD MANAGER] Stopping download processing...\n");
    
    /* Stop worker threads */
    threadpool_stop(manager->thread_pool);
    
    /* Wait for any child processes */
    ipc_wait_for_children();
    
    manager->is_running = 0;
    printf("[DOWNLOAD MANAGER] Stopped.\n");
}

/*
 * Simulate a file download with progress updates
 * In a real implementation, this would perform actual network I/O
 * 
 * @param task: Task to simulate download for
 * @param progress: Shared progress structure for IPC updates
 */
void dm_simulate_download(DownloadTask* task, SharedProgress* progress) {
    if (task == NULL) return;
    
    long chunk_size = DOWNLOAD_CHUNK_SIZE;
    int last_percent = -1;
    
    printf("\n[DOWNLOAD] Starting: %s\n", task->filename);
    printf("[DOWNLOAD] Size: %ld bytes, Priority: %s\n", 
           task->file_size, priority_to_string(task->priority));
    
    while (task->downloaded_bytes < task->file_size) {
        /* Check if task was paused */
        if (task->status == TASK_PAUSED) {
            usleep(100000);  /* Wait while paused */
            continue;
        }
        
        /* Calculate bytes to download in this iteration */
        long remaining = task->file_size - task->downloaded_bytes;
        long bytes = (remaining < chunk_size) ? remaining : chunk_size;
        
        /* 
         * Simulate network delay
         * Higher priority = faster download (5-20ms)
         * Lower priority = slower download (30-100ms)
         */
        int delay = 100000 - (task->priority * 4000);
        if (delay < 5000) delay = 5000;
        delay += rand() % 10000;  /* Add some randomness */
        usleep(delay);
        
        /* Update task progress */
        task->downloaded_bytes += bytes;
        
        /* Update shared memory for IPC */
        if (progress != NULL) {
            ipc_update_progress(progress, task->task_id, bytes);
        }
        
        /* Display progress bar at intervals */
        int percent = (int)((task->downloaded_bytes * 100) / task->file_size);
        if (percent / 10 > last_percent / 10 || percent == 100) {
            printf("\r[TASK %d] %s: ", task->task_id, task->filename);
            print_progress_bar(percent, 30);
            printf(" %3d%% ", percent);
            fflush(stdout);
            last_percent = percent;
        }
    }
    
    printf("\n[DOWNLOAD] Completed: %s\n", task->filename);
}

/*
 * Process a batch of downloads using child processes
 * Demonstrates fork() for process creation
 * 
 * @param manager: Pointer to download manager
 * @param batch_size: Number of tasks per child process
 */
void dm_process_batch(DownloadManager* manager, int batch_size) {
    if (manager == NULL || batch_size <= 0) return;
    
    printf("\n[BATCH PROCESSING] Using fork() to create child processes\n");
    printf("[BATCH PROCESSING] Batch size: %d tasks per process\n\n", batch_size);
    
    TaskQueue* queue = manager->task_queue;
    SharedProgress* progress = manager->shared_progress;
    
    pthread_mutex_lock(&queue->queue_mutex);
    
    /* Count pending tasks */
    int pending_count = 0;
    for (int i = 0; i < queue->count; i++) {
        if (queue->tasks[i] != NULL && queue->tasks[i]->status == TASK_PENDING) {
            pending_count++;
        }
    }
    
    if (pending_count == 0) {
        printf("[BATCH PROCESSING] No pending tasks to process.\n");
        pthread_mutex_unlock(&queue->queue_mutex);
        return;
    }
    
    printf("[BATCH PROCESSING] Found %d pending tasks\n", pending_count);
    
    /* Create batches and fork child processes */
    DownloadTask** batch_tasks = (DownloadTask**)malloc(sizeof(DownloadTask*) * batch_size);
    if (batch_tasks == NULL) {
        printf("[BATCH PROCESSING] Failed to allocate batch array.\n");
        pthread_mutex_unlock(&queue->queue_mutex);
        return;
    }
    int batch_count = 0;
    int child_count = 0;
    
    for (int i = 0; i < queue->count; i++) {
        if (queue->tasks[i] != NULL && queue->tasks[i]->status == TASK_PENDING) {
            batch_tasks[batch_count++] = queue->tasks[i];
            queue->tasks[i]->status = TASK_RUNNING;
            
            /* When batch is full, fork a child */
            if (batch_count == batch_size) {
                pthread_mutex_unlock(&queue->queue_mutex);
                
                pid_t pid = ipc_fork_batch_processor(batch_tasks, batch_count, progress);
                if (pid > 0) {
                    child_count++;
                }
                
                pthread_mutex_lock(&queue->queue_mutex);
                batch_count = 0;
            }
        }
    }
    
    /* Process remaining tasks in final partial batch */
    if (batch_count > 0) {
        pthread_mutex_unlock(&queue->queue_mutex);
        
        pid_t pid = ipc_fork_batch_processor(batch_tasks, batch_count, progress);
        if (pid > 0) {
            child_count++;
        }
        
        pthread_mutex_lock(&queue->queue_mutex);
    }
    
    pthread_mutex_unlock(&queue->queue_mutex);
    
    /* Free dynamically allocated batch array */
    free(batch_tasks);
    
    printf("[BATCH PROCESSING] Forked %d child processes\n", child_count);
    
    /* Wait for all children to complete */
    if (child_count > 0) {
        ipc_wait_for_children();
    }
    
    printf("[BATCH PROCESSING] Batch processing complete!\n\n");
}

/*
 * Display current status of download manager
 * Shows queue state, thread status, and global progress
 * 
 * @param manager: Pointer to download manager
 */
void dm_display_status(DownloadManager* manager) {
    if (manager == NULL) {
        printf("Download manager not initialized.\n");
        return;
    }
    
    printf("\n╔══════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                        DOWNLOAD MANAGER STATUS                               ║\n");
    printf("╠══════════════════════════════════════════════════════════════════════════════╣\n");
    printf("║ Running: %-68s ║\n", manager->is_running ? "YES" : "NO");
    printf("║ Worker Threads: %-61d ║\n", manager->thread_pool->thread_count);
    printf("║ Active Downloads: %-59d ║\n", manager->thread_pool->active_downloads);
    printf("║ Next Task ID: %-63d ║\n", manager->next_task_id);
    printf("╚══════════════════════════════════════════════════════════════════════════════╝\n");
    
    /* Display task queue */
    scheduler_display_queue(manager->task_queue);
    
    /* Display global progress from shared memory */
    ipc_display_global_progress(manager->shared_progress);
}

/* ============== UTILITY FUNCTIONS ============== */

/*
 * Print a progress bar
 * 
 * @param percentage: Progress percentage (0-100)
 * @param width: Width of the progress bar in characters
 */
void print_progress_bar(int percentage, int width) {
    if (percentage < 0) percentage = 0;
    if (percentage > 100) percentage = 100;
    
    int filled = (width * percentage) / 100;
    
    printf("[");
    for (int i = 0; i < width; i++) {
        if (i < filled) {
            printf("█");
        } else {
            printf("░");
        }
    }
    printf("]");
}

/*
 * Print detailed task information
 * 
 * @param task: Pointer to task to display
 */
void print_task_info(DownloadTask* task) {
    if (task == NULL) {
        printf("Task is NULL\n");
        return;
    }
    
    printf("\n╔════════════════════════════════════════════════╗\n");
    printf("║              TASK DETAILS                      ║\n");
    printf("╠════════════════════════════════════════════════╣\n");
    printf("║ ID:         %-35d ║\n", task->task_id);
    printf("║ Filename:   %-35.35s ║\n", task->filename);
    printf("║ URL:        %-35.35s ║\n", task->url);
    printf("║ Size:       %-35ld ║\n", task->file_size);
    printf("║ Downloaded: %-35ld ║\n", task->downloaded_bytes);
    printf("║ Priority:   %-35s ║\n", priority_to_string(task->priority));
    printf("║ Status:     %-35s ║\n", status_to_string(task->status));
    printf("║ Thread:     %-35d ║\n", task->assigned_thread);
    printf("╚════════════════════════════════════════════════╝\n\n");
}

/*
 * Convert task status to string
 * 
 * @param status: Task status enum value
 * @return: String representation
 */
const char* status_to_string(TaskStatus status) {
    switch (status) {
        case TASK_PENDING:   return "PENDING";
        case TASK_RUNNING:   return "RUNNING";
        case TASK_PAUSED:    return "PAUSED";
        case TASK_COMPLETED: return "COMPLETED";
        case TASK_FAILED:    return "FAILED";
        default:             return "UNKNOWN";
    }
}

/*
 * Convert priority to descriptive string
 * 
 * @param priority: Priority value
 * @return: String description
 */
const char* priority_to_string(int priority) {
    if (priority >= PRIORITY_CRITICAL) return "CRITICAL (20)";
    if (priority >= PRIORITY_HIGH)     return "HIGH (10)";
    if (priority >= PRIORITY_MEDIUM)   return "MEDIUM (5)";
    return "LOW (1)";
}

/*
 * Clear the terminal screen
 */
void clear_screen(void) {
    printf("\033[2J\033[H");
}

/*
 * Print the application header
 */
void print_header(void) {
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                                                                              ║\n");
    printf("║             ███╗   ███╗████████╗██████╗ ███╗   ███╗                          ║\n");
    printf("║             ████╗ ████║╚══██╔══╝██╔══██╗████╗ ████║                          ║\n");
    printf("║             ██╔████╔██║   ██║   ██║  ██║██╔████╔██║                          ║\n");
    printf("║             ██║╚██╔╝██║   ██║   ██║  ██║██║╚██╔╝██║                          ║\n");
    printf("║             ██║ ╚═╝ ██║   ██║   ██████╔╝██║ ╚═╝ ██║                          ║\n");
    printf("║             ╚═╝     ╚═╝   ╚═╝   ╚═════╝ ╚═╝     ╚═╝                          ║\n");
    printf("║                                                                              ║\n");
    printf("║                   MULTI-THREADED DOWNLOAD MANAGER                            ║\n");
    printf("║                      Operating Systems Project                               ║\n");
    printf("║                           Fall 2025                                          ║\n");
    printf("║                                                                              ║\n");
    printf("║    Team: Rana Ubaid (615) | Monis Hussain (639) | Muhammad Rateeb (607)     ║\n");
    printf("║                                                                              ║\n");
    printf("╚══════════════════════════════════════════════════════════════════════════════╝\n");
    printf("\n");
}

/*
 * Print the main menu
 */
void print_menu(void) {
    printf("\n╔══════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                              MAIN MENU                                       ║\n");
    printf("╠══════════════════════════════════════════════════════════════════════════════╣\n");
    printf("║  1. Add Download Task                                                        ║\n");
    printf("║  2. Add Sample Tasks (Demo)                                                  ║\n");
    printf("║  3. View Task Queue                                                          ║\n");
    printf("║  4. View Global Progress (Shared Memory)                                     ║\n");
    printf("║  5. Start Download Manager (Threads)                                         ║\n");
    printf("║  6. Stop Download Manager                                                    ║\n");
    printf("║  7. Process Batch (Fork Child Processes)                                     ║\n");
    printf("║  8. Process with Fork + Exec (Separate Worker Program)                       ║\n");
    printf("║  9. Demonstrate Synchronization (Mutex/Semaphore)                            ║\n");
    printf("║ 10. View Manager Status                                                      ║\n");
    printf("║  0. Exit                                                                     ║\n");
    printf("╚══════════════════════════════════════════════════════════════════════════════╝\n");
    printf("\nEnter your choice: ");
}
