
#include <JHASHMAP.h>
#include <assert.h>
#include <stdint.h>

int resize_table(JHASHMAP* map, int action);
bool find_idx(JHASHMAP* map, void* key, size_t* found_index);
bool find_empty(JHASHMAP* map, void* key, size_t* found_index, size_t* hash_ret);

JHASHMAP* JHASHMAP_new(size_t (*hash_func) (void* key), int (*key_compare_func) (const void* key1, const void* key2), void (*key_free_func) (void* key)) {
    // Allocate a new hashmap
    JHASHMAP* new_map = (JHASHMAP*) calloc(1, sizeof(*new_map));
    if (!new_map) {
        perror("error allocating new hashmap");
        return NULL;
    }

    // allocate the hashmap's vector
    JHASHMAP_ENTRY* new_vector = (JHASHMAP_ENTRY*) calloc(INITIAL_CAPACITY, sizeof(*new_vector));

    if (!new_vector) {
        perror("error allocating hashmap's vector");
        free(new_map);
        return NULL;
    }

    new_map->vector = new_vector;
    new_map->hash_func = hash_func;
    new_map->key_compare_func = key_compare_func;
    new_map->key_free_func = key_free_func;
    new_map->capacity = INITIAL_CAPACITY;

    return new_map;
}


/*
 * Adds specified value to the hashmap using the specified key. If a value with an
 * identical key is already in the map, it is replaced.
 */
int JHASHMAP_add(JHASHMAP* map, void* key, void* value) {
    if (!map || !key) {
        return -1;
    }

    size_t index;
    JHASHMAP_ENTRY* entry;

    /* get index from key */
    size_t hash = 0;
    retry:
    if (!find_empty(map, key, &index, &hash)) {
        resize_table(map, true);
        goto retry; //sorry big E.W.
    }
    entry = map->vector+index;

    /* Add value with corresponding key to map */
    entry = map->vector+index;
    entry->key = key;
    entry->value = value;
    entry->hash = hash;
    // only increment num of elements if this isn't replacing a pre-existing element
    if (entry->state != IN_USE) {

        if (entry->state == TOMB) {
            map->tombstones--;
        }

        map->occupied++;
        entry->state = IN_USE;
    }

    // resize .75 load factor
    if (map->occupied > map->capacity * 0.75) {
        resize_table(map, GROW);
    }
    return 0;
}

void* JHASHMAP_remove(JHASHMAP* map, void* key) {
    if (!map || !key) {
        return NULL;
    }
    size_t index;
    JHASHMAP_ENTRY* entry;

    // Key isn't in map
    if (!find_idx(map, key, &index)) { return NULL; }

    entry = map->vector + index;

    entry->state = TOMB;
    map->tombstones++;
    map->occupied--;

    void* ret = entry->value;

    // free key if function passed when map created
    if (map->key_free_func) {
        map->key_free_func(entry->key);
    }

   
    // resize at .25 load factor
    if (map->capacity > INITIAL_CAPACITY && map->occupied < map->capacity / 4) {
        resize_table(map, SHRINK);
    }

    // reshash if there is a significant number of deleted entries
    else if (map->tombstones > map->occupied) {
        resize_table(map, NONE);
    }

    return ret;
}

void* JHASHMAP_get(JHASHMAP* map, void* key) {
    if (!map || !key) {
        return NULL;
    }

    /* Get the index from the supplied key*/
    size_t index;
    if (!find_idx(map, key ,&index)) {
        // key not in map
        return NULL;
    }
    JHASHMAP_ENTRY* entry = map->vector+index;

    //assert(map->key_compare_func(entry->key, key) == 0);

    return entry->value;
}


bool JHASHMAP_has(JHASHMAP* map, void* key) {
    if (!map || !key) {
        return false;
    }
    size_t dummy;
    return find_idx(map, key, &dummy);
}

void JHASHMAP_free(JHASHMAP** map_ptr) {
    JHASHMAP* map = *map_ptr;
    if (!map) {
        return;
    }
    
    // free all keys
    if (map->key_free_func) {
        for (size_t i = 0; i < map->capacity; i++) {
            if (map->vector[i].state == IN_USE) {
                map->key_free_func(map->vector[i].key);
            }
        }
    }

    free((*map_ptr)->vector);
    free(*map_ptr);
}



/******* PRIV HELPER FUNCTIONS *********/

/*
 Search for the exact key. Uses linear probing
 */
bool find_idx(JHASHMAP* map, void* key, size_t* found_index) {
    JHASHMAP_ENTRY* entry;
  
    size_t hash = map->hash_func(key);
    size_t mask = (map->capacity-1); // assume power of 2 size
    size_t initial_index = hash & mask;

    size_t cap = map->capacity;
    for(size_t i = 0; i < cap; i++) {

        size_t new_idx = (initial_index + i) & mask;
        entry = map->vector+new_idx;
        uint8_t state = entry->state;

        if (state == EMPTY) { return false; }
        
        bool match = false;
        if (state == IN_USE && entry->hash == hash) {
            // only compare keys if hashes match
            match = map->key_compare_func(key, entry->key) == 0;
        }

        if (match) {
            *found_index = new_idx;
            return true;
        }
    }
    return false;
}
/*
 Search for either an empty space or the exact key. Uses linear probing.
 */
bool find_empty(JHASHMAP* map, void* key, size_t* found_index, size_t* hash_ret) {
  
    size_t hash = map->hash_func(key);
    *hash_ret = hash;
    size_t mask = (map->capacity-1); // assume power of 2 size
    size_t initial_index = hash & mask;

    size_t first_tomb = SIZE_MAX;

    size_t cap = map->capacity;
    for(size_t i = 0; i < cap; i++) {

        size_t new_idx = (initial_index + i) & mask;

        JHASHMAP_ENTRY* entry = map->vector+new_idx;
        uint8_t state = entry->state;

        if (state == IN_USE && entry->hash == hash) {
            // only compare keys if hashes are same
            if (map->key_compare_func(key, entry->key) == 0) {
                *found_index = new_idx;
                return true;
           }
        }

        if (state == TOMB && first_tomb == SIZE_MAX) {
            first_tomb = new_idx;
            continue;
        }

        // found empty index. If tombstone remembered, use that instead
        if (state == EMPTY) {
            *found_index = (first_tomb == SIZE_MAX)
            ? new_idx
            : first_tomb;
            return true; 
        }

    }

    // if tombstone found, use that. If not, no space
    if (first_tomb == SIZE_MAX) { return false; }
    *found_index = first_tomb;
    return true;
}


/* Resizes or shrinks internal vector by a factor of two */
int resize_table(JHASHMAP* map, int action) {
    size_t i, old_capacity, new_capacity;
    JHASHMAP_ENTRY* old_vector;
    
    old_capacity = map->capacity;
    if (action == GROW) {
        new_capacity = old_capacity * 2;
         // check for overflow
         if (new_capacity / 2 != old_capacity) {
            return -1;
        }
    }
    else if (action == SHRINK) {
        new_capacity = old_capacity / 2;
    }
    else {
        new_capacity = old_capacity;
    }

    old_vector = map->vector;

    JHASHMAP_ENTRY* new_vector = (JHASHMAP_ENTRY*) calloc(new_capacity, sizeof(JHASHMAP_ENTRY));
    if (!new_vector) {
        perror("could not allocate resized hashmap:");
        return 1;
    }

    map->capacity = new_capacity;
    map->occupied = 0;
    map->tombstones = 0;
    map->vector = new_vector;

    /* Rehash all vector elements from the original table into the new one*/
    for(i = 0; i < old_capacity; i++) {
        if (old_vector[i].state == IN_USE) {
            void* old_key = old_vector[i].key;
            void* old_value = old_vector[i].value;

            JHASHMAP_add(map, old_key, old_value);
        }
    }

    /* get rid of old vector*/
    free(old_vector);
    old_vector = NULL;
    
    return 0;
}


/***************************************/