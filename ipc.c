/*
 * IPC Module - ipc.c
 * Multi-Threaded Download Manager
 * 
 * This module implements Inter-Process Communication using:
 *   - Shared Memory (shmget, shmat, shmdt, shmctl)
 *   - Process Creation (fork() and exec())
 * 
 * The shared memory is used to track global download progress across
 * multiple processes, allowing parent and child processes to communicate.
 * 
 * OS Concepts Demonstrated:
 *   - System V Shared Memory IPC
 *   - Process Creation with fork()
 *   - Program Execution with exec() family
 *   - Parent-Child Process Communication
 */

#include "download_manager.h"

/*
 * Initialize shared memory segment for IPC
 * Creates a shared memory region accessible by parent and child processes
 * 
 * @param shm_id: Pointer to store the shared memory ID
 * @return: Pointer to shared memory, or NULL on failure
 */
SharedProgress* ipc_init_shared_memory(int* shm_id) {
    /* 
     * Create shared memory segment
     * IPC_CREAT: Create if doesn't exist
     * 0666: Read/write permissions for all
     */
    *shm_id = shmget(SHM_KEY, sizeof(SharedProgress), IPC_CREAT | 0666);
    
    if (*shm_id == -1) {
        perror("Failed to create shared memory segment");
        return NULL;
    }
    
    /* Attach shared memory to process address space */
    SharedProgress* shm = (SharedProgress*)shmat(*shm_id, NULL, 0);
    
    if (shm == (SharedProgress*)-1) {
        perror("Failed to attach shared memory");
        shmctl(*shm_id, IPC_RMID, NULL);
        return NULL;
    }
    
    /* Initialize shared memory contents */
    shm->total_bytes_downloaded = 0;
    shm->total_bytes_to_download = 0;
    shm->completed_tasks = 0;
    shm->total_tasks = 0;
    shm->active_processes = 1;  /* Parent process */
    
    /* Initialize task arrays */
    for (int i = 0; i < MAX_TASKS; i++) {
        shm->tasks_status[i] = TASK_PENDING;
        shm->tasks_progress[i] = 0;
    }
    
    /* 
     * Initialize mutex with PTHREAD_PROCESS_SHARED attribute
     * This allows the mutex to be used across processes
     */
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
    
    if (pthread_mutex_init(&shm->shm_mutex, &attr) != 0) {
        perror("Failed to initialize shared memory mutex");
        shmdt(shm);
        shmctl(*shm_id, IPC_RMID, NULL);
        pthread_mutexattr_destroy(&attr);
        return NULL;
    }
    
    pthread_mutexattr_destroy(&attr);
    
    printf("[IPC] Shared memory initialized (ID: %d, Size: %lu bytes)\n", 
           *shm_id, sizeof(SharedProgress));
    
    return shm;
}

/*
 * Destroy shared memory segment
 * Detaches and removes the shared memory
 * 
 * @param shm: Pointer to shared memory
 * @param shm_id: Shared memory ID
 */
void ipc_destroy_shared_memory(SharedProgress* shm, int shm_id) {
    if (shm != NULL && shm != (SharedProgress*)-1) {
        /* Destroy the mutex */
        pthread_mutex_destroy(&shm->shm_mutex);
        
        /* Detach shared memory */
        if (shmdt(shm) == -1) {
            perror("Failed to detach shared memory");
        }
    }
    
    /* Remove shared memory segment */
    if (shm_id != -1) {
        if (shmctl(shm_id, IPC_RMID, NULL) == -1) {
            perror("Failed to remove shared memory");
        }
    }
    
    printf("[IPC] Shared memory destroyed\n");
}

/*
 * Update download progress in shared memory
 * Thread-safe update using mutex
 * 
 * @param progress: Pointer to shared progress structure
 * @param task_id: ID of the task being updated
 * @param bytes: Number of bytes downloaded in this update
 */
void ipc_update_progress(SharedProgress* progress, int task_id, long bytes) {
    if (progress == NULL) return;
    
    /* Lock shared memory for atomic update */
    pthread_mutex_lock(&progress->shm_mutex);
    
    /* Update global progress */
    progress->total_bytes_downloaded += bytes;
    
    /* Update task-specific progress (task IDs start at 1, array at 0) */
    int idx = task_id - 1;
    if (idx >= 0 && idx < MAX_TASKS) {
        progress->tasks_progress[idx] += bytes;
    }
    
    pthread_mutex_unlock(&progress->shm_mutex);
}

/*
 * Mark a task as completed in shared memory
 * 
 * @param progress: Pointer to shared progress structure
 * @param task_id: ID of the completed task
 */
void ipc_mark_task_complete(SharedProgress* progress, int task_id) {
    if (progress == NULL) return;
    
    pthread_mutex_lock(&progress->shm_mutex);
    
    progress->completed_tasks++;
    int idx = task_id - 1;  /* Task IDs start at 1, array indices at 0 */
    if (idx >= 0 && idx < MAX_TASKS) {
        progress->tasks_status[idx] = TASK_COMPLETED;
    }
    
    pthread_mutex_unlock(&progress->shm_mutex);
}

/*
 * Display global progress from shared memory
 * Shows overall download statistics visible across all processes
 * 
 * @param progress: Pointer to shared progress structure
 */
void ipc_display_global_progress(SharedProgress* progress) {
    if (progress == NULL) {
        printf("Shared progress not initialized\n");
        return;
    }
    
    pthread_mutex_lock(&progress->shm_mutex);
    
    long downloaded = progress->total_bytes_downloaded;
    long total = progress->total_bytes_to_download;
    int completed = progress->completed_tasks;
    int total_tasks = progress->total_tasks;
    int active_procs = progress->active_processes;
    
    pthread_mutex_unlock(&progress->shm_mutex);
    
    int percentage = (total > 0) ? (int)((downloaded * 100) / total) : 0;
    
    printf("\n╔══════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                     GLOBAL PROGRESS (Shared Memory IPC)                      ║\n");
    printf("╠══════════════════════════════════════════════════════════════════════════════╣\n");
    printf("║ Total Downloaded: %10ld / %10ld bytes  (%3d%%)                       ║\n", 
           downloaded, total, percentage);
    printf("║ Tasks Completed:  %10d / %10d tasks                                ║\n",
           completed, total_tasks);
    printf("║ Active Processes: %10d                                                  ║\n",
           active_procs);
    printf("╠══════════════════════════════════════════════════════════════════════════════╣\n");
    printf("║ Progress: [");
    
    /* Draw progress bar */
    int bar_width = 60;
    int filled = (bar_width * percentage) / 100;
    for (int i = 0; i < bar_width; i++) {
        if (i < filled) printf("█");
        else printf("░");
    }
    printf("] ║\n");
    
    printf("╚══════════════════════════════════════════════════════════════════════════════╝\n\n");
}

/*
 * Fork a child process to handle a batch of downloads
 * Demonstrates process creation using fork()
 * 
 * The child process:
 *   - Inherits the shared memory mapping
 *   - Processes its assigned batch of tasks
 *   - Updates shared memory with progress
 *   - Exits when complete
 * 
 * @param tasks: Array of task pointers to process
 * @param task_count: Number of tasks in the batch
 * @param progress: Pointer to shared progress memory
 * @return: Child PID (to parent), 0 (to child), or -1 on error
 */
pid_t ipc_fork_batch_processor(DownloadTask** tasks, int task_count, SharedProgress* progress) {
    if (tasks == NULL || task_count <= 0 || progress == NULL) {
        return -1;
    }
    
    printf("[IPC] Forking child process for batch of %d tasks...\n", task_count);
    
    /* 
     * fork() creates a new process
     * Returns:
     *   - 0 to the child process
     *   - Child's PID to the parent
     *   - -1 on error
     */
    pid_t pid = fork();
    
    if (pid < 0) {
        perror("Fork failed");
        return -1;
    }
    
    if (pid == 0) {
        /* ============ CHILD PROCESS ============ */
        
        printf("[CHILD PID %d] Started processing batch of %d tasks\n", 
               getpid(), task_count);
        
        /* Update active process count in shared memory */
        pthread_mutex_lock(&progress->shm_mutex);
        progress->active_processes++;
        pthread_mutex_unlock(&progress->shm_mutex);
        
        /* Process each task in the batch */
        for (int i = 0; i < task_count; i++) {
            if (tasks[i] == NULL) continue;
            
            DownloadTask* task = tasks[i];
            task->status = TASK_RUNNING;
            task->start_time = time(NULL);
            
            printf("[CHILD PID %d] Processing task %d: %s\n", 
                   getpid(), task->task_id, task->filename);
            
            /* Simulate download with progress updates */
            long chunk_size = DOWNLOAD_CHUNK_SIZE;
            while (task->downloaded_bytes < task->file_size) {
                /* Calculate bytes to download in this iteration */
                long remaining = task->file_size - task->downloaded_bytes;
                long bytes = (remaining < chunk_size) ? remaining : chunk_size;
                
                /* Simulate network delay (10-50ms per chunk) */
                usleep((rand() % 40000) + 10000);
                
                /* Update task progress */
                task->downloaded_bytes += bytes;
                
                /* Update shared memory (ipc_update_progress handles task_id-1 indexing) */
                ipc_update_progress(progress, task->task_id, bytes);
            }
            
            task->status = TASK_COMPLETED;
            task->end_time = time(NULL);
            
            /* Mark task complete in shared memory */
            ipc_mark_task_complete(progress, task->task_id);
            
            printf("[CHILD PID %d] Completed task %d in %ld seconds\n",
                   getpid(), task->task_id, task->end_time - task->start_time);
        }
        
        /* Update active process count before exiting */
        pthread_mutex_lock(&progress->shm_mutex);
        progress->active_processes--;
        pthread_mutex_unlock(&progress->shm_mutex);
        
        printf("[CHILD PID %d] Batch processing complete. Exiting.\n", getpid());
        
        /* Child process exits */
        exit(0);
    }
    
    /* ============ PARENT PROCESS ============ */
    printf("[PARENT] Forked child process with PID %d\n", pid);
    
    return pid;
}

/*
 * Wait for all child processes to complete
 * 
 * @return: Number of child processes that were waited for
 */
int ipc_wait_for_children(void) {
    int count = 0;
    int status;
    pid_t pid;
    
    printf("[PARENT] Waiting for child processes to complete...\n");
    
    /* Wait for all children */
    while ((pid = wait(&status)) > 0) {
        count++;
        if (WIFEXITED(status)) {
            printf("[PARENT] Child %d exited with status %d\n", 
                   pid, WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("[PARENT] Child %d killed by signal %d\n", 
                   pid, WTERMSIG(status));
        }
    }
    
    printf("[PARENT] All %d child processes completed\n", count);
    return count;
}

/*
 * Fork and exec a download worker process
 * Demonstrates both fork() and exec() system calls
 * 
 * fork() - Creates a new child process (copy of parent)
 * exec() - Replaces the child process with a new program
 * 
 * This is the standard Unix pattern for running external programs:
 * 1. Parent calls fork() to create child
 * 2. Child calls exec() to run new program
 * 3. Parent waits for child to complete
 * 
 * @param task_id: ID of the download task
 * @param filename: Name of the file to download
 * @param file_size: Size of the file
 * @param shm_id: Shared memory ID for IPC
 * @return: Child PID to parent, never returns in child, -1 on error
 */
pid_t ipc_fork_exec_worker(int task_id, const char* filename, 
                            long file_size, int shm_id) {
    
    printf("\n[IPC] Demonstrating fork() + exec() pattern\n");
    printf("[IPC] fork() creates child process, exec() runs new program\n\n");
    
    /* 
     * STEP 1: fork() - Create child process
     * The child is an exact copy of the parent
     */
    pid_t pid = fork();
    
    if (pid < 0) {
        perror("[IPC] fork() failed");
        return -1;
    }
    
    if (pid == 0) {
        /* ============ CHILD PROCESS ============ */
        printf("[CHILD PID %d] Created by fork()\n", getpid());
        printf("[CHILD PID %d] Now calling exec() to replace with download_worker\n", 
               getpid());
        
        /* Convert numeric arguments to strings for exec */
        char task_id_str[16];
        char file_size_str[32];
        char shm_id_str[16];
        
        snprintf(task_id_str, sizeof(task_id_str), "%d", task_id);
        snprintf(file_size_str, sizeof(file_size_str), "%ld", file_size);
        snprintf(shm_id_str, sizeof(shm_id_str), "%d", shm_id);
        
        /*
         * STEP 2: exec() - Replace process image with new program
         * 
         * execl() is one of the exec family:
         *   - execl:  list of arguments
         *   - execv:  vector (array) of arguments
         *   - execlp: search PATH for program
         *   - execvp: vector + search PATH
         *   - execle: list + environment
         *   - execve: vector + environment (base system call)
         * 
         * After exec(), the child process runs download_worker program
         * The child's PID remains the same, but code is replaced
         */
        printf("[CHILD PID %d] Executing: ./download_worker %s %s %s %s\n",
               getpid(), task_id_str, filename, file_size_str, shm_id_str);
        
        execl("./download_worker", "download_worker", 
              task_id_str, filename, file_size_str, shm_id_str, NULL);
        
        /* 
         * If exec() succeeds, this code is NEVER reached
         * exec() only returns on error
         */
        perror("[CHILD] exec() failed - make sure download_worker is compiled");
        printf("[CHILD] Falling back to internal download simulation...\n");
        
        /* Fallback: simulate download if exec fails */
        exit(EXIT_FAILURE);
    }
    
    /* ============ PARENT PROCESS ============ */
    printf("[PARENT PID %d] Forked child with PID %d\n", getpid(), pid);
    printf("[PARENT] Child will exec() into download_worker program\n");
    
    return pid;
}

/*
 * Process downloads using fork() + exec() pattern
 * Each download runs in a separate worker process
 * 
 * @param tasks: Array of tasks to process
 * @param task_count: Number of tasks
 * @param shm_id: Shared memory ID
 * @param progress: Shared progress structure (unused, reserved for future)
 */
void ipc_process_with_exec(DownloadTask** tasks, int task_count, 
                           int shm_id, SharedProgress* progress __attribute__((unused))) {
    if (tasks == NULL || task_count <= 0) return;
    
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║               FORK() + EXEC() DEMONSTRATION                                  ║\n");
    printf("╠══════════════════════════════════════════════════════════════════════════════╣\n");
    printf("║  This demonstrates the Unix process creation pattern:                        ║\n");
    printf("║                                                                              ║\n");
    printf("║  1. Parent calls fork() → Creates child process (copy of parent)            ║\n");
    printf("║  2. Child calls exec()  → Replaces itself with download_worker program      ║\n");
    printf("║  3. Parent calls wait() → Waits for child to complete                       ║\n");
    printf("║                                                                              ║\n");
    printf("║  The download_worker is a separate executable that:                          ║\n");
    printf("║    - Receives task info via command-line arguments                          ║\n");
    printf("║    - Attaches to shared memory for progress updates (IPC)                   ║\n");
    printf("║    - Simulates the download and updates progress                            ║\n");
    printf("╚══════════════════════════════════════════════════════════════════════════════╝\n\n");
    
    pid_t children[MAX_TASKS];
    int child_count = 0;
    
    /* Fork and exec for each task */
    for (int i = 0; i < task_count && i < MAX_TASKS; i++) {
        if (tasks[i] == NULL) continue;
        
        /* Update task status */
        tasks[i]->status = TASK_RUNNING;
        
        /* Fork and exec worker process */
        pid_t pid = ipc_fork_exec_worker(
            tasks[i]->task_id,
            tasks[i]->filename,
            tasks[i]->file_size,
            shm_id
        );
        
        if (pid > 0) {
            children[child_count++] = pid;
            
            /* Small delay to make output clearer */
            usleep(100000);
        }
    }
    
    printf("\n[PARENT] Spawned %d worker processes using fork()+exec()\n", child_count);
    printf("[PARENT] Waiting for all workers to complete...\n\n");
    
    /* Wait for all children */
    for (int i = 0; i < child_count; i++) {
        int status;
        pid_t pid = waitpid(children[i], &status, 0);
        
        if (WIFEXITED(status)) {
            printf("[PARENT] Worker %d (PID %d) exited with status %d\n", 
                   i + 1, pid, WEXITSTATUS(status));
                   
            /* Update task status based on exit code */
            if (i < task_count && tasks[i] != NULL) {
                tasks[i]->status = (WEXITSTATUS(status) == 0) ? 
                                   TASK_COMPLETED : TASK_FAILED;
            }
        }
    }
    
    printf("\n[PARENT] All fork()+exec() workers completed!\n");
}
