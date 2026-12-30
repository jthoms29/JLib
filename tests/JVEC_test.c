#include <JVEC.h>
#include <assert.h>
#include <stdint.h>
#include <JHELPER.h>


void test_append_retrieve(size_t num) {
    char** vals = gen_unique_strings(num, 32);
    JVEC* vec = JVEC_new(NULL, NULL);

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
    JVEC* vec = JVEC_new(NULL, NULL);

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
    JVEC* vec = JVEC_new(NULL, NULL);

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
    JVEC* vec = JVEC_new(NULL, NULL);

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
    JVEC* vec = JVEC_new(NULL, NULL);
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

void test_remove_backward(size_t num) {
    printf("\nremove backward performance\n");
    char** vals = gen_unique_strings(num, 32);
    JVEC* vec = JVEC_new(NULL, NULL);
    for (size_t i = 0; i < num; i++) {
        JVEC_append(vec, vals[i]);
    }

    size_t len = vec->len;
    char* data;

    long tm, start = cur_ms();
    for (size_t i = 0; i < num; i++) {
        data = JVEC_remove(vec, len-1);
        assert(data);
        //printf("%s\n", data);
        assert(!strcmp(data, vals[num-i-1]));
        assert(vec->len == len-1);
        len--;
    }

    tm = cur_ms() - start;
    printf("%ld removals in %ld ms\n", num, tm);
    printf("%ld len, %ld l_space, %ld r_space\n", vec->len, vec->l_space, vec->r_space);
    
    JVEC_free(&vec);
    free_unique_strings(vals, num);
}

void test_remove_middle(size_t num) {
    printf("\nremove middle performance\n");
    char** vals = gen_unique_strings(num, 32);
    JVEC* vec = JVEC_new(NULL, NULL);
    for (size_t i = 0; i < num; i++) {
        JVEC_append(vec, vals[i]);
    }

    size_t len = vec->len;
    char* data;

    long tm, start = cur_ms();
    for (size_t i = 0; i < num; i++) {
        data = JVEC_remove(vec, len/2);
        assert(data);
        //printf("%s\n", data);
        assert(vec->len == len-1);
        len--;
    }

    tm = cur_ms() - start;
    printf("%ld removals in %ld ms\n", num, tm);
    printf("%ld len, %ld l_space, %ld r_space\n", vec->len, vec->l_space, vec->r_space);
    
    JVEC_free(&vec);
    free_unique_strings(vals, num);
}

void test_refill(size_t num) {
    char** vals = gen_unique_strings(num, 32);
    JVEC* vec = JVEC_new(NULL, NULL);

    printf("\nRefill performance:\n");
    for (size_t i = 0; i < num; i++) {
        JVEC_append(vec, vals[i]);
        assert(vec->len == i+1);
    }
    for (size_t i = 0; i < num; i++) {
        char* ret = JVEC_pop(vec);
        assert(ret == vals[num-i-1]);
    }
    size_t tm, cur = cur_ms();
    // now refill
    for (size_t i = 0; i < num; i++) {
        JVEC_append(vec, vals[i]);
        assert(vec->len == i+1);
    }
    tm = cur - cur_ms();
    printf("%ld refills in %ld ms\n", num, tm);
    printf("%ld len, %ld l_space, %ld r_space\n", vec->len, vec->l_space, vec->r_space);

    JVEC_free(&vec);
    free_unique_strings(vals, num);
}

void print_vec(JVEC* vec);
void test_sort(int num) {
    printf("\nsort performance\n");

    int vals[num];

    for (int i = 0; i < num; i++) {
        vals[i] = i;
    }

    JVEC* vec = JVEC_new(NULL, int_compare);
    for (int i = num-1; i >= 0; i--) {
        JVEC_append(vec, CAST_INT(vals[i]));
    }

    size_t len = vec->len;

    long tm, start = cur_ms();
    JVEC_sort(vec);
    tm = cur_ms() - start;
    printf("%d sorted in %ld ms\n", num, tm);
    // check if sorted
    for (int i = 0; i < num; i++) {
        int val = RETRV_INT(JVEC_get(vec, i));
        assert(val == i);

    }
    printf("%ld len, %ld l_space, %ld r_space\n", vec->len, vec->l_space, vec->r_space);
    
    JVEC_free(&vec);
}

void fuzz_test(size_t num, size_t iter) {
    printf("\nfuzz test performance\n");
    char** vals = gen_unique_strings(num, 32);
    JVEC* vec = JVEC_new(NULL, NULL);
    size_t curlen;

    size_t appends = 0;
    size_t prepends = 0;
    size_t in_afters = 0;
    size_t in_befores = 0;
    size_t deletions = 0;

    long start = cur_ms();

    for (size_t i = 0; i < iter; i++) {
        int op = rand() % 6;
        int k = rand() % num;
        size_t idx = (vec->len == 0) ? 0 : rand() % vec->len;

        char* val = vals[k];
        char* ret;
        switch (op) {
            case 0:
            JVEC_append(vec, val);
            appends++;
            break;

            case 1:
            JVEC_prepend(vec, val);
            prepends++;
            break;

            case 2:
            JVEC_in_after(vec, val, idx);
            in_afters++;
            break;

            case 3:
            JVEC_in_before(vec, val, idx);
            in_befores++;
            break;

            case 5:
            curlen = vec->len;
            ret = JVEC_remove(vec, idx);
            if (curlen > 0) {
                assert(ret);
            } 
            deletions++;
            break;
        }
    } 
    long tm = cur_ms() - start;

    printf("%ld appends, %ld prepends, %ld in_befores, %ld in_afters, %ld deletions in  %ld ms\n", appends, prepends, in_befores, in_afters, deletions, tm);
    printf("%ld l_space, %ld occupied, %ld r_space\n", vec->l_space, vec->len, vec->r_space);

    
    JVEC_free(&vec);
    free_unique_strings(vals, num);
}

void print_vec(JVEC* vec) {
    printf("|");
    /* left space */
    for (size_t i = 0; i < vec->l_space; i++) {
        printf("L|");
    }
    /* active elements */
    for (size_t i = 0; i < vec->len; i++) {

        char* str = vec->start[i];
        printf("%s|", str);
    }
    /* right space */
    for (size_t i = 0;
         i < vec->r_space;
         i++) {

        printf("R|");
    }
    printf("\n");
}


int main(void) {

    test_append_retrieve(100000);
    test_prepend_retrieve(100000);
    test_in_after(100000);
    test_in_before(100000);
    test_remove_forward(100000);
    test_remove_backward(100000);
    test_remove_middle(100000);
    test_refill(100000);
    test_sort(100000);
    fuzz_test(100000, 1000000);
    //visual();
}