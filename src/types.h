#pragma once

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <new>

typedef uint8_t   u8;
typedef int8_t    i8;
typedef uint16_t  u16;
typedef int16_t   i16;
typedef uint32_t  u32;
typedef int32_t   i32;
typedef uint64_t  u64;
typedef int64_t   i64;

typedef uintptr_t usize;
typedef intptr_t  isize;

typedef float     f32;
typedef double    f64;

struct Str {
    char* data = 0;
    u32 len = 0;

    Str(const char* init) {
        len = strlen(init);
        data = (char*)malloc(len);
    }
    Str(const char* init, u32 init_len) {
        len = init_len;
        data = (char*)malloc(len);
        strncpy(data, init, init_len);
    }
    void print() { printf("%.*s", len, data); }
    void print_ln() { printf("%.*s\n", len, data); }

    // use type casting with caution, these may not have a termination character!
    operator char*&() { return data; }
    operator char*() const { return data; }
};

template<typename T>
struct Vec {
    T* data;
    u32 size;
    u32 capacity;

    Vec() : data(nullptr), size(0), capacity(0) {}

    ~Vec() {
        //if (data) free(data);
    }

    void push(T item) {
        if (size >= capacity) {
            capacity = capacity == 0 ? 8 : capacity * 2;
            data = (T*)realloc(data, capacity * sizeof(T));
        }
        data[size++] = item;
    }

    void insert(u32 index, T item) {
        if (index > size) index = size;
        
        if (size >= capacity) {
            capacity = capacity == 0 ? 8 : capacity * 2;
            data = (T*)realloc(data, capacity * sizeof(T));
        }
        
        // Shift elements to the right
        for (u32 i = size; i > index; i--) {
            data[i] = data[i - 1];
        }
        
        data[index] = item;
        size++;
    }

    void replace_at(u32 index, T item) {
        if (index < size) {
            data[index] = item;
        }
    }

    void append(const Vec<T>& other) {
        if (other.size == 0) return;
        
        u32 new_size = size + other.size;
        if (new_size > capacity) {
            capacity = new_size > capacity * 2 ? new_size : capacity * 2;
            data = (T*)realloc(data, capacity * sizeof(T));
        }
        
        memcpy(data + size, other.data, other.size * sizeof(T));
        size = new_size;
    }

    T& operator[](u32 index) {
        return data[index];
    }

    void clear() {
        size = 0;
    }
};

#define XAR_SKIP_SEGS 6

template<typename T, u32 N = 14>
struct Xar {
    u32 len;
    u32 used_segs;
    T* segs[N];

    Xar() : len(0), used_segs(0) {
        for (u32 i = 0; i < N; i++) {
            segs[i] = nullptr;
        }
    }

    ~Xar() {
        for (u32 i = 0; i <= used_segs && i < N; i++) {
            if (segs[i]) free(segs[i]);
        }
    }

    void _idx(u32 linear_idx, u32* seg_idx, u32* seg_offset) {
        u32 cumulative = 0;
        u32 seg_size = 1 << XAR_SKIP_SEGS;
        
        for (u32 i = 0; i < N; i++) {
            if (linear_idx < cumulative + seg_size) {
                *seg_idx = i;
                *seg_offset = linear_idx - cumulative;
                return;
            }
            cumulative += seg_size;
            seg_size <<= 1;
        }
    }

    T* push(T value) {
        u32 seg_idx, seg_offset;
        _idx(len, &seg_idx, &seg_offset);
        
        if (segs[seg_idx] == nullptr) {
            u32 seg_capacity = 1 << (seg_idx + XAR_SKIP_SEGS);
            segs[seg_idx] = (T*)malloc(seg_capacity * sizeof(T));
        }
        
        segs[seg_idx][seg_offset] = value;
        len++;
        if (seg_idx > used_segs) {
            used_segs = seg_idx;
        }
        return &segs[seg_idx][seg_offset];
    }

    T& operator[](u32 index) {
        u32 seg_idx, seg_offset;
        _idx(index, &seg_idx, &seg_offset);
        return segs[seg_idx][seg_offset];
    }
};

template<typename T>
struct SymbolTable {
    struct Entry {
        char* key;
        u32 key_len;
        T value;
        bool occupied;
    };

    Entry* buckets;
    u32 capacity;
    u32 size;

    SymbolTable() : buckets(nullptr), capacity(0), size(0) {}

    ~SymbolTable() {
        if (buckets) {
            for (u32 i = 0; i < capacity; i++) {
                if (buckets[i].occupied && buckets[i].key) {
                    free(buckets[i].key);
                }
            }
            free(buckets);
        }
    }

    u32 hash(const char* str, u32 len) {
        u32 h = 2166136261u;
        for (u32 i = 0; i < len; i++) {
            h ^= (u8)str[i];
            h *= 16777619u;
        }
        return h;
    }

    void init(u32 initial_capacity = 64) {
        capacity = initial_capacity;
        buckets = (Entry*)calloc(capacity, sizeof(Entry));
        size = 0;
    }

    T* insert(const char* key, u32 key_len, T value) {
        if (!buckets) init();
        if (size >= capacity * 3 / 4) resize();

        u32 idx = hash(key, key_len) % capacity;
        while (buckets[idx].occupied) {
            if (buckets[idx].key_len == key_len && 
                strncmp(buckets[idx].key, key, key_len) == 0) {
                buckets[idx].value = value;
                return &buckets[idx].value;
            }
            idx = (idx + 1) % capacity;
        }

        buckets[idx].key = (char*)malloc(key_len);
        memcpy(buckets[idx].key, key, key_len);
        buckets[idx].key_len = key_len;
        buckets[idx].value = value;
        buckets[idx].occupied = true;
        size++;
        return &buckets[idx].value;
    }

    T* find(const char* key, u32 key_len) {
        if (!buckets) return nullptr;

        u32 idx = hash(key, key_len) % capacity;
        u32 start = idx;
        while (buckets[idx].occupied) {
            if (buckets[idx].key_len == key_len && 
                strncmp(buckets[idx].key, key, key_len) == 0) {
                return &buckets[idx].value;
            }
            idx = (idx + 1) % capacity;
            if (idx == start) break;
        }
        return nullptr;
    }

    void resize() {
        u32 old_capacity = capacity;
        Entry* old_buckets = buckets;
        
        capacity *= 2;
        buckets = (Entry*)calloc(capacity, sizeof(Entry));
        size = 0;

        for (u32 i = 0; i < old_capacity; i++) {
            if (old_buckets[i].occupied) {
                insert(old_buckets[i].key, old_buckets[i].key_len, old_buckets[i].value);
                free(old_buckets[i].key);
            }
        }
        free(old_buckets);
    }
};

struct Interner {
    struct InternedString {
        char* data;
        u32 len;
    };

    Vec<InternedString> strings;
    SymbolTable<u32> map;

    Interner() {
        map.init();
    }

    // Returns index of the interned string
    u32 intern(const char* str, u32 len) {
        u32* existing = map.find(str, len);
        if (existing) {
            return *existing;
        }

        // Add new string with null terminator
        InternedString interned;
        interned.data = (char*)malloc(len + 1);
        memcpy(interned.data, str, len);
        interned.data[len] = '\0';
        interned.len = len;

        u32 index = strings.size;
        strings.push(interned);
        map.insert(str, len, index);
        
        return index;
    }

    // Get string by index
    const char* get(u32 index) {
        if (index < strings.size) {
            return strings[index].data;
        }
        return nullptr;
    }

    // Compare two strings by their interned indices
    bool equal(u32 a, u32 b) {
        return a == b;
    }
};