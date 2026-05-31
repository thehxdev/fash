#include "base.h"

C_LINKAGE_BEGIN

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <stdarg.h>



////////////////////////////////////////////////////////////////////////////////
// Section: Arena memory allocator implementation

#define MEMORY_BLOCK_SIZE       256
#define MEMORY_BLOCK_ALIGNMENT  256

FUNCTION void *memory_base_malloc_reserve(void *ctx, size_t size, size_t alignment)
{
    (void)ctx;

    ASSERT((alignment <= 256) && "alignment must be less than or equal to 256");
    ASSERT((alignment & (alignment - 1)) == 0 && "alignment must be a power of 2");

    void *p = malloc(size + alignment);
    void *p_aligned = ADDR_ALIGN(p, alignment);
    if (p == p_aligned) {
        p_aligned = (U8*)p_aligned + alignment;
    }
    ASSERT(INT_FROM_PTR(p_aligned) > INT_FROM_PTR(p));

    ptrdiff_t alignment_offset = INT_FROM_PTR(p_aligned) - INT_FROM_PTR(p);
    ((U8*)p_aligned)[-1] = alignment_offset & 0xFF;

    return p_aligned;
}

FUNCTION MemoryBaseResult memory_base_malloc_commit(void *ctx, void *ptr, size_t size)
{
    (void)ctx;
    (void)ptr;
    (void)size;
    return MEMORY_BASE_OK;
}

FUNCTION MemoryBaseResult memory_base_malloc_release(void *ctx, void *ptr, size_t size)
{
    (void)ctx;
    (void)size;
    U8 *p = DECLTYPE_CAST(p) ptr;
    free(p - p[-1]);
    return MEMORY_BASE_OK;
}

MemoryBase memory_base_malloc(void)
{
    MemoryBase memory;
    memset(&memory, 0, sizeof(memory));
    memory.mem_reserve = memory_base_malloc_reserve;
    memory.mem_commit = memory_base_malloc_commit;
    memory.mem_release = memory_base_malloc_release;
    return memory;
}


FUNCTION void allocator_malloc_free(void *ctx, void *ptr, size_t size)
{
    (void)ctx; (void)size;
    free(ptr);
}

Allocator malloc_to_allocator(void)
{
    Allocator allocator;
    memset(&allocator, 0, sizeof(allocator));
    allocator.alloc = memory_base_malloc_reserve;
    allocator.free = allocator_malloc_free;
    return allocator;
}



////////////////////////////////////////////////////////////////////////////////
// Section: Arena memory allocator implementation

struct Arena {
    Arena *current, *prev;

    // Arena initialization
    MemoryBase memory;
    ArenaFlag flags;
    size_t reserve, commit;

    // State of the arena
    size_t pos, pos_base, reserved, commited;
};

#define ARENA_SIZE_ALIGNEMENT   KB(4)
#define ARENA_INITIAL_POS       256
#define ARENA_ALIGNMENT         256

STATIC_ASSERT((sizeof(Arena) <= ARENA_INITIAL_POS), validate_arena_header_size);

Arena *arena_new(MemoryBase memory, size_t reserve, size_t commit, ArenaFlag flags)
{
    reserve = ALIGN_UP(reserve, ARENA_SIZE_ALIGNEMENT);
    commit = ALIGN_UP(commit, ARENA_SIZE_ALIGNEMENT);

    Arena *a = DECLTYPE_CAST(a) MEMORY_BASE_RESERVE(&memory, reserve, ARENA_ALIGNMENT);
    if (!a)
        return NULL;

    if (!MEMORY_BASE_COMMIT(&memory, a, commit)) {
        MEMORY_BASE_RELEASE(&memory, a, reserve);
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
    Arena *current, *new_arena;
    size_t pos_pre, pos_past, must_commit;

    ASSERT("alignment must be a power of 2" && (alignment & (alignment - 1)) == 0);

    // If size is zero or is bigger than the arena's capacity, return NULL
    if (size == 0 || size > (arena->reserved - ARENA_INITIAL_POS))
        return NULL;

    current = arena->current;
    pos_pre = ALIGN_UP(current->pos, alignment);
    pos_past = pos_pre + size;

    if (pos_past > current->reserved) {
        if (current->flags & ARENA_FLAG_FIXED)
            return NULL;

        new_arena = DECLTYPE_CAST(new_arena) arena_new(current->memory, current->reserve, current->commit, current->flags);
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
        // Since `reserve` and `commit` fields are already aligned by operating
        // system's page size, the `commit` field is divisible by `reserve`
        // field. So we can divied the arena's buffer to blocks with `commit`
        // size each.
        must_commit = current->commited;
        while (must_commit < pos_past) {
            must_commit += current->commit;
        }
        MEMORY_BASE_COMMIT(&current->memory, (char*)current + current->commited, must_commit);
        current->commited = must_commit;
    }

    current->pos = pos_past;
    return ((char*)current + pos_pre);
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
        MEMORY_BASE_RELEASE(&current->memory, current, current->reserved);
        current = prev;
    }

    current->prev = NULL;
    arena->current = current;
    new_pos = pos - current->pos_base;
    assert(new_pos <= current->pos);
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
        MEMORY_BASE_RELEASE(&current->memory, current, current->reserved);
        current = prev;
    }
}


ArenaFrame arena_frame_begin(Arena *arena)
{
    return (ArenaFrame){ arena, arena_pos(arena) };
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


FUNCTION void *arena_allocator_base_alloc(void *ctx, size_t size, size_t alignment)
{
    Arena *arena = (Arena*)ctx;
    return arena_alloc_aligned(arena, size, alignment);
}

FUNCTION void  arena_allocator_base_free(void *ctx, void *ptr, size_t size)
{
    (void)ctx; (void)ptr; (void)size;
}

Allocator arena_to_allocator(Arena *arena)
{
    Allocator allocator;
    memset(&allocator, 0, sizeof(allocator));
    allocator.alloc = arena_allocator_base_alloc;
    allocator.free = arena_allocator_base_free;
    allocator.ctx = arena;
    return allocator;
}



////////////////////////////////////////////////////////////////////////////////
// Section: Memory/String view
// Desc: Memory view is an immutable pointer to a region of memory

char *string_view_to_cstr(Allocator allocator, StringView sv)
{
    char *cstr = ALLOCATOR_ALLOC(allocator, sv.len + 1);
    strncpy(cstr, (char*)sv.data, sv.len);
    cstr[sv.len] = 0;
    return cstr;
}



////////////////////////////////////////////////////////////////////////////////
// Section: String builder

static inline void string_builder_grow_if_needed(Allocator allocator, StringBuilder *sb, size_t requested_size)
{
    if ((sb->capacity - sb->len) <= requested_size) {
        while (sb->capacity < (sb->len + requested_size)) sb->capacity *= 2;
        sb->data = ALLOCATOR_ALLOC(allocator, sb->capacity);
        ASSERT(sb->data != NULL && "string_builder_grow_if_needed failed");
    }
}

StringBuilder string_builder_new(Allocator allocator, size_t capacity)
{
    ASSERT(capacity > 0 && "string builder capacity cannot be zero");
    StringBuilder sb;
    memset(&sb, 0, sizeof(sb));
    sb.data = DECLTYPE_CAST(sb->data) ALLOCATOR_ALLOC(allocator, capacity);
    sb.data[0] = '\0';
    sb.capacity = capacity;
    sb.len = 0;
    return sb;
}

char *string_builder_to_cstr(StringBuilder *sb)
{
    return sb->data;
}

size_t string_builder_append(Allocator allocator, StringBuilder *sb, const char *str, size_t size)
{
    string_builder_grow_if_needed(allocator, sb, size + 1);
    memcpy(&(sb->data[sb->len]), str, size);
    sb->len += size;
    sb->data[sb->len] = '\0';
    return size;
}

size_t string_builder_appends(Allocator allocator, StringBuilder *sb, const char *str)
{
    return string_builder_append(allocator, sb, str, strlen(str));
}

size_t string_builder_appendf(Allocator allocator, StringBuilder *sb, const char *fmt, ...)
{
    va_list ap;
    size_t required_size, printed;

    va_start(ap, fmt);
    required_size = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);

    string_builder_grow_if_needed(allocator, sb, required_size);
    va_start(ap, fmt);
    printed = vsnprintf(&(sb->data[sb->len]), required_size, fmt, ap);
    va_end(ap);
    sb->len += printed;
    sb->data[sb->len] = '\0';

    return printed;
}



C_LINKAGE_END
