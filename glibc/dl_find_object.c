/*
 * Clanked.
 * glibc-compatible _dl_find_object() built on Bionic's dl_iterate_phdr().
 *
 * The caller is a glibc binary and passes a struct dl_find_object using the
 * glibc ABI, so this file defines that structure locally instead of using
 * Bionic's headers (Bionic does not provide either the type or the function).
 */

#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif

#include <elf.h>
#include <link.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "bionic.h"

#ifndef PT_GNU_EH_FRAME
#define PT_GNU_EH_FRAME (PT_LOOS + 0x474e550)
#endif

#if !defined(DLFO_STRUCT_HAS_EH_DBASE)
# if defined(__i386__)
#  define DLFO_STRUCT_HAS_EH_DBASE 1
# else
#  define DLFO_STRUCT_HAS_EH_DBASE 0
# endif
#endif

#if !defined(DLFO_STRUCT_HAS_EH_COUNT)
# if defined(__arm__)
#  define DLFO_STRUCT_HAS_EH_COUNT 1
#  define DLFO_EH_SEGMENT_TYPE PT_ARM_EXIDX
# else
#  define DLFO_STRUCT_HAS_EH_COUNT 0
#  define DLFO_EH_SEGMENT_TYPE PT_GNU_EH_FRAME
# endif
#endif

#if defined(__BIONIC__)
/* glibc 2.35 layout (the fields added later reuse the reserved area). */
struct dl_find_object {
    unsigned long long dlfo_flags;
    void *dlfo_map_start;
    void *dlfo_map_end;
    struct link_map *dlfo_link_map;
    void *dlfo_eh_frame;
#if DLFO_STRUCT_HAS_EH_DBASE
    void *dlfo_eh_dbase;
# if !defined(__LP64__)
    unsigned int __dlfo_eh_dbase_pad;
# endif
#endif
#if DLFO_STRUCT_HAS_EH_COUNT
    int dlfo_eh_count;
    unsigned int __dlfo_eh_count_pad;
#endif
    unsigned long long __dlfo_reserved[7];
};
#endif

struct dlfo_generation {
    unsigned long long adds;
    unsigned long long subs;
    int available;
};

struct dlfo_lookup_result {
    uintptr_t address;
    int found;
    uintptr_t segment_start;
    uintptr_t segment_end;
    uintptr_t map_start;
    uintptr_t map_end;
    void *eh_frame;
    void *eh_dbase;
    int eh_count;
    int generation_checked;
    int generation_available;
    unsigned long long adds;
    unsigned long long subs;
};

struct dlfo_cache_entry {
    int valid;
    unsigned long long adds;
    unsigned long long subs;
    uintptr_t start;
    uintptr_t end;
    struct dlfo_lookup_result result;
};

/*
 * Bionic's dl_iterate_phdr() is the public way to inspect loaded objects.
 * Looking up every address by walking the whole list would be slower than
 * glibc's _dl_find_object, so each thread keeps the last matching range.  It
 * is only reused when the loader generation (dlpi_adds/dlpi_subs) is still the
 * same, which makes dlopen/dlclose invalidate it naturally.
 *
 * A pthread key is used instead of _Thread_local because TLS in dynamically
 * loaded libraries is not reliable on every Android API level supported here.
 */
static pthread_once_t dlfo_cache_once = PTHREAD_ONCE_INIT;
static pthread_key_t dlfo_cache_key;
static int dlfo_cache_key_ready;

static void
dlfo_cache_destroy(void *value) {
    free(value);
}

static void
dlfo_cache_key_init(void) {
    dlfo_cache_key_ready =
            pthread_key_create(&dlfo_cache_key, dlfo_cache_destroy) == 0;
}

static struct dlfo_cache_entry *
dlfo_cache_get(void) {
    struct dlfo_cache_entry *cache;

    pthread_once(&dlfo_cache_once, dlfo_cache_key_init);
    if (!dlfo_cache_key_ready) {
        return NULL;
    }

    cache = pthread_getspecific(dlfo_cache_key);
    if (cache == NULL) {
        cache = calloc(1, sizeof(*cache));
        if (cache != NULL && pthread_setspecific(dlfo_cache_key, cache) != 0) {
            free(cache);
            cache = NULL;
        }
    }
    return cache;
}

static int
dlfo_capture_generation(struct dlfo_lookup_result *result, size_t size,
                        const struct dl_phdr_info *info) {
    if (result->generation_checked) {
        return 0;
    }
    result->generation_checked = 1;
    if (size >= offsetof(struct dl_phdr_info, dlpi_subs)
                + sizeof(info->dlpi_subs)) {
        result->generation_available = 1;
        result->adds = info->dlpi_adds;
        result->subs = info->dlpi_subs;
    }
    return 1;
}

#if DLFO_STRUCT_HAS_EH_DBASE
static void *
dlfo_find_dbase(const struct dl_phdr_info *info) {
    uintptr_t base = (uintptr_t)info->dlpi_addr;
    ElfW(Half) i;

    for (i = 0; i < info->dlpi_phnum; ++i) {
        const ElfW(Phdr) *ph = &info->dlpi_phdr[i];
        const ElfW(Dyn) *dyn;

        if (ph->p_type != PT_DYNAMIC) {
            continue;
        }
        dyn = (const ElfW(Dyn) *)(base + (uintptr_t)ph->p_vaddr);
        for (; dyn->d_tag != DT_NULL; ++dyn) {
            if (dyn->d_tag == DT_PLTGOT) {
                uintptr_t got = (uintptr_t)dyn->d_un.d_ptr;
                /* Some loaders pre-relocate the dynamic section, some do not. */
                if (got < base) {
                    got += base;
                }
                return (void *)got;
            }
        }
        break;
    }
    return NULL;
}
#endif

static int
dlfo_lookup_callback(struct dl_phdr_info *info, size_t size, void *data) {
    struct dlfo_lookup_result *result = data;
    uintptr_t base = (uintptr_t)info->dlpi_addr;
    uintptr_t map_start = UINTPTR_MAX;
    uintptr_t map_end = 0;
    ElfW(Half) i;
    int contains = 0;

    dlfo_capture_generation(result, size, info);

    if (info->dlpi_phdr == NULL || info->dlpi_phnum == 0) {
        return 0;
    }

    for (i = 0; i < info->dlpi_phnum; ++i) {
        const ElfW(Phdr) *ph = &info->dlpi_phdr[i];

        if (ph->p_type != PT_LOAD) {
            continue;
        }

        uintptr_t start = base + (uintptr_t)ph->p_vaddr;
        uintptr_t end = start + (uintptr_t)ph->p_memsz;

        if (start < map_start) {
            map_start = start;
        }
        if (end > map_end) {
            map_end = end;
        }
        if (result->address >= start && result->address < end) {
            contains = 1;
            result->segment_start = start;
            result->segment_end = end;
        }
    }

    if (!contains) {
        return 0;
    }

    result->found = 1;
    result->map_start = map_start;
    result->map_end = map_end;
    result->eh_frame = NULL;
    result->eh_dbase = NULL;
    result->eh_count = 0;

    for (i = 0; i < info->dlpi_phnum; ++i) {
        const ElfW(Phdr) *ph = &info->dlpi_phdr[i];

        if (ph->p_type == DLFO_EH_SEGMENT_TYPE) {
            result->eh_frame = (void *)(base + (uintptr_t)ph->p_vaddr);
#if DLFO_STRUCT_HAS_EH_COUNT
            result->eh_count = (int)(ph->p_memsz / 8);
#endif
            break;
        }
    }

#if DLFO_STRUCT_HAS_EH_DBASE
    result->eh_dbase = dlfo_find_dbase(info);
#endif

    return 1;
}

static void
dlfo_fill_external(struct dl_find_object *external,
                   const struct dlfo_lookup_result *result) {
    memset(external, 0, sizeof(*external));
    external->dlfo_flags = 0;
    external->dlfo_map_start = (void *)result->map_start;
    external->dlfo_map_end = (void *)result->map_end;
    /*
     * Bionic does not expose glibc's struct link_map.  The unwinder (the main
     * consumer of _dl_find_object) does not use this field.
     */
    external->dlfo_link_map = NULL;
    external->dlfo_eh_frame = result->eh_frame;
#if DLFO_STRUCT_HAS_EH_DBASE
    external->dlfo_eh_dbase = result->eh_dbase;
#endif
#if DLFO_STRUCT_HAS_EH_COUNT
    external->dlfo_eh_count = result->eh_count;
#endif
}

static int
dlfo_generation_callback(struct dl_phdr_info *info, size_t size, void *data) {
    struct dlfo_generation *generation = data;

    if (size >= offsetof(struct dl_phdr_info, dlpi_subs)
                + sizeof(info->dlpi_subs)) {
        generation->available = 1;
        generation->adds = info->dlpi_adds;
        generation->subs = info->dlpi_subs;
    }
    return 1;
}

SHIM_PUBLIC int
_dl_find_object(void *address, struct dl_find_object *result) {
    uintptr_t target = (uintptr_t)address;
    struct dlfo_cache_entry *cache;

    if (result == NULL) {
        return -1;
    }

    cache = dlfo_cache_get();

    if (cache != NULL && cache->valid) {
        struct dlfo_generation generation = {0};

        dl_iterate_phdr(dlfo_generation_callback, &generation);
        if (generation.available
            && generation.adds == cache->adds
            && generation.subs == cache->subs
            && target >= cache->start
            && target < cache->end) {
            dlfo_fill_external(result, &cache->result);
            return 0;
        }
    }

    struct dlfo_lookup_result lookup = {0};
    lookup.address = target;
    dl_iterate_phdr(dlfo_lookup_callback, &lookup);

    if (!lookup.found) {
        if (cache != NULL) {
            cache->valid = 0;
        }
        return -1;
    }

    if (cache != NULL && lookup.generation_available) {
        cache->valid = 1;
        cache->adds = lookup.adds;
        cache->subs = lookup.subs;
        cache->start = lookup.segment_start;
        cache->end = lookup.segment_end;
        cache->result = lookup;
    } else if (cache != NULL) {
        /* Without generation counters a cached range could become stale. */
        cache->valid = 0;
    }

    dlfo_fill_external(result, &lookup);
    return 0;
}
