#include <JTHREAD_IPC.h>
#include <pthread.h>
#include <stdint.h>

size_t hash_pthread_t(void* key) {
    return (pthread_t) key;
}

int compare_pthread_t(const void* key1, const void* key2) {
    return (pthread_t) key2 - (pthread_t) key1;
}



JTHREAD_DIR* JTHREAD_DIR_new(void) {
    JTHREAD_DIR* dir = calloc(1, sizeof(*dir));

    // Create a new hashmap to store queues, keys are pthread_t
    JHASHMAP* map = JHASHMAP_new(
        hash_pthread_t, 
        compare_pthread_t );

    dir->map = map;
    pthread_mutex_init(&dir->init_tex, NULL);
    pthread_cond_init(&dir->init_cond, NULL);

    return dir;
}


int JTHREAD_DIR_new_queue(JTHREAD_DIR* dir, pthread_t thread) {
    // first, create the new message queue
    JMESSAGE_QUEUE* msg_queue = calloc(1, sizeof(*msg_queue));
    if (!msg_queue) {
        printf("Failed to allocate new message queue.\n");
        return 1;
    }
    /* Init synchronization vars */
    pthread_mutex_init(&msg_queue->mq_tex, NULL);
    pthread_cond_init(&msg_queue->mq_cond, NULL);

    // TODO ===============================================================
    msg_queue->queue = JVEC_new(NULL, NULL);
    if (!msg_queue->queue) {
        // TODO++++++++++++++++++++++++++++++++++++
        return 1;
    }

    // Add to dir. This is a write, so hold lock
    /* Associate the given thread id with the new queue in the directory*/
    if (JHASHMAP_add(dir->map, (void*) thread, (void*) msg_queue)) {
        printf("Failed to add new queue to directory.\n");
        return 1;
    }
  
    return 0;
}

JMESSAGE_QUEUE* JTHREAD_DIR_get_queue(JTHREAD_DIR* queue_dir, pthread_t thread) {
    return JHASHMAP_get(queue_dir->map, (void*)thread);
}


int JTHREAD_IPC_send(JTHREAD_DIR* dir, pthread_t thread, void* message) {
    if (!dir | !thread) {
        return -1;
    }

    JMESSAGE_QUEUE* my_queue = JTHREAD_DIR_get_queue(dir, pthread_self());
    if (!my_queue) {
        printf("JTHREAD_IPC_send: sending thread must have its own queue.\n");
        return -1;
    }
    JMESSAGE_QUEUE* their_queue = JTHREAD_DIR_get_queue(dir, thread);
    if (!their_queue) {
        printf("JTHREAD_IPC_send: receiver thread's queue does not exist.\n");
        return 1;
    }

    JMESSAGE* message_container = calloc(1, sizeof(JMESSAGE));
    if (!message_container) {
        printf("JTHREAD_IPC_send: message container could not be allocated.\n");
        return 1;
    }

    // Put contents inside message container
    message_container->message = message;
    message_container->sender = pthread_self();

    // Add to the reciever thread's queue
    pthread_mutex_lock(&their_queue->mq_tex);
    if (JVEC_append(their_queue->queue, (void*) message_container)) {
        printf("whoops.");
    }
    their_queue->num_messages++;
    pthread_cond_signal(&their_queue->mq_cond);
    pthread_mutex_unlock(&their_queue->mq_tex);


    // then sleep if don't have messages
    pthread_mutex_lock(&my_queue->mq_tex);
    if (my_queue->num_messages == 0) {
       pthread_cond_wait(&my_queue->mq_cond, &my_queue->mq_tex);
    }
    pthread_mutex_unlock(&my_queue->mq_tex);

    return 0;
}

int JTHREAD_IPC_reply(JTHREAD_DIR* dir, pthread_t thread, void* message) {
    if (!dir || !thread) {
        return -1;
    }

    JMESSAGE_QUEUE* their_queue = JTHREAD_DIR_get_queue(dir, thread);
    if (!their_queue) {
        printf("JTHREAD_IPC_send: receiver thread's queue does not exist.\n");
        return 1;
    }

    JMESSAGE* message_container = (JMESSAGE*) calloc(1, sizeof(JMESSAGE));
    if (!message_container) {
        printf("JTHREAD_IPC_send: message container could not be allocated.\n");
        return 1;
    }

    /* Put contents inside message container */
    message_container->message = message;
    message_container->sender = pthread_self();

    /* Add to the reciever thread's queue*/
    pthread_mutex_lock(&their_queue->mq_tex);
    if (JVEC_prepend(their_queue->queue, (void*) message_container)) {
        printf("whoops.");
    }
    their_queue->num_messages++;
    pthread_cond_signal(&their_queue->mq_cond);
    pthread_mutex_unlock(&their_queue->mq_tex);

    return 0;
}

void JTHREAD_IPC_thread_init(JTHREAD_DIR* dir) {
    pthread_mutex_lock(&dir->init_tex);
    if (!dir->started) {
        pthread_cond_wait(&dir->init_cond, &dir->init_tex);
    }
    pthread_mutex_unlock(&dir->init_tex);
}

JMESSAGE* JTHREAD_IPC_recv(JTHREAD_DIR* dir) {
    if (!dir) {
        return NULL;
    }

    JMESSAGE_QUEUE* my_queue = JTHREAD_DIR_get_queue(dir, pthread_self());
    if (!my_queue) {
        printf("JTHREAD_IPC_send: Thread's queue does not exist.\n");
        return NULL;
    }

    JMESSAGE* message;
    pthread_mutex_lock(&my_queue->mq_tex);
    while (my_queue->num_messages == 0) {
        pthread_cond_wait(&my_queue->mq_cond, &my_queue->mq_tex);
    }
    message = (JMESSAGE*) JVEC_pop(my_queue->queue);
    my_queue->num_messages--;
    pthread_mutex_unlock(&my_queue->mq_tex);
    return message;
}



