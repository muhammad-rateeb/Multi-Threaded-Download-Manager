/*
 * Synchronization Module - sync.c
 * Multi-Threaded Download Manager
 * 
 * This module provides wrapper functions for synchronization primitives:
 *   - POSIX Mutexes (for mutual exclusion)
 *   - POSIX Semaphores (for resource counting/limiting)
 *   - Condition Variables (for thread signaling)
 * 
 * OS Concepts Demonstrated:
 *   - Mutual Exclusion (Critical Sections)
 *   - Semaphore-based Synchronization
 *   - Producer-Consumer Pattern Support
 */

#include "download_manager.h"

/* ============== MUTEX FUNCTIONS ============== */
/*
 * Mutexes provide mutual exclusion - only one thread can hold
 * the lock at a time, protecting critical sections.
 */

/*
 * Initialize a mutex
 * 
 * @param mutex: Pointer to pthread_mutex_t to initialize
 * @return: 0 on success, -1 on failure
 */
int sync_init_mutex(pthread_mutex_t* mutex) {
    if (mutex == NULL) {
        return -1;
    }
    
    if (pthread_mutex_init(mutex, NULL) != 0) {
        perror("[SYNC] Failed to initialize mutex");
        return -1;
    }
    
    return 0;
}

/*
 * Destroy a mutex
 * 
 * @param mutex: Pointer to mutex to destroy
 * @return: 0 on success, -1 on failure
 */
int sync_destroy_mutex(pthread_mutex_t* mutex) {
    if (mutex == NULL) {
        return -1;
    }
    
    if (pthread_mutex_destroy(mutex) != 0) {
        perror("[SYNC] Failed to destroy mutex");
        return -1;
    }
    
    return 0;
}

/*
 * Lock a mutex (acquire the lock)
 * Blocks if mutex is already held by another thread
 * 
 * @param mutex: Pointer to mutex to lock
 * @return: 0 on success, -1 on failure
 */
int sync_lock(pthread_mutex_t* mutex) {
    if (mutex == NULL) {
        return -1;
    }
    
    if (pthread_mutex_lock(mutex) != 0) {
        perror("[SYNC] Failed to lock mutex");
        return -1;
    }
    
    return 0;
}

/*
 * Unlock a mutex (release the lock)
 * 
 * @param mutex: Pointer to mutex to unlock
 * @return: 0 on success, -1 on failure
 */
int sync_unlock(pthread_mutex_t* mutex) {
    if (mutex == NULL) {
        return -1;
    }
    
    if (pthread_mutex_unlock(mutex) != 0) {
        perror("[SYNC] Failed to unlock mutex");
        return -1;
    }
    
    return 0;
}

/*
 * Try to lock a mutex without blocking
 * 
 * @param mutex: Pointer to mutex to try locking
 * @return: 0 if lock acquired, 1 if would block, -1 on error
 */
int sync_trylock(pthread_mutex_t* mutex) {
    if (mutex == NULL) {
        return -1;
    }
    
    int result = pthread_mutex_trylock(mutex);
    
    if (result == 0) {
        return 0;  /* Lock acquired */
    } else if (result == EBUSY) {
        return 1;  /* Would block - lock not acquired */
    } else {
        return -1; /* Error */
    }
}

/* ============== SEMAPHORE FUNCTIONS ============== */
/*
 * Semaphores are counting synchronization primitives.
 * They maintain a count and allow:
 *   - wait(): Decrement count (block if count is 0)
 *   - post(): Increment count (wake up waiting threads)
 * 
 * Use cases:
 *   - Limiting concurrent access to a resource
 *   - Producer-consumer synchronization
 */

/*
 * Initialize a semaphore
 * 
 * @param sem: Pointer to sem_t to initialize
 * @param value: Initial value of the semaphore
 * @return: 0 on success, -1 on failure
 */
int sync_init_semaphore(sem_t* sem, int value) {
    if (sem == NULL || value < 0) {
        return -1;
    }
    
    /* 
     * sem_init arguments:
     *   sem: Semaphore to initialize
     *   pshared: 0 for threads, 1 for processes
     *   value: Initial count
     */
    if (sem_init(sem, 0, value) != 0) {
        perror("[SYNC] Failed to initialize semaphore");
        return -1;
    }
    
    printf("[SYNC] Semaphore initialized with value %d\n", value);
    return 0;
}

/*
 * Destroy a semaphore
 * 
 * @param sem: Pointer to semaphore to destroy
 * @return: 0 on success, -1 on failure
 */
int sync_destroy_semaphore(sem_t* sem) {
    if (sem == NULL) {
        return -1;
    }
    
    if (sem_destroy(sem) != 0) {
        perror("[SYNC] Failed to destroy semaphore");
        return -1;
    }
    
    return 0;
}

/*
 * Wait on a semaphore (decrement / P operation)
 * Blocks if semaphore value is 0
 * 
 * @param sem: Pointer to semaphore
 * @return: 0 on success, -1 on failure
 */
int sync_wait_semaphore(sem_t* sem) {
    if (sem == NULL) {
        return -1;
    }
    
    if (sem_wait(sem) != 0) {
        if (errno != EINTR) {  /* Ignore if interrupted by signal */
            perror("[SYNC] Failed to wait on semaphore");
            return -1;
        }
    }
    
    return 0;
}

/*
 * Post to a semaphore (increment / V operation)
 * Wakes up one waiting thread if any
 * 
 * @param sem: Pointer to semaphore
 * @return: 0 on success, -1 on failure
 */
int sync_post_semaphore(sem_t* sem) {
    if (sem == NULL) {
        return -1;
    }
    
    if (sem_post(sem) != 0) {
        perror("[SYNC] Failed to post semaphore");
        return -1;
    }
    
    return 0;
}

/*
 * Try to wait on a semaphore without blocking
 * 
 * @param sem: Pointer to semaphore
 * @return: 0 if decremented, 1 if would block, -1 on error
 */
int sync_trywait_semaphore(sem_t* sem) {
    if (sem == NULL) {
        return -1;
    }
    
    if (sem_trywait(sem) == 0) {
        return 0;  /* Decremented successfully */
    }
    
    if (errno == EAGAIN) {
        return 1;  /* Would block */
    }
    
    return -1;  /* Error */
}

/*
 * Get current value of semaphore
 * 
 * @param sem: Pointer to semaphore
 * @return: Current value, or -1 on error
 */
int sync_get_semaphore_value(sem_t* sem) {
    if (sem == NULL) {
        return -1;
    }
    
    int value;
    if (sem_getvalue(sem, &value) != 0) {
        perror("[SYNC] Failed to get semaphore value");
        return -1;
    }
    
    return value;
}

/* ============== CONDITION VARIABLE FUNCTIONS ============== */
/*
 * Condition variables allow threads to wait for specific conditions.
 * Used with mutexes to implement wait-notify patterns.
 */

/*
 * Initialize a condition variable
 * 
 * @param cond: Pointer to pthread_cond_t to initialize
 * @return: 0 on success, -1 on failure
 */
int sync_init_condition(pthread_cond_t* cond) {
    if (cond == NULL) {
        return -1;
    }
    
    if (pthread_cond_init(cond, NULL) != 0) {
        perror("[SYNC] Failed to initialize condition variable");
        return -1;
    }
    
    return 0;
}

/*
 * Destroy a condition variable
 * 
 * @param cond: Pointer to condition variable to destroy
 * @return: 0 on success, -1 on failure
 */
int sync_destroy_condition(pthread_cond_t* cond) {
    if (cond == NULL) {
        return -1;
    }
    
    if (pthread_cond_destroy(cond) != 0) {
        perror("[SYNC] Failed to destroy condition variable");
        return -1;
    }
    
    return 0;
}

/*
 * Wait on a condition variable
 * Atomically releases mutex and waits for signal
 * 
 * @param cond: Pointer to condition variable
 * @param mutex: Pointer to associated mutex
 * @return: 0 on success, -1 on failure
 */
int sync_wait_condition(pthread_cond_t* cond, pthread_mutex_t* mutex) {
    if (cond == NULL || mutex == NULL) {
        return -1;
    }
    
    if (pthread_cond_wait(cond, mutex) != 0) {
        perror("[SYNC] Failed to wait on condition");
        return -1;
    }
    
    return 0;
}

/*
 * Signal one waiting thread
 * 
 * @param cond: Pointer to condition variable
 * @return: 0 on success, -1 on failure
 */
int sync_signal_condition(pthread_cond_t* cond) {
    if (cond == NULL) {
        return -1;
    }
    
    if (pthread_cond_signal(cond) != 0) {
        perror("[SYNC] Failed to signal condition");
        return -1;
    }
    
    return 0;
}

/*
 * Broadcast to all waiting threads
 * 
 * @param cond: Pointer to condition variable
 * @return: 0 on success, -1 on failure
 */
int sync_broadcast_condition(pthread_cond_t* cond) {
    if (cond == NULL) {
        return -1;
    }
    
    if (pthread_cond_broadcast(cond) != 0) {
        perror("[SYNC] Failed to broadcast condition");
        return -1;
    }
    
    return 0;
}

/* ============== DEMONSTRATION FUNCTIONS ============== */

/*
 * Demonstrate mutex usage with a critical section
 * Shows how mutex protects shared data
 */
void sync_demo_mutex(void) {
    printf("\n=== MUTEX DEMONSTRATION ===\n");
    printf("Mutexes provide mutual exclusion for critical sections.\n");
    printf("Only one thread can hold the mutex at a time.\n\n");
    
    pthread_mutex_t demo_mutex;
    sync_init_mutex(&demo_mutex);
    
    printf("1. Acquiring mutex lock...\n");
    sync_lock(&demo_mutex);
    printf("   -> Mutex locked! Critical section entered.\n");
    
    printf("2. Performing protected operations...\n");
    printf("   -> Reading/writing shared data safely.\n");
    
    printf("3. Releasing mutex lock...\n");
    sync_unlock(&demo_mutex);
    printf("   -> Mutex unlocked! Critical section exited.\n");
    
    sync_destroy_mutex(&demo_mutex);
    printf("=== END MUTEX DEMO ===\n\n");
}

/*
 * Demonstrate semaphore usage
 * Shows how semaphores limit concurrent access
 */
void sync_demo_semaphore(void) {
    printf("\n=== SEMAPHORE DEMONSTRATION ===\n");
    printf("Semaphores limit concurrent access to resources.\n");
    printf("Example: Limiting to 3 concurrent downloads.\n\n");
    
    sem_t demo_sem;
    sync_init_semaphore(&demo_sem, 3);
    
    printf("Initial semaphore value: %d\n\n", sync_get_semaphore_value(&demo_sem));
    
    printf("Download 1 starting (sem_wait)...\n");
    sync_wait_semaphore(&demo_sem);
    printf("   Value after: %d\n", sync_get_semaphore_value(&demo_sem));
    
    printf("Download 2 starting (sem_wait)...\n");
    sync_wait_semaphore(&demo_sem);
    printf("   Value after: %d\n", sync_get_semaphore_value(&demo_sem));
    
    printf("Download 3 starting (sem_wait)...\n");
    sync_wait_semaphore(&demo_sem);
    printf("   Value after: %d (would block new downloads)\n", 
           sync_get_semaphore_value(&demo_sem));
    
    printf("\nDownload 1 completed (sem_post)...\n");
    sync_post_semaphore(&demo_sem);
    printf("   Value after: %d (slot available)\n", sync_get_semaphore_value(&demo_sem));
    
    /* Cleanup */
    sync_post_semaphore(&demo_sem);
    sync_post_semaphore(&demo_sem);
    sync_destroy_semaphore(&demo_sem);
    
    printf("=== END SEMAPHORE DEMO ===\n\n");
}
