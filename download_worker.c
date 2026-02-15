/*
 * Download Worker - download_worker.c
 * Multi-Threaded Download Manager
 * 
 * This is a separate executable that is launched using exec() from
 * the main download manager. It demonstrates the exec() family of
 * system calls for process creation.
 * 
 * OS Concepts Demonstrated:
 *   - exec() system call (program replacement)
 *   - Command-line argument passing
 *   - Process execution
 * 
 * Usage: ./download_worker <task_id> <filename> <filesize> <shm_id>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <pthread.h>
#include <time.h>

#define SHM_KEY 0x1234
#define DOWNLOAD_CHUNK_SIZE 1024
#define MAX_TASKS 100

/* Shared Progress Structure (must match main program) */
typedef struct SharedProgress {
    long total_bytes_downloaded;
    long total_bytes_to_download;
    int completed_tasks;
    int total_tasks;
    int active_processes;
    pthread_mutex_t shm_mutex;
    int tasks_status[MAX_TASKS];
    long tasks_progress[MAX_TASKS];
} SharedProgress;

/*
 * Attach to existing shared memory
 */
SharedProgress* attach_shared_memory(int shm_id) {
    SharedProgress* shm = (SharedProgress*)shmat(shm_id, NULL, 0);
    if (shm == (SharedProgress*)-1) {
        perror("[WORKER] Failed to attach shared memory");
        return NULL;
    }
    return shm;
}

/*
 * Simulate download and update shared memory
 */
void simulate_download(int task_id, const char* filename, long file_size, 
                       SharedProgress* progress) {
    long downloaded = 0;
    long chunk_size = DOWNLOAD_CHUNK_SIZE;
    int last_printed = -1;
    int idx = task_id - 1;  /* Task IDs start at 1, array indices at 0 */
    
    printf("[WORKER PID %d] Starting download: %s (%ld bytes)\n", 
           getpid(), filename, file_size);
    
    /* Update active process count */
    if (progress) {
        pthread_mutex_lock(&progress->shm_mutex);
        progress->active_processes++;
        pthread_mutex_unlock(&progress->shm_mutex);
    }
    
    while (downloaded < file_size) {
        long bytes = (file_size - downloaded < chunk_size) ? 
                     (file_size - downloaded) : chunk_size;
        
        /* Simulate network delay */
        usleep(20000 + (rand() % 30000));
        
        downloaded += bytes;
        
        /* Update shared memory */
        if (progress) {
            pthread_mutex_lock(&progress->shm_mutex);
            progress->total_bytes_downloaded += bytes;
            if (idx >= 0 && idx < MAX_TASKS) {
                progress->tasks_progress[idx] += bytes;
            }
            pthread_mutex_unlock(&progress->shm_mutex);
        }
        
        /* Print progress every 25% */
        int percent = (int)((downloaded * 100) / file_size);
        if (percent / 25 > last_printed / 25) {
            printf("[WORKER PID %d] %s: %d%% complete\n", 
                   getpid(), filename, percent);
            last_printed = percent;
        }
    }
    
    /* Mark task complete */
    if (progress) {
        pthread_mutex_lock(&progress->shm_mutex);
        progress->completed_tasks++;
        if (idx >= 0 && idx < MAX_TASKS) {
            progress->tasks_status[idx] = 4; /* TASK_COMPLETED */
        }
        progress->active_processes--;
        pthread_mutex_unlock(&progress->shm_mutex);
    }
    
    printf("[WORKER PID %d] Download complete: %s\n", getpid(), filename);
}

/*
 * Main entry point for download worker
 * Called via exec() from parent process
 */
int main(int argc, char* argv[]) {
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════╗\n");
    printf("║         DOWNLOAD WORKER (Launched via exec())             ║\n");
    printf("╚═══════════════════════════════════════════════════════════╝\n");
    printf("[WORKER] Process started with PID: %d\n", getpid());
    printf("[WORKER] Parent PID: %d\n", getppid());
    
    /* Validate arguments */
    if (argc < 5) {
        printf("[WORKER] Usage: %s <task_id> <filename> <filesize> <shm_id>\n", 
               argv[0]);
        printf("[WORKER] This program is called by the download manager using exec()\n");
        return EXIT_FAILURE;
    }
    
    /* Parse command-line arguments */
    int task_id = atoi(argv[1]);
    const char* filename = argv[2];
    long file_size = atol(argv[3]);
    int shm_id = atoi(argv[4]);
    
    printf("[WORKER] Task ID: %d\n", task_id);
    printf("[WORKER] Filename: %s\n", filename);
    printf("[WORKER] File Size: %ld bytes\n", file_size);
    printf("[WORKER] Shared Memory ID: %d\n", shm_id);
    
    /* Seed random number generator */
    srand(time(NULL) ^ getpid());
    
    /* Attach to shared memory (IPC) */
    SharedProgress* progress = NULL;
    if (shm_id >= 0) {
        progress = attach_shared_memory(shm_id);
        if (progress) {
            printf("[WORKER] Successfully attached to shared memory\n");
        }
    }
    
    /* Perform the download */
    simulate_download(task_id, filename, file_size, progress);
    
    /* Detach shared memory */
    if (progress) {
        shmdt(progress);
    }
    
    printf("[WORKER PID %d] Exiting successfully\n", getpid());
    return EXIT_SUCCESS;
}
