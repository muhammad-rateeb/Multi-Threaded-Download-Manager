/*
 * Scheduler Module - scheduler.c
 * Multi-Threaded Download Manager
 * 
 * This module implements Priority-Based CPU Scheduling for download tasks.
 * Tasks with higher priority values are executed before lower priority tasks.
 * 
 * OS Concepts Demonstrated:
 *   - CPU Scheduling Algorithm (Priority Scheduling)
 *   - Dynamic Memory Allocation
 *   - Mutex Synchronization for thread-safe queue operations
 */

#include "download_manager.h"

/*
 * Initialize the task queue (priority queue)
 * Allocates memory and initializes synchronization primitives
 * 
 * Returns: Pointer to initialized TaskQueue, or NULL on failure
 */
TaskQueue* scheduler_init(void) {
    TaskQueue* queue = (TaskQueue*)malloc(sizeof(TaskQueue));
    if (queue == NULL) {
        perror("Failed to allocate memory for task queue");
        return NULL;
    }
    
    /* Initialize queue properties */
    queue->count = 0;
    queue->front = 0;
    queue->rear = -1;
    
    /* Initialize all task pointers to NULL */
    for (int i = 0; i < MAX_TASKS; i++) {
        queue->tasks[i] = NULL;
    }
    
    /* Initialize mutex for thread-safe operations */
    if (pthread_mutex_init(&queue->queue_mutex, NULL) != 0) {
        perror("Failed to initialize queue mutex");
        free(queue);
        return NULL;
    }
    
    /* Initialize condition variables */
    if (pthread_cond_init(&queue->queue_not_empty, NULL) != 0) {
        perror("Failed to initialize condition variable");
        pthread_mutex_destroy(&queue->queue_mutex);
        free(queue);
        return NULL;
    }
    
    if (pthread_cond_init(&queue->queue_not_full, NULL) != 0) {
        perror("Failed to initialize condition variable");
        pthread_cond_destroy(&queue->queue_not_empty);
        pthread_mutex_destroy(&queue->queue_mutex);
        free(queue);
        return NULL;
    }
    
    printf("[SCHEDULER] Task queue initialized successfully\n");
    return queue;
}

/*
 * Destroy the task queue and free all resources
 * 
 * @param queue: Pointer to the task queue to destroy
 */
void scheduler_destroy(TaskQueue* queue) {
    if (queue == NULL) return;
    
    /* Lock before cleanup */
    pthread_mutex_lock(&queue->queue_mutex);
    
    /* Free any remaining tasks */
    for (int i = 0; i < MAX_TASKS; i++) {
        if (queue->tasks[i] != NULL) {
            free(queue->tasks[i]);
            queue->tasks[i] = NULL;
        }
    }
    
    pthread_mutex_unlock(&queue->queue_mutex);
    
    /* Destroy synchronization primitives */
    pthread_cond_destroy(&queue->queue_not_empty);
    pthread_cond_destroy(&queue->queue_not_full);
    pthread_mutex_destroy(&queue->queue_mutex);
    
    /* Free the queue structure */
    free(queue);
    printf("[SCHEDULER] Task queue destroyed\n");
}

/*
 * Add a task to the priority queue
 * Tasks are inserted in priority order (higher priority first)
 * 
 * This implements the PRIORITY SCHEDULING algorithm where:
 * - Each task has a priority value
 * - Higher priority tasks are placed before lower priority tasks
 * - Equal priority tasks follow FCFS order
 * 
 * @param queue: Pointer to the task queue
 * @param task: Pointer to the task to add
 * @return: 0 on success, -1 on failure
 */
int scheduler_add_task(TaskQueue* queue, DownloadTask* task) {
    if (queue == NULL || task == NULL) {
        return -1;
    }
    
    pthread_mutex_lock(&queue->queue_mutex);
    
    /* Check if queue is full */
    if (queue->count >= MAX_TASKS) {
        pthread_mutex_unlock(&queue->queue_mutex);
        printf("[SCHEDULER] Queue is full, cannot add task\n");
        return -1;
    }
    
    /* Find the correct position based on priority (higher priority first) */
    int insert_pos = queue->count;
    
    /* Priority-based insertion: find position where new task should go */
    for (int i = 0; i < queue->count; i++) {
        if (queue->tasks[i] != NULL && task->priority > queue->tasks[i]->priority) {
            insert_pos = i;
            break;
        }
    }
    
    /* Shift tasks to make room for new task */
    for (int i = queue->count; i > insert_pos; i--) {
        queue->tasks[i] = queue->tasks[i - 1];
    }
    
    /* Insert the new task */
    queue->tasks[insert_pos] = task;
    queue->count++;
    
    printf("[SCHEDULER] Task %d added with priority %d (position %d)\n", 
           task->task_id, task->priority, insert_pos);
    
    /* Signal that queue is not empty */
    pthread_cond_signal(&queue->queue_not_empty);
    
    pthread_mutex_unlock(&queue->queue_mutex);
    return 0;
}

/*
 * Get the next task to execute (highest priority)
 * This is the core of the CPU scheduling algorithm
 * 
 * @param queue: Pointer to the task queue
 * @return: Pointer to the highest priority pending task, or NULL if none
 */
DownloadTask* scheduler_get_next_task(TaskQueue* queue) {
    if (queue == NULL) return NULL;
    
    pthread_mutex_lock(&queue->queue_mutex);
    
    /* Find the first pending task (already sorted by priority) */
    DownloadTask* next_task = NULL;
    
    for (int i = 0; i < queue->count; i++) {
        if (queue->tasks[i] != NULL && queue->tasks[i]->status == TASK_PENDING) {
            next_task = queue->tasks[i];
            break;
        }
    }
    
    if (next_task != NULL) {
        next_task->status = TASK_RUNNING;
        printf("[SCHEDULER] Dispatching task %d (priority: %d)\n", 
               next_task->task_id, next_task->priority);
    }
    
    pthread_mutex_unlock(&queue->queue_mutex);
    return next_task;
}

/*
 * Reorder the queue by priority
 * Uses insertion sort for efficiency on mostly-sorted data
 * 
 * @param queue: Pointer to the task queue
 */
void scheduler_reorder_by_priority(TaskQueue* queue) {
    if (queue == NULL || queue->count <= 1) return;
    
    pthread_mutex_lock(&queue->queue_mutex);
    
    /* Insertion sort by priority (descending) */
    for (int i = 1; i < queue->count; i++) {
        DownloadTask* key = queue->tasks[i];
        int j = i - 1;
        
        while (j >= 0 && queue->tasks[j] != NULL && key != NULL &&
               queue->tasks[j]->priority < key->priority) {
            queue->tasks[j + 1] = queue->tasks[j];
            j--;
        }
        queue->tasks[j + 1] = key;
    }
    
    printf("[SCHEDULER] Queue reordered by priority\n");
    pthread_mutex_unlock(&queue->queue_mutex);
}

/*
 * Display all tasks in the queue with their status
 * 
 * @param queue: Pointer to the task queue
 */
void scheduler_display_queue(TaskQueue* queue) {
    if (queue == NULL) {
        printf("Queue is NULL\n");
        return;
    }
    
    pthread_mutex_lock(&queue->queue_mutex);
    
    printf("\n╔══════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                           TASK QUEUE (Priority Scheduled)                    ║\n");
    printf("╠══════════════════════════════════════════════════════════════════════════════╣\n");
    printf("║ Total Tasks in Queue: %-56d ║\n", queue->count);
    printf("╠══════╦══════════════════════════╦══════════╦════════════╦════════════════════╣\n");
    printf("║  ID  ║        Filename          ║ Priority ║   Status   ║     Progress       ║\n");
    printf("╠══════╬══════════════════════════╬══════════╬════════════╬════════════════════╣\n");
    
    if (queue->count == 0) {
        printf("║                              No tasks in queue                               ║\n");
    } else {
        for (int i = 0; i < queue->count; i++) {
            if (queue->tasks[i] != NULL) {
                DownloadTask* t = queue->tasks[i];
                int progress = (t->file_size > 0) ? 
                    (int)((t->downloaded_bytes * 100) / t->file_size) : 0;
                
                printf("║ %4d ║ %-24.24s ║    %2d    ║ %-10s ║ %3d%% %-14s║\n",
                       t->task_id,
                       t->filename,
                       t->priority,
                       status_to_string(t->status),
                       progress,
                       "");
            }
        }
    }
    
    printf("╚══════╩══════════════════════════╩══════════╩════════════╩════════════════════╝\n\n");
    
    pthread_mutex_unlock(&queue->queue_mutex);
}

/*
 * Get the number of pending tasks
 * 
 * @param queue: Pointer to the task queue
 * @return: Number of pending tasks
 */
int scheduler_get_pending_count(TaskQueue* queue) {
    if (queue == NULL) return 0;
    
    pthread_mutex_lock(&queue->queue_mutex);
    
    int pending = 0;
    for (int i = 0; i < queue->count; i++) {
        if (queue->tasks[i] != NULL && queue->tasks[i]->status == TASK_PENDING) {
            pending++;
        }
    }
    
    pthread_mutex_unlock(&queue->queue_mutex);
    return pending;
}
