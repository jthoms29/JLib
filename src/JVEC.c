#include <JVEC.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>
#include <stdint.h>

static inline int JVEC_resize(JVEC* vec, enum resize_action act) {
  
    size_t old_l = vec->l_space;
    size_t old_r = vec->r_space;

    size_t new_l = old_l;
    size_t new_r = old_r;


    size_t len = vec->len;
    switch (act) {
        case GROW_RIGHT:
            new_r = (len > 0) ? len : INITIAL_R; 
            break;
        case SHRINK_RIGHT:
            assert(old_r >= INITIAL_R*2);
            new_r = old_r / 2;
            break;
        
        case GROW_LEFT:
            new_l = (len > 0) ? len : INITIAL_L;
            break;
        case SHRINK_LEFT: 
            assert(old_l >= INITIAL_L*2);
            new_l = old_l / 2;
            break;
    }

    size_t total_alloc = new_l + len + new_r;


    if (act == SHRINK_LEFT) {
        memmove(vec->head + new_l, vec->start, len*sizeof(void*));
    }

    void** new_head = (void**) realloc(vec->head, (total_alloc) * sizeof(void*));
    if (!new_head) {
        perror("Failed to resize vec.");
        return 1;
    }

    if (act == GROW_LEFT) {
        memmove(new_head + new_l, new_head + old_l, len*sizeof(void*));
    }
    vec->head = new_head;
    vec->start = new_head + new_l;


    vec->l_space = new_l;
    vec->r_space = new_r;

    return 0;
}

/*
 * initialize a new JVEC. Returns a reference to the heap allocated vec.
 */
JVEC* JVEC_new(void (*item_free_func)(void* item), int (*comp_func)(const void* item1, const void* item2)) {
    JVEC* vec = (JVEC*) calloc(1, sizeof(*vec));
    if (!vec) {
        perror("Failed to allocate new vec");
        return NULL;
    }

    // start off with INITIAL_CAP elements, leave INITIAL_PAD space at front
    void** array = calloc(INITIAL_L + INITIAL_R, sizeof(*array));
    if (!array) {
        perror("Failed to allocate array memory");
        return NULL;
    }

    vec->head = array;
    vec->len = 0;
    vec->l_space = INITIAL_L;
    vec->r_space = INITIAL_R;

    // start address. Leave space at front to account for prepends
    vec->start = array + INITIAL_L;
    vec->free_func = item_free_func;
    vec->comp_func = comp_func;
    return vec;
}


/*
 * append a pointer to a heap allocated variable to the end of the vec
 */
static inline int JVEC_append_INLINE(JVEC* vec, void* data) {
    if (!vec) {
        return -1;
    }
    // grow vec if needed
    if (!vec->r_space) {
        if (JVEC_resize(vec, GROW_RIGHT)) {
            printf("whoops\n");  
        }
    }

    // set next open index to new element
    *(vec->start + vec->len) = data;
    vec->len++;
    vec->r_space--;


    return 0;
}

int JVEC_append(JVEC* vec, void* data) {
    return JVEC_append_INLINE(vec, data);
}

/*
 * prepend a pointer to a heap allocated variable to the start of the vec
 */
static inline int JVEC_prepend_INLINE(JVEC* vec, void* data) {
    if (!vec) {
        return -1;
    }
    if (!vec->l_space) {
        JVEC_resize(vec, GROW_LEFT);
    }
    vec->start--;
    *(vec->start) = data;

    vec->len++;
    vec->l_space--;

    return 0;
}
int JVEC_prepend(JVEC* vec, void* data) {
    return JVEC_prepend_INLINE(vec, data);
}


static inline int JVEC_shift_grow_INLINE(JVEC* vec, size_t idx) {
    // want to shift everything before the new item backwards, or everything
    // after it forward - shift whichever has fewer
    size_t len = vec->len;

    void** old_block;
    void** new_block;
    size_t block_len;

    // fewer entries on left side, shift left
    if (idx < len-idx) { // idx known to be leq to len, subtraction is fine
        if (!vec->l_space) { 
            JVEC_resize(vec, GROW_LEFT); 
        }
        old_block = vec->start;
        new_block = old_block - 1;
        block_len = idx;
        vec->start--;
        vec->l_space--;

    }
    // fewer entries on right side, shift right
    else {
        if (!vec->r_space) { 
            JVEC_resize(vec, GROW_RIGHT); 
        }
        old_block = vec->start + idx;
        new_block = old_block + 1;
        block_len = len - idx;
        vec->r_space--;
    }

    memmove(new_block, old_block, block_len * sizeof(void*));
    return 0;
}

static inline int JVEC_shift_shrink_INLINE(JVEC* vec, size_t idx) {
    // want to shift everything before the index forewards, or everything
    // after it backwards - shift whichever has fewer
    size_t len = vec->len;

    void** old_block;
    void** new_block;
    size_t block_len;

    // fewer entries on left side, shift right
    if (idx < len-idx) { // idx known to be leq to len, subtraction is fine
        old_block = vec->start;
        new_block = old_block + 1;
        block_len = idx;
        // change vals to account for use of pre-allocated pad space
        vec->start++;
        vec->l_space++;

    }

    // fewer entries on right side, left
    else {

        old_block = vec->start + idx + 1;
        new_block = old_block - 1;
        block_len = len - idx - 1;
        vec->r_space++;

    }
    memmove(new_block, old_block, block_len * sizeof(void*));
    return 0;
}

int JVEC_in_after(JVEC* vec, void* data, size_t idx) {
    size_t len;
    
    if (!vec || idx >= (len = vec->len)) {
        return -1;
    }
    // only concerned about exact index being modified 
    idx++;
    if (idx == len) {
        return JVEC_append_INLINE(vec, data);
    }

    JVEC_shift_grow_INLINE(vec, idx);

    vec->start[idx] = data;
    vec->len++;

    return 0;
}

int JVEC_in_before(JVEC* vec, void* data, size_t idx) {
    size_t len;
    if (!vec || idx >= (len = vec->len)) {
        return -1;
    }
    // size_t can't be neg
    if (idx == 0) {
        return JVEC_prepend_INLINE(vec, data);
    }

    // shift any necessary elements
    JVEC_shift_grow_INLINE(vec, idx);

    vec->start[idx] = data;
    vec->len++;

    return 0;
}

static inline void* JVEC_remove_INLINE(JVEC* vec, size_t idx) {
    size_t len;
    if (!vec || idx >= (len = vec->len)) {
        return NULL;
    }
    void* item = vec->start[idx];

    JVEC_shift_shrink_INLINE(vec, idx);
    vec->len--;

    //shrink pad if too large
    if (vec->l_space >= INITIAL_L*2 && vec->l_space >= vec->len*2 ) {
       JVEC_resize(vec, SHRINK_LEFT);
    }
    if (vec->r_space >= INITIAL_R*2 && vec->r_space >= vec->len*2) {
       JVEC_resize(vec, SHRINK_RIGHT);
    }
    return item; 
}

void* JVEC_remove(JVEC* vec, size_t idx) {
    return  JVEC_remove_INLINE(vec, idx);
}

void* JVEC_pop(JVEC* vec) {
    size_t len;
    if ((len = vec->len) == 0) {
        return NULL;
    }
    return JVEC_remove_INLINE(vec, len-1);
}

int JVEC_sort(JVEC* vec) {
    if (!vec->len || !vec->comp_func) {
        return -1;
    }
    qsort(vec->start, vec->len, sizeof(void*), vec->comp_func);
    return 0;
}


void JVEC_free(JVEC** vec_ptr) {
    JVEC* vec = *vec_ptr;
    if (!vec) {
        return;
    }

    if (vec->free_func) {
        for (size_t i = 0; i < vec->len; i++) {
            vec->free_func(vec->start[i]);
        }
    }
    free((*vec_ptr)->head);
    free(*vec_ptr);
}


