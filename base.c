#include "base.h"

C_LINKAGE_BEGIN

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <stdarg.h>



////////////////////////////////////////////////////////////////////////////////
// Section: Memory abstraction

static void *memory_base_malloc_reserve(void *ctx, size_t size, size_t alignment)
{
    (void)ctx;

    ASSERT(alignment > 0 && alignment <= 256);
    ASSERT((alignment & (alignment - 1)) == 0 && "alignment must be a power of 2");

    if (size == 0 || size > (SIZE_MAX - alignment))
        return NULL;

    void *p = malloc(size + alignment);
    if (!p)
        return NULL;

    void *p_aligned = ADDR_ALIGN(p, alignment);
    if (p == p_aligned) {
        p_aligned = (U8*)p_aligned + alignment;
    }
    ASSERT(INT_FROM_PTR(p_aligned) > INT_FROM_PTR(p));

    ptrdiff_t alignment_offset = INT_FROM_PTR(p_aligned) - INT_FROM_PTR(p);
    ASSERT(alignment_offset >= 1 && alignment_offset <= 256);

    ((U8*)p_aligned)[-1] = (U8)(alignment_offset - 1);

    return p_aligned;
}

static MemoryBaseResult memory_base_malloc_commit(void *ctx, void *ptr, size_t size)
{
    (void)ctx;
    (void)ptr;
    (void)size;
    return MEMORY_BASE_OK;
}

static MemoryBaseResult memory_base_malloc_release(void *ctx, void *ptr, size_t size)
{
    (void)ctx;
    (void)size;
    if (!ptr || size == 0)
        return MEMORY_BASE_ERR;
    U8 *p = DECLTYPE_CAST(p) ptr;
    free(p - (p[-1] + 1));
    return MEMORY_BASE_OK;
}

MemoryBase memory_base_from_malloc(void)
{
    MemoryBase memory;
    memset(&memory, 0, sizeof(memory));
    memory.mem_reserve = memory_base_malloc_reserve;
    memory.mem_commit = memory_base_malloc_commit;
    memory.mem_release = memory_base_malloc_release;
    return memory;
}

static void *allocator_malloc_alloc(void *ctx, size_t size, size_t alignment)
{
    (void)ctx;
    return memory_base_malloc_reserve(NULL, size, alignment);
}


static void allocator_malloc_free(void *ctx, void *ptr, size_t size)
{
    (void)ctx;
    (void)size;

    (void)memory_base_malloc_release(ctx, ptr, size);
}

static void *allocator_malloc_realloc(void *ctx, void *oldptr, size_t oldsize, size_t newsize, size_t alignment)
{
    void *newptr = allocator_malloc_alloc(ctx, newsize, alignment);
    if (!newptr)
        return NULL;
    memcpy(newptr, oldptr, MIN(oldsize, newsize));
    allocator_malloc_free(ctx, oldptr, oldsize);
    return newptr;
}

Allocator allocator_from_malloc(void)
{
    Allocator allocator;
    memset(&allocator, 0, sizeof(allocator));
    allocator.alloc = allocator_malloc_alloc;
    allocator.free = allocator_malloc_free;
    allocator.realloc = allocator_malloc_realloc;
    return allocator;
}



////////////////////////////////////////////////////////////////////////////////
// Section: Arena memory allocator implementation

struct Arena {
    Arena *current, *prev;

    MemoryBase memory;
    ArenaFlag flags;
    size_t reserve, commit;

    // State of the arena
    size_t pos, pos_base, reserved, commited;
};

#define ARENA_SIZE_ALIGNMENT    KB(4)
#define ARENA_INITIAL_POS       128
#define ARENA_ALIGNMENT         128

STATIC_ASSERT((sizeof(Arena) <= ARENA_INITIAL_POS), validate_arena_header_size);

Arena *arena_new(MemoryBase memory, size_t reserve, size_t commit, ArenaFlag flags)
{
    ASSERT(commit > 0);
    ASSERT(reserve >= commit);

    // Align both `reserve` and `commit` parameters by a power of 2 constant value.
    // This approach will simplify the logic for commiting memory pages and is less
    // error prone. As a result, the `commit` paramenter is divisible by `reserve`.
    // So we can divied the arena's buffer to blocks with `commit` size each.
    reserve = ALIGN_UP(reserve, ARENA_SIZE_ALIGNMENT);
    commit = ALIGN_UP(commit, ARENA_SIZE_ALIGNMENT);

    Arena *a = DECLTYPE_CAST(a) MEMORY_BASE_RESERVE(memory, reserve, ARENA_ALIGNMENT);
    if (!a)
        return NULL;

    if (!MEMORY_BASE_COMMIT(memory, a, commit)) {
        MEMORY_BASE_RELEASE(memory, a, reserve);
        return NULL;
    }

    a->memory = memory;
    a->flags = flags;
    a->reserve = reserve;
    a->reserved = reserve;
    a->commit = commit;
    a->commited = commit;
    a->pos_base = 0;
    a->pos = ARENA_INITIAL_POS;
    a->prev = NULL;
    a->current = a;

    return a;
}

Arena *arena_new_default(MemoryBase memory)
{
    return arena_new(memory, ARENA_DEFAULT_RESERVE, ARENA_DEFAULT_COMMIT, ARENA_FLAG_NONE);
}

void *arena_alloc_aligned(Arena *arena, size_t size, size_t alignment)
{
    ASSERT(alignment > 0);
    ASSERT("alignment must be a power of 2" && (alignment & (alignment - 1)) == 0);

    if (size == 0 || size > (arena->reserved - ARENA_INITIAL_POS))
        return NULL;

    Arena *current = arena->current;
    size_t pos_pre = ALIGN_UP(current->pos, alignment);
    size_t pos_past = pos_pre + size;

    if (pos_past > current->reserved) {
        if (current->flags & ARENA_FLAG_FIXED)
            return NULL;

        Arena *new_arena = DECLTYPE_CAST(new_arena) arena_new(current->memory, current->reserve, current->commit, current->flags);
        if (!new_arena)
            return NULL;

        new_arena->pos_base = current->pos_base + current->reserved;
        new_arena->prev = current;
        arena->current = new_arena;

        // Reinitialize allocation info
        current = new_arena;
        pos_pre = ALIGN_UP(current->pos, alignment);
        pos_past = pos_pre + size;
    }

    // Commit new pages as needed
    if (pos_past > current->commited) {
        size_t old_commited = current->commited;
        size_t new_commited = old_commited;
        while (new_commited < pos_past) {
            new_commited += current->commit;
        }
        MEMORY_BASE_COMMIT(current->memory, (U8*)current + old_commited, new_commited - old_commited);
        current->commited = new_commited;
    }

    current->pos = pos_past;
    return ((U8*)current + pos_pre);
}

size_t arena_pos(const Arena *arena)
{
    Arena *current = arena->current;
    return (current->pos_base + current->pos);
}

int arena_is_empty(const Arena *arena)
{
    return arena_pos(arena) == ARENA_INITIAL_POS;
}

void arena_pop_to(Arena *arena, size_t pos)
{
    size_t new_pos;
    Arena *current = arena->current, *prev;

    pos = (pos > ARENA_INITIAL_POS) ? pos : ARENA_INITIAL_POS;
    while (current->pos_base >= pos) {
        prev = current->prev;
        MEMORY_BASE_RELEASE(current->memory, current, current->reserved);
        current = prev;
    }

    arena->current = current;
    new_pos = pos - current->pos_base;
    ASSERT(new_pos <= current->pos);
    current->pos = new_pos;
}

void arena_pop(Arena *arena, size_t offset)
{
    size_t curr_pos = arena_pos(arena);
    if (offset <= curr_pos)
        arena_pop_to(arena, curr_pos - offset);
}

void arena_reset(Arena *arena)
{
    arena_pop_to(arena, 0);
}

void arena_destroy(Arena *arena)
{
    Arena *current, *prev;
    current = arena->current;
    while (current) {
        prev = current->prev;
        MEMORY_BASE_RELEASE(current->memory, current, current->reserved);
        current = prev;
    }
}


ArenaFrame arena_frame_begin(Arena *arena)
{
    return (ArenaFrame) {
        arena, arena_pos(arena)
    };
}

void arena_frame_end(ArenaFrame frame)
{
    arena_pop_to(frame.arena, frame.pos);
}


char *arena_strndup(Arena *arena, const char *s, size_t size)
{
    char *buf = (char*)arena_alloc(arena, size + 1);
    if (!buf)
        return NULL;
    memcpy(buf, s, size);
    buf[size] = 0;
    return buf;
}

char *arena_strdup(Arena *arena, const char *s)
{
    return arena_strndup(arena, s, strlen(s));
}


struct ArenaFreelistNode {
    ArenaFreelistNode *next;
};

void arena_freelist_init(ArenaFreelist *list, Arena *arena, size_t size)
{
    if (size < sizeof(ArenaFreelistNode))
        size = sizeof(ArenaFreelistNode);
    list->arena = arena;
    list->list = NULL;
    list->size = size;
}

void *arena_freelist_get(ArenaFreelist *list)
{
    ArenaFreelistNode *c;
    if (!list->list)
        return arena_alloc(list->arena, list->size);
    c = list->list;
    list->list = c->next;
    return c;
}

void arena_freelist_put(ArenaFreelist *list, void *v)
{
    ArenaFreelistNode *c = (ArenaFreelistNode*)v;
    c->next = list->list;
    list->list = c;
}


static void *allocator_arena_alloc(void *ctx, size_t size, size_t alignment)
{
    Arena *arena = (Arena*)ctx;
    return arena_alloc_aligned(arena, size, alignment);
}

static void allocator_arena_free(void *ctx, void *ptr, size_t size)
{
    (void)ctx;
    (void)ptr;
    (void)size;
}

static void *allocator_arena_realloc(void *ctx, void *oldptr, size_t oldsize, size_t newsize, size_t alignment)
{
    void *newptr = allocator_arena_alloc(ctx, newsize, alignment);
    if (!newptr)
        return NULL;
    memcpy(newptr, oldptr, MIN(oldsize, newsize));
    return newptr;
}

Allocator allocator_from_arena(Arena *arena)
{
    Allocator allocator;
    memset(&allocator, 0, sizeof(allocator));
    allocator.alloc = allocator_arena_alloc;
    allocator.free = allocator_arena_free;
    allocator.realloc = allocator_arena_realloc;
    allocator.ctx = arena;
    return allocator;
}



////////////////////////////////////////////////////////////////////////////////
// Section: Memory/String view
// Desc: Memory view is an immutable pointer to a region of memory

char *string_view_to_cstr(Allocator allocator, StringView sv)
{
    char *cstr = DECLTYPE_CAST(cstr) ALLOCATOR_ALLOC(allocator, sv.len + 1);
    if (!cstr)
        return NULL;
    strncpy(cstr, (char*)sv.data, sv.len);
    cstr[sv.len] = 0;
    return cstr;
}



////////////////////////////////////////////////////////////////////////////////
// Section: String builder

static int string_builder_grow_if_needed(StringBuilder *sb, size_t requested_size)
{
    if ((sb->capacity - sb->len) < requested_size) {
        size_t new_capacity = sb->capacity;
        size_t old_capacity = sb->capacity;
        void *old_buffer = sb->data;

        while (new_capacity < (sb->len + requested_size)) {
            // NOTE: Do I need an explicit overflow check?
            new_capacity *= 2;
        }

        void *new_buffer = ALLOCATOR_REALLOC(sb->allocator, old_buffer, old_capacity, new_capacity);
        if (!new_buffer)
            return 1;

        sb->data = DECLTYPE_CAST(sb->data) new_buffer;
        sb->capacity = new_capacity;
    }
    return 0;
}

void string_builder_init(StringBuilder *sb, Allocator allocator, size_t capacity)
{
    memset(sb, 0, sizeof(*sb));
    sb->allocator = allocator;
    sb->capacity = (capacity > 0) ? capacity : 64;
    sb->len = 0;
    sb->data = DECLTYPE_CAST(sb->data) ALLOCATOR_ALLOC(sb->allocator, sb->capacity);
}

char *string_builder_to_cstr_nocopy(StringBuilder *sb)
{
    if (sb->data[sb->len] == '\0') {
        return sb->data;
    }
    if (string_builder_append(sb, "", 1) != 1)
        return NULL;
    return sb->data;
}

char *string_builder_to_cstr_copy(StringBuilder *sb, Allocator allocator)
{
    size_t buf_len = sb->len + 1;
    char *buf = DECLTYPE_CAST(buf) ALLOCATOR_ALLOC(allocator, buf_len);
    if (!buf)
        return NULL;
    memcpy(buf, sb->data, sb->len);
    buf[buf_len] = '\0';
    return buf;
}

size_t string_builder_append(StringBuilder *sb, const char *str, size_t size)
{
    if (string_builder_grow_if_needed(sb, size)) {
        return 0;
    }
    memcpy(&(sb->data[sb->len]), str, size);
    sb->len += size;
    return size;
}

size_t string_builder_appends(StringBuilder *sb, const char *str)
{
    return string_builder_append(sb, str, strlen(str));
}

size_t string_builder_appendf(StringBuilder *sb, const char *fmt, ...)
{
    va_list ap;
    int required_size, printed;

    va_start(ap, fmt);
    required_size = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (required_size < 0)
        return 0;

    if (string_builder_grow_if_needed(sb, required_size + 1)) {
        return 0;
    }

    va_start(ap, fmt);
    printed = vsnprintf(&(sb->data[sb->len]), required_size + 1, fmt, ap);
    va_end(ap);
    if (printed < 0)
        return 0;
    sb->len += printed;

    return (size_t)printed;
}



C_LINKAGE_END
