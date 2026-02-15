/*
 * Main Application - main.c
 * Multi-Threaded Download Manager
 * 
 * Operating Systems Semester Project - Fall 2025
 * University of Engineering and Technology, Lahore
 * Department of Computer Science, New Campus
 * 
 * Team Members:
 *   - Rana Ubaid Ur Rehman (2023-CS-615)
 *   - Monis Hussain (2023-CS-639)
 *   - Muhammad Rateeb (2023-CS-607)
 * 
 * Submitted To: Mariyam Manzoor
 * 
 * This program demonstrates the following OS concepts:
 *   1. CPU Scheduling (Priority-based scheduling)
 *   2. Threads (POSIX threads for concurrent downloads)
 *   3. Memory Management (Dynamic allocation with malloc/free)
 *   4. Process Creation (fork() for batch processing)
 *   5. Inter-Process Communication (Shared Memory)
 *   6. Synchronization (Mutexes and Semaphores)
 * 
 * Compile: gcc -o download_manager main.c download_manager.c scheduler.c 
 *          thread_pool.c ipc.c sync.c -lpthread -lrt
 * 
 * Run: ./download_manager
 */

#include "download_manager.h"

/* External function declarations */
extern void sync_demo_mutex(void);
extern void sync_demo_semaphore(void);

/* Function prototypes */
void add_download_task(DownloadManager* manager);
void add_sample_tasks(DownloadManager* manager);
void demonstrate_os_concepts(void);
void run_interactive_menu(DownloadManager* manager);

/*
 * Main entry point
 */
int main(int argc, char* argv[]) {
    int num_threads = DEFAULT_WORKER_THREADS;
    
    /* Parse command line arguments */
    if (argc > 1) {
        num_threads = atoi(argv[1]);
        if (num_threads < 1 || num_threads > MAX_WORKER_THREADS) {
            printf("Invalid thread count. Using default: %d\n", DEFAULT_WORKER_THREADS);
            num_threads = DEFAULT_WORKER_THREADS;
        }
    }
    
    /* Display header */
    print_header();
    
    /* Display OS concepts being demonstrated */
    demonstrate_os_concepts();
    
    /* Initialize Download Manager */
    DownloadManager* manager = dm_init(num_threads);
    if (manager == NULL) {
        fprintf(stderr, "Failed to initialize download manager. Exiting.\n");
        return EXIT_FAILURE;
    }
    
    /* Run interactive menu */
    run_interactive_menu(manager);
    
    /* Cleanup */
    dm_destroy(manager);
    
    printf("\nThank you for using Multi-Threaded Download Manager!\n");
    printf("Operating Systems Project - Fall 2025\n\n");
    
    return EXIT_SUCCESS;
}

/*
 * Display OS concepts being demonstrated
 */
void demonstrate_os_concepts(void) {
    printf("╔══════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                    OS CONCEPTS DEMONSTRATED                                  ║\n");
    printf("╠══════════════════════════════════════════════════════════════════════════════╣\n");
    printf("║                                                                              ║\n");
    printf("║  ┌─────────────────────────────────────────────────────────────────────────┐ ║\n");
    printf("║  │ 1. CPU SCHEDULING                                                       │ ║\n");
    printf("║  │    • Priority-based scheduling algorithm                                │ ║\n");
    printf("║  │    • Higher priority tasks execute first                                │ ║\n");
    printf("║  │    • Implemented in: scheduler.c                                        │ ║\n");
    printf("║  └─────────────────────────────────────────────────────────────────────────┘ ║\n");
    printf("║                                                                              ║\n");
    printf("║  ┌─────────────────────────────────────────────────────────────────────────┐ ║\n");
    printf("║  │ 2. THREADS                                                              │ ║\n");
    printf("║  │    • POSIX threads (pthread) for concurrent downloads                   │ ║\n");
    printf("║  │    • Thread pool pattern for efficient resource usage                   │ ║\n");
    printf("║  │    • Implemented in: thread_pool.c                                      │ ║\n");
    printf("║  └─────────────────────────────────────────────────────────────────────────┘ ║\n");
    printf("║                                                                              ║\n");
    printf("║  ┌─────────────────────────────────────────────────────────────────────────┐ ║\n");
    printf("║  │ 3. MEMORY MANAGEMENT                                                    │ ║\n");
    printf("║  │    • Dynamic memory allocation (malloc/free)                            │ ║\n");
    printf("║  │    • Task and buffer allocation                                         │ ║\n");
    printf("║  │    • Implemented in: download_manager.c                                 │ ║\n");
    printf("║  └─────────────────────────────────────────────────────────────────────────┘ ║\n");
    printf("║                                                                              ║\n");
    printf("║  ┌─────────────────────────────────────────────────────────────────────────┐ ║\n");
    printf("║  │ 4. PROCESS CREATION                                                     │ ║\n");
    printf("║  │    • fork() system call for batch processing                            │ ║\n");
    printf("║  │    • Parent-child process hierarchy                                     │ ║\n");
    printf("║  │    • Implemented in: ipc.c                                              │ ║\n");
    printf("║  └─────────────────────────────────────────────────────────────────────────┘ ║\n");
    printf("║                                                                              ║\n");
    printf("║  ┌─────────────────────────────────────────────────────────────────────────┐ ║\n");
    printf("║  │ 5. INTER-PROCESS COMMUNICATION (IPC)                                    │ ║\n");
    printf("║  │    • System V Shared Memory (shmget, shmat)                             │ ║\n");
    printf("║  │    • Global progress tracking across processes                          │ ║\n");
    printf("║  │    • Implemented in: ipc.c                                              │ ║\n");
    printf("║  └─────────────────────────────────────────────────────────────────────────┘ ║\n");
    printf("║                                                                              ║\n");
    printf("║  ┌─────────────────────────────────────────────────────────────────────────┐ ║\n");
    printf("║  │ 6. SYNCHRONIZATION                                                      │ ║\n");
    printf("║  │    • POSIX Mutexes for critical section protection                      │ ║\n");
    printf("║  │    • Semaphores for limiting concurrent downloads                       │ ║\n");
    printf("║  │    • Condition variables for thread coordination                        │ ║\n");
    printf("║  │    • Implemented in: sync.c                                             │ ║\n");
    printf("║  └─────────────────────────────────────────────────────────────────────────┘ ║\n");
    printf("║                                                                              ║\n");
    printf("╚══════════════════════════════════════════════════════════════════════════════╝\n\n");
}

/*
 * Add a download task interactively
 */
void add_download_task(DownloadManager* manager) {
    char filename[MAX_FILENAME_LENGTH];
    char url[MAX_URL_LENGTH];
    long file_size;
    int priority;
    
    printf("\n=== ADD NEW DOWNLOAD TASK ===\n\n");
    
    /* Get filename */
    printf("Enter filename (e.g., document.pdf): ");
    if (scanf("%127s", filename) != 1) {
        printf("Invalid input.\n");
        while (getchar() != '\n');
        return;
    }
    
    /* Generate a simulated URL */
    snprintf(url, MAX_URL_LENGTH, "http://example.com/files/%s", filename);
    
    /* Get file size */
    printf("Enter file size in bytes (e.g., 10240): ");
    if (scanf("%ld", &file_size) != 1 || file_size <= 0) {
        printf("Invalid size. Using default: 10240 bytes\n");
        file_size = 10240;
        while (getchar() != '\n');
    }
    
    /* Get priority */
    printf("Enter priority (1=Low, 5=Medium, 10=High, 20=Critical): ");
    if (scanf("%d", &priority) != 1 || priority < 1 || priority > 20) {
        printf("Invalid priority. Using default: 5 (Medium)\n");
        priority = PRIORITY_MEDIUM;
        while (getchar() != '\n');
    }
    
    /* Create and add task */
    DownloadTask* task = dm_create_task(url, filename, file_size, priority);
    if (task != NULL) {
        int task_id = dm_add_download(manager, task);
        if (task_id > 0) {
            printf("\n✓ Task %d added successfully!\n", task_id);
            print_task_info(task);
        } else {
            printf("✗ Failed to add task.\n");
            dm_free_task(task);
        }
    } else {
        printf("✗ Failed to create task.\n");
    }
}

/*
 * Add sample tasks for demonstration
 */
void add_sample_tasks(DownloadManager* manager) {
    printf("\n=== ADDING SAMPLE DOWNLOAD TASKS ===\n\n");
    
    /* Sample tasks with varying priorities and sizes */
    struct {
        const char* filename;
        long size;
        int priority;
    } samples[] = {
        {"critical_update.exe",  20480, PRIORITY_CRITICAL},  /* Highest priority */
        {"important_doc.pdf",    15360, PRIORITY_HIGH},
        {"video_720p.mp4",       51200, PRIORITY_MEDIUM},
        {"music_album.zip",      30720, PRIORITY_LOW},
        {"system_patch.bin",     25600, PRIORITY_HIGH},
        {"backup_data.tar.gz",   40960, PRIORITY_MEDIUM},
        {"readme.txt",            2048, PRIORITY_LOW},
        {"security_fix.deb",     18432, PRIORITY_CRITICAL}
    };
    
    int num_samples = sizeof(samples) / sizeof(samples[0]);
    
    printf("Adding %d sample tasks with different priorities...\n\n", num_samples);
    
    for (int i = 0; i < num_samples; i++) {
        char url[MAX_URL_LENGTH];
        snprintf(url, MAX_URL_LENGTH, "http://example.com/files/%s", samples[i].filename);
        
        DownloadTask* task = dm_create_task(url, samples[i].filename, 
                                            samples[i].size, samples[i].priority);
        if (task != NULL) {
            int task_id = dm_add_download(manager, task);
            printf("  [%d] %s (%ld bytes) - Priority: %s\n",
                   task_id, samples[i].filename, samples[i].size,
                   priority_to_string(samples[i].priority));
        }
    }
    
    printf("\n✓ Sample tasks added! They will be scheduled by priority.\n");
    printf("  (Critical > High > Medium > Low)\n");
}

/*
 * Run the interactive menu
 */
void run_interactive_menu(DownloadManager* manager) {
    int choice;
    int running = 1;
    
    while (running) {
        print_menu();
        
        if (scanf("%d", &choice) != 1) {
            printf("Invalid input. Please enter a number.\n");
            while (getchar() != '\n');
            continue;
        }
        
        switch (choice) {
            case 1:  /* Add Download Task */
                add_download_task(manager);
                break;
                
            case 2:  /* Add Sample Tasks */
                add_sample_tasks(manager);
                break;
                
            case 3:  /* View Task Queue */
                printf("\n=== TASK QUEUE (Priority Scheduled) ===\n");
                scheduler_display_queue(manager->task_queue);
                break;
                
            case 4:  /* View Global Progress */
                printf("\n=== GLOBAL PROGRESS (Shared Memory IPC) ===\n");
                ipc_display_global_progress(manager->shared_progress);
                break;
                
            case 5:  /* Start Download Manager */
                printf("\n=== STARTING DOWNLOAD MANAGER ===\n");
                printf("This demonstrates:\n");
                printf("  • Thread creation and management\n");
                printf("  • Priority-based CPU scheduling\n");
                printf("  • Semaphore-based concurrency control\n");
                printf("  • Mutex protection for shared data\n\n");
                dm_start(manager);
                
                /* Let it run for a while to show progress */
                if (scheduler_get_pending_count(manager->task_queue) > 0) {
                    printf("\nDownloads in progress. Press Enter to continue menu...\n");
                    getchar();
                    getchar();
                }
                break;
                
            case 6:  /* Stop Download Manager */
                printf("\n=== STOPPING DOWNLOAD MANAGER ===\n");
                dm_stop(manager);
                break;
                
            case 7:  /* Process Batch (Fork) */
                printf("\n=== BATCH PROCESSING WITH FORK() ===\n");
                printf("This demonstrates:\n");
                printf("  • Process creation using fork()\n");
                printf("  • Parent-child process relationship\n");
                printf("  • Shared memory IPC between processes\n\n");
                
                if (scheduler_get_pending_count(manager->task_queue) == 0) {
                    printf("No pending tasks. Please add tasks first.\n");
                    printf("Would you like to add sample tasks? (1=Yes, 0=No): ");
                    int add_samples;
                    if (scanf("%d", &add_samples) == 1 && add_samples == 1) {
                        add_sample_tasks(manager);
                    }
                }
                
                if (scheduler_get_pending_count(manager->task_queue) > 0) {
                    printf("Enter batch size (tasks per child process): ");
                    int batch_size;
                    if (scanf("%d", &batch_size) == 1 && batch_size > 0) {
                        dm_process_batch(manager, batch_size);
                    } else {
                        printf("Invalid batch size. Using default: 2\n");
                        dm_process_batch(manager, 2);
                    }
                }
                break;
                
            case 8:  /* Process with Fork + Exec */
                printf("\n=== FORK() + EXEC() DEMONSTRATION ===\n");
                printf("This demonstrates:\n");
                printf("  • fork() - Creates child process\n");
                printf("  • exec() - Replaces child with download_worker program\n");
                printf("  • Shared memory IPC between processes\n\n");
                
                if (scheduler_get_pending_count(manager->task_queue) == 0) {
                    printf("No pending tasks. Please add tasks first.\n");
                    printf("Would you like to add sample tasks? (1=Yes, 0=No): ");
                    int add_samples_exec;
                    if (scanf("%d", &add_samples_exec) == 1 && add_samples_exec == 1) {
                        add_sample_tasks(manager);
                    }
                }
                
                if (scheduler_get_pending_count(manager->task_queue) > 0) {
                    /* Get pending tasks */
                    TaskQueue* queue = manager->task_queue;
                    pthread_mutex_lock(&queue->queue_mutex);
                    
                    DownloadTask* exec_tasks[MAX_TASKS];
                    int exec_count = 0;
                    
                    printf("How many tasks to process with fork()+exec()? ");
                    int num_exec;
                    pthread_mutex_unlock(&queue->queue_mutex);
                    
                    if (scanf("%d", &num_exec) == 1 && num_exec > 0) {
                        pthread_mutex_lock(&queue->queue_mutex);
                        for (int i = 0; i < queue->count && exec_count < num_exec; i++) {
                            if (queue->tasks[i] && queue->tasks[i]->status == TASK_PENDING) {
                                exec_tasks[exec_count++] = queue->tasks[i];
                            }
                        }
                        pthread_mutex_unlock(&queue->queue_mutex);
                        
                        if (exec_count > 0) {
                            ipc_process_with_exec(exec_tasks, exec_count, 
                                                 manager->shm_id, manager->shared_progress);
                        }
                    }
                }
                break;
                
            case 9:  /* Demonstrate Synchronization */
                printf("\n=== SYNCHRONIZATION DEMONSTRATION ===\n");
                printf("This demonstrates:\n");
                printf("  • POSIX Mutexes for mutual exclusion\n");
                printf("  • Semaphores for resource limiting\n\n");
                sync_demo_mutex();
                sync_demo_semaphore();
                break;
                
            case 10:  /* View Manager Status */
                dm_display_status(manager);
                break;
                
            case 0:  /* Exit */
                printf("\n=== EXITING ===\n");
                running = 0;
                break;
                
            default:
                printf("\n✗ Invalid choice. Please try again.\n");
                break;
        }
    }
}
