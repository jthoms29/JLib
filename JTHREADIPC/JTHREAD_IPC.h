#ifndef JTHREAD_IPC_H
#define JTHREAD_IPC_H
#include <stddef.h>
#include <stdio.h>
#include <pthread.h>
#include <string.h>
#include <../JVEC/JVEC.h>
#include <../JHASHMAP/JHASHMAP.h>

typedef struct JMESSAGE {
    void* message;
    size_t message_size;
    pthread_t sender;
} JMESSAGE;

typedef struct JMESSAGE_QUEUE {
    /* Queue of messages that can be sent to this thread */
    JVEC* queue;
    /* Mutex and condition variable. The thread will block after sending a message*/
    pthread_mutex_t mq_tex;
    pthread_cond_t mq_cond;
    size_t num_messages;
} JMESSAGE_QUEUE;



typedef struct JTHREAD_DIR {
    JHASHMAP* map;
    pthread_mutex_t init_tex;
    pthread_cond_t init_cond;
    int started;
} JTHREAD_DIR;

JTHREAD_DIR* JTHREAD_DIR_new(void);
/*
 * Sends a message to the thread of this index in the thread table. Blocks, so
 * will only be awakened when a message is sent back.
 */
int JTHREAD_IPC_send(JTHREAD_DIR* dir, pthread_t thread, void* message);

/*
 * Sends a message and wakes the specified thread.. Does not block, so
 * the sending thread remains active. 
 */
int JTHREAD_IPC_reply(JTHREAD_DIR* dir, pthread_t thread, void* message);



/* ##########################################################################
    The following functions are for the message queue directory. Use this to get the message queue associated
    with a specific thread id.
*/

/*

*/
JTHREAD_DIR* JTRHEAD_DIR_new(void);

void JTHREAD_IPC_thread_init(JTHREAD_DIR* dir);
JMESSAGE* JTHREAD_IPC_recv(JTHREAD_DIR* dir);
/*

*/
int JTHREAD_DIR_new_queue(JTHREAD_DIR* dir, pthread_t thread);

JMESSAGE_QUEUE* JTHREAD_DIR_get_queue(JTHREAD_DIR* dir, pthread_t thread);

#endif

