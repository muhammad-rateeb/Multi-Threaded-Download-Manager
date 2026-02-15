/*
 * Thread Pool Module - thread_pool.c
 * Multi-Threaded Download Manager
 * 
 * This module implements a thread pool for concurrent download execution.
 * Worker threads process download tasks from the priority queue.
 * 
 * OS Concepts Demonstrated:
 *   - POSIX Threads (pthread)
 *   - Thread Creation and Management
 *   - Semaphores for limiting concurrent downloads
 *   - Thread Synchronization
 */

#include "download_manager.h"

/* Global variables for worker thread context */
typedef struct WorkerContext {
    ThreadPool* pool;
    TaskQueue* queue;
    SharedProgress* progress;
    int thread_id;
} WorkerContext;

static WorkerContext* worker_contexts[MAX_WORKER_THREADS];

/*
 * Initialize the thread pool
 * Creates data structures but doesn't start threads yet
 * 
 * @param num_threads: Number of worker threads to create (1-5)
 * @return: Pointer to initialized ThreadPool, or NULL on failure
 */
ThreadPool* threadpool_init(int num_threads) {
    /* Validate thread count */
    if (num_threads < 1) num_threads = 1;
    if (num_threads > MAX_WORKER_THREADS) num_threads = MAX_WORKER_THREADS;
    
    /* Allocate thread pool structure */
    ThreadPool* pool = (ThreadPool*)malloc(sizeof(ThreadPool));
    if (pool == NULL) {
        perror("Failed to allocate thread pool");
        return NULL;
    }
    
    /* Initialize pool properties */
    pool->thread_count = num_threads;
    pool->active_downloads = 0;
    pool->shutdown = 0;
    
    /* Initialize mutex for pool state */
    if (pthread_mutex_init(&pool->pool_mutex, NULL) != 0) {
        perror("Failed to initialize pool mutex");
        free(pool);
        return NULL;
    }
    
    /* 
     * Initialize semaphore to limit concurrent downloads
     * This demonstrates SEMAPHORE usage - limiting access to a resource
     */
    if (sem_init(&pool->download_semaphore, 0, num_threads) != 0) {
        perror("Failed to initialize download semaphore");
        pthread_mutex_destroy(&pool->pool_mutex);
        free(pool);
        return NULL;
    }
    
    /* Initialize worker contexts */
    for (int i = 0; i < MAX_WORKER_THREADS; i++) {
        worker_contexts[i] = NULL;
    }
    
    printf("[THREAD POOL] Initialized with %d worker threads\n", num_threads);
    return pool;
}

/*
 * Worker thread function
 * Each worker thread runs this function to process download tasks
 * 
 * Demonstrates:
 *   - Thread execution
 *   - Semaphore wait/post for resource limiting
 *   - Mutex for shared data protection
 * 
 * @param arg: Pointer to WorkerContext structure
 * @return: NULL
 */
void* worker_thread_function(void* arg) {
    WorkerContext* context = (WorkerContext*)arg;
    ThreadPool* pool = context->pool;
    TaskQueue* queue = context->queue;
    SharedProgress* progress = context->progress;
    int thread_id = context->thread_id;
    
    printf("[THREAD %d] Worker thread started\n", thread_id);
    
    while (!pool->shutdown) {
        /* 
         * Wait on semaphore before taking a download slot
         * This limits the number of concurrent downloads
         */
        sem_wait(&pool->download_semaphore);
        
        /* Check if shutdown was requested while waiting */
        if (pool->shutdown) {
            sem_post(&pool->download_semaphore);
            break;
        }
        
        /* Get next task from scheduler (priority-based) */
        DownloadTask* task = scheduler_get_next_task(queue);
        
        if (task == NULL) {
            /* No pending tasks, release semaphore and wait a bit */
            sem_post(&pool->download_semaphore);
            usleep(100000);  /* Sleep 100ms before checking again */
            continue;
        }
        
        /* Update pool state */
        pthread_mutex_lock(&pool->pool_mutex);
        pool->active_downloads++;
        pthread_mutex_unlock(&pool->pool_mutex);
        
        /* Assign this thread to the task */
        task->assigned_thread = thread_id;
        task->start_time = time(NULL);
        
        printf("[THREAD %d] Processing task %d: %s (Priority: %d)\n",
               thread_id, task->task_id, task->filename, task->priority);
        
        /* 
         * Simulate the download process
         * In a real implementation, this would perform actual network I/O
         */
        dm_simulate_download(task, progress);
        
        /* Update task status */
        task->status = TASK_COMPLETED;
        task->end_time = time(NULL);
        
        /* Update pool state */
        pthread_mutex_lock(&pool->pool_mutex);
        pool->active_downloads--;
        pthread_mutex_unlock(&pool->pool_mutex);
        
        printf("[THREAD %d] Completed task %d in %ld seconds\n",
               thread_id, task->task_id, task->end_time - task->start_time);
        
        /* Release semaphore for next download */
        sem_post(&pool->download_semaphore);
    }
    
    printf("[THREAD %d] Worker thread shutting down\n", thread_id);
    return NULL;
}

/*
 * Start all worker threads
 * 
 * @param pool: Pointer to the thread pool
 * @param queue: Pointer to the task queue
 * @param progress: Pointer to shared progress memory
 */
void threadpool_start(ThreadPool* pool, TaskQueue* queue, SharedProgress* progress) {
    if (pool == NULL || queue == NULL) return;
    
    /* Guard against double-start to prevent thread/memory leaks */
    if (worker_contexts[0] != NULL) {
        printf("[THREAD POOL] Worker threads already started.\n");
        return;
    }
    
    printf("[THREAD POOL] Starting %d worker threads...\n", pool->thread_count);
    
    for (int i = 0; i < pool->thread_count; i++) {
        /* Create worker context */
        worker_contexts[i] = (WorkerContext*)malloc(sizeof(WorkerContext));
        if (worker_contexts[i] == NULL) {
            perror("Failed to allocate worker context");
            continue;
        }
        
        worker_contexts[i]->pool = pool;
        worker_contexts[i]->queue = queue;
        worker_contexts[i]->progress = progress;
        worker_contexts[i]->thread_id = i;
        
        /* Create worker thread */
        if (pthread_create(&pool->workers[i], NULL, 
                          worker_thread_function, worker_contexts[i]) != 0) {
            perror("Failed to create worker thread");
            free(worker_contexts[i]);
            worker_contexts[i] = NULL;
        } else {
            printf("[THREAD POOL] Worker thread %d created\n", i);
        }
    }
}

/*
 * Stop all worker threads gracefully
 * 
 * @param pool: Pointer to the thread pool
 */
void threadpool_stop(ThreadPool* pool) {
    if (pool == NULL) return;
    
    printf("[THREAD POOL] Stopping worker threads...\n");
    
    /* Set shutdown flag */
    pool->shutdown = 1;
    
    /* Post to semaphore to wake up waiting threads */
    for (int i = 0; i < pool->thread_count; i++) {
        sem_post(&pool->download_semaphore);
    }
    
    /* Wait for all threads to finish */
    for (int i = 0; i < pool->thread_count; i++) {
        if (pthread_join(pool->workers[i], NULL) == 0) {
            printf("[THREAD POOL] Worker thread %d joined\n", i);
        }
        
        /* Free worker context */
        if (worker_contexts[i] != NULL) {
            free(worker_contexts[i]);
            worker_contexts[i] = NULL;
        }
    }
    
    printf("[THREAD POOL] All worker threads stopped\n");
}

/*
 * Destroy the thread pool and free all resources
 * 
 * @param pool: Pointer to the thread pool
 */
void threadpool_destroy(ThreadPool* pool) {
    if (pool == NULL) return;
    
    /* Ensure threads are stopped */
    if (!pool->shutdown) {
        threadpool_stop(pool);
    }
    
    /* Destroy synchronization primitives */
    sem_destroy(&pool->download_semaphore);
    pthread_mutex_destroy(&pool->pool_mutex);
    
    /* Free the pool structure */
    free(pool);
    printf("[THREAD POOL] Thread pool destroyed\n");
}
