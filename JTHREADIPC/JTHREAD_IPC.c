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
    if (!dir | !thread) {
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
        pthread_cond_wait(&dir->init_cond, NULL);
    }
    pthread_mutex_unlock(&dir->init_tex);
}

JMESSAGE* JTHREAD_IPC_get_message(JTHREAD_DIR* dir) {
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
    if (my_queue->num_messages == 0) {
        message = NULL;
    }
    else {
        message = (JMESSAGE*) JVEC_pop(my_queue->queue);
        my_queue->num_messages--;
    }
    pthread_mutex_unlock(&my_queue->mq_tex);
    return message;
}



void* hello(void*) {
    printf("this is thread %ld\n", pthread_self());
    return 0;
}

pthread_t test1;
pthread_t test2;

JTHREAD_DIR* queue_dir;


void* test_send(void* id) {
    JTHREAD_IPC_thread_init(queue_dir);
    pthread_t main = (pthread_t) id;
    char* message = calloc(6, sizeof(char));
    strcpy(message, "hello");
    JTHREAD_IPC_send(queue_dir, main, (void*) message);
    return NULL;
}

void* test1_send(void*) {
        JTHREAD_IPC_thread_init(queue_dir);
        char* message = calloc(10, sizeof(char));
        strcpy(message, "hello t1");

        for (int i = 0; i < 10000; i++) {
        JTHREAD_IPC_send(queue_dir, test2, (void*) message);
        JMESSAGE* mes = JTHREAD_IPC_get_message(queue_dir);
        if (!mes) {
            printf("t1 message is null\n");
        }
        else {
            printf("%s\n", (char*) mes->message);
        }
        //JTHREAD_IPC_reply(queue_dir, test1, (void*) message);
    }
}

void* test2_send(void* id) {
    JTHREAD_IPC_thread_init(queue_dir);
    char* message = calloc(10, sizeof(char));
    strcpy(message, "hello t2");

    for (int i = 0; i < 10000; i++) {
        JTHREAD_IPC_send(queue_dir, (pthread_t) id, (void*) message);

        JMESSAGE* mes = JTHREAD_IPC_get_message(queue_dir);
        if (!mes) {
            printf("t2 message is null\n");
        }
        else {
            printf("%s\n", (char*) mes->message);
        }

        JTHREAD_IPC_reply(queue_dir, test1, (void*) message);
    }
}


int main(void) {
    queue_dir = JTHREAD_DIR_new();
    pthread_mutex_lock(&queue_dir->init_tex);
    pthread_create(&test1, NULL, test1_send, (void*) pthread_self());
    pthread_create(&test2, NULL, test2_send, (void*) pthread_self());
    JTHREAD_DIR_new_queue(queue_dir, pthread_self());
    JTHREAD_DIR_new_queue(queue_dir, test1);
    JTHREAD_DIR_new_queue(queue_dir, test2);
   
    queue_dir->started = 1;
    pthread_cond_signal(&queue_dir->init_cond);
    pthread_mutex_unlock(&queue_dir->init_tex);
    
   // pthread_join(test1, NULL);
    //pthread_join(test2, NULL );
    JMESSAGE_QUEUE* queue1 = JTHREAD_DIR_get_queue(queue_dir, test1);
    if (!queue1) {
        printf("test1's queue doesn't exist.\n");
    }
    JMESSAGE_QUEUE* queue2 = JTHREAD_DIR_get_queue(queue_dir, test2);
    if (!queue2) {
        printf("test2's queue doesn't exist.\n");

    }

    /*
    char* message = "This is a new message\n";
    if (JTHREAD_IPC_reply(queue_dir, test1, (void*) message)) {
        printf("Issue sending.\n");
    }

    char* message2 = "another message\n";
    if (JTHREAD_IPC_reply(queue_dir, test2, (void*) message2)) {
        printf("Issue sending.\n");
    }

    JMESSAGE_QUEUE* t1q = JTHREAD_DIR_get_queue(queue_dir, test1);
    JMESSAGE* messagebox = (JMESSAGE*) JLIST_pop(t1q->list);
    printf("%s\n", (char*) messagebox->message);

    t1q = JTHREAD_DIR_get_queue(queue_dir, test2);
    messagebox = (JMESSAGE*) JLIST_pop(t1q->list);
    printf("%s\n", (char*) messagebox->message);
    */

    pthread_join(test1, NULL);
    pthread_join(test2, NULL );
    /*
    JMESSAGE* mes;
    while ((mes = JTHREAD_IPC_get_message(queue_dir))) {
        printf("%s\n", (char*) mes->message);
    }
        */
}
