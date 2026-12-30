#include <JTHREAD_IPC.h>
#include <bits/pthreadtypes.h>
#include <pthread.h>
#include <assert.h>
pthread_t t1;
pthread_t t2;
JTHREAD_DIR* dir;

void* test1(void* arg) {
    printf("Hello1\n");
    JTHREAD_IPC_thread_init(dir);
    char msg[8];
    strcpy(msg, "hello1");
    printf("sending\n");
    for (int i = 0; i < 10000; i++) {
        JTHREAD_IPC_send(dir, t2, msg);
        char* msg = JTHREAD_IPC_recv(dir)->message;
        if (msg == NULL) {
            printf("i");
        }
        printf("%s\n", msg);
    }
    printf("1 Unblocked");
}

void* test2(void* arg) {
    printf("hello2\n");
    JTHREAD_IPC_thread_init(dir);
    char msg[8];
    strcpy(msg, "hello2");
    for(int i = 0; i < 10000; i++) {
    JTHREAD_IPC_recv(dir);
    JTHREAD_IPC_reply(dir, t1, msg);
    }
}

int main(void) {
    dir = JTHREAD_DIR_new();
    pthread_mutex_lock(&dir->init_tex);
    pthread_create(&t1, 0, test1, NULL);
    pthread_create(&t2, 0, test2, NULL);
    JTHREAD_DIR_new_queue(dir, t1);
    JTHREAD_DIR_new_queue(dir, t2);
    dir->started = 1;
    pthread_cond_signal(&dir->init_cond);
    pthread_mutex_unlock(&dir->init_tex);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
}