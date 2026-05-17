#include <JVEC.h>
#include <assert.h>
#include "../JHELPER.h"

void test_append_retrieve(size_t num) {
    char** vals = gen_unique_strings(num, 32);
    JVEC* vec = JVEC_new(NULL);

    printf("\nAppend performance:\n");
    long tm, start = cur_ms();
    for (size_t i = 0; i < num; i++) {
        JVEC_append(vec, vals[i]);
        assert(vec->len == i+1);
    }
    tm = cur_ms() - start;
    printf("%ld appends in %ld ms\n", num, tm);
    start = cur_ms();
    for (size_t i = 0; i < num; i++) {
        char* ret = JVEC_get(vec, i);
        assert(ret == vals[i]);
    }
    tm = cur_ms() - start;
    printf("%ld retrievals in %ld ms\n", num, tm);
    printf("%ld len, %ld l_space, %ld r_space\n", vec->len, vec->l_space, vec->r_space);

    JVEC_free(&vec);
    free_unique_strings(vals, num);
}

void test_prepend_retrieve(size_t num) {

    printf("\nPrepend performance:\n");
    char** vals = gen_unique_strings(num, 32);
    JVEC* vec = JVEC_new(NULL);

    long tm, start = cur_ms();
    for (size_t i = 0; i < num; i++) {
        JVEC_prepend(vec, vals[i]);
        assert(vec->len == i+1);
    }
    tm = cur_ms() - start;
    printf("%ld prepends in %ld ms\n", num, tm);

    start = cur_ms();
    for (size_t i = 0; i < num; i++) {
        char* ret = JVEC_get(vec, i);
        assert(ret == vals[num-(i+1)]);
    }
    tm = cur_ms() - start;
    printf("%ld retrievals in %ld ms\n", num, tm);
    printf("%ld len, %ld l_space, %ld r_space\n", vec->len, vec->l_space, vec->r_space);

    JVEC_free(&vec);
    free_unique_strings(vals, num);
}

void test_in_after(size_t num) {
    printf("\nin_after performance:\n");
    char** vals = gen_unique_strings(num, 32);
    JVEC* vec = JVEC_new(NULL);

    for (size_t i = 0; i < num; i+=2) {
        JVEC_append(vec, vals[i]);
    }
    size_t len = vec->len;

    assert(len == num/2);

    long tm, start = cur_ms();
    // now insert the other items
    for (size_t i = 1; i < num; i+=2) {
        assert(!JVEC_in_after(vec, vals[i], i-1));
        assert(vec->len == len+1);
        len++;
    }
    tm = cur_ms() - start;
    printf("%ld in_afters in %ld ms\n", num, tm);

    start = cur_ms();
    for (size_t i = 0; i < num; i++) {
        char* ret = JVEC_get(vec, i);
        assert(ret == vals[i]);
    }
    tm = cur_ms() - start;
    printf("%ld retrievals in %ld ms\n", num, tm);
    printf("%ld len, %ld l_space, %ld r_space\n", vec->len, vec->l_space, vec->r_space);

    JVEC_free(&vec);
    free_unique_strings(vals, num);
}


void test_in_before(size_t num) {
    printf("\nin_before performance:\n");
    char** vals = gen_unique_strings(num, 32);
    JVEC* vec = JVEC_new(NULL);

    for (size_t i = 1; i < num; i+=2) {
        JVEC_append(vec, vals[i]);
    }
    size_t len = vec->len;

    assert(len == num/2);

    long tm, start = cur_ms();
    // now insert the other items
    for (size_t i = 0; i < num; i+=2) {
        assert(!JVEC_in_before(vec, vals[i], i));
        assert(vec->len == len+1);
        len++;
    }
    tm = cur_ms() - start;
    printf("%ld in_befores in %ld ms\n", num, tm);

    start = cur_ms();
    for (size_t i = 0; i < num; i++) {
        char* ret = JVEC_get(vec, i);
        assert(ret == vals[i]);
    }
    tm = cur_ms() - start;
    printf("%ld retrievals in %ld ms\n", num, tm);
    printf("%ld len, %ld l_space, %ld r_space\n", vec->len, vec->l_space, vec->r_space);

    JVEC_free(&vec);
    free_unique_strings(vals, num);
}

void test_remove_forward(size_t num) {
    printf("\nremove forward performance\n");
    char** vals = gen_unique_strings(num, 32);
    JVEC* vec = JVEC_new(NULL);
    for (size_t i = 0; i < num; i++) {
        JVEC_append(vec, vals[i]);
    }

    size_t len = vec->len;
    char* data;

    long tm, start = cur_ms();
    for (size_t i = 0; i < num; i++) {
        data = JVEC_remove(vec, 0);
        assert(data);
        //printf("%s\n", data);
        assert(!strcmp(data, vals[i]));
        assert(vec->len == len-1);
        len--;
    }

    tm = cur_ms() - start;
    printf("%ld removals in %ld ms\n", num, tm);
    printf("%ld len, %ld l_space, %ld r_space\n", vec->len, vec->l_space, vec->r_space);
    
    JVEC_free(&vec);
    free_unique_strings(vals, num);
}

void print_vec(JVEC* vec);
void visual() {
    char* vals[16];
    for (int i = 0; i < 16; i++) {
        vals[i] = calloc(3, 1);
        sprintf(vals[i], "%d", i);
    }

    JVEC* vec = JVEC_new(NULL);
    for (int i = 0; i < 16; i++) {
        JVEC_append(vec, vals[i]);
        print_vec(vec);
    }

    printf("\n REMOVE \n\n");
    for (size_t i = 0; i < 16; i++) {
        char* data = JVEC_remove(vec, 0);
        assert(!strcmp(data, vals[i]));
        print_vec(vec);
    }
}
void print_vec(JVEC* vec) {


    printf("|");

    /* left l_spaceding */
    for (size_t i = 0; i < vec->l_space; i++) {
        printf("p|");
    }

    /* active elements */
    for (size_t i = 0; i < vec->len; i++) {

        char* str = vec->start[i];
        printf("%s|", str);
    }

    /* right l_spaceding */
    for (size_t i = vec->l_space + vec->len;
         i < vec->l_space + vec->r_space;
         i++) {

        printf("c|");
    }

    printf("\n");
}


int main(void) {

    test_append_retrieve(100000);
    test_prepend_retrieve(100000);
    test_in_after(100000);
    test_in_before(100000);
    test_remove_forward(100000);
    //visual();
}