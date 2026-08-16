#ifndef BASEMENT_H
#define BASEMENT_H



////////////////////////////////////////////////////////////////////////////////
// Section: platform detection

#if defined(__clang__)
    #define COMPILER_CLANG  __clang__
#elif defined(__GNUC__)
    #define COMPILER_GCC    __GNUC__
#elif defined(_MSC_VER)
    #define COMPILER_MSVC   _MSC_VER
#else
    #error "unsupported compiler"
#endif

#if 0
    #if defined(__amd64__) || defined(__amd64) \
        || defined(__x86_64__) || defined(__x86_64) \
        || defined(_M_AMD64) || defined(_M_X64)
        #define ARCH_AMD64  1
    #elif defined(__arm__) || defined(_M_ARM)
        #define ARCH_ARM    1
    #else
        #error "unsupported architecture"
    #endif
#endif

#if defined(__STDC_VERSION__)
    #if (__STDC_VERSION__ >= 199901L)
        #define STDC_VERSION_99 1
    #endif
    #if (__STDC_VERSION__ >= 201112L)
        #define STDC_VERSION_11 1
    #endif
    #if (__STDC_VERSION__ >= 201710L)
        #define STDC_VERSION_17 1
    #endif
    #if (__STDC_VERSION__ >= 202000L)
        #define STDC_VERSION_20 1
    #endif
    #if (__STDC_VERSION__ >= 202311L)
        #define STDC_VERSION_23 1
    #endif
#endif

#if defined(__cplusplus)
    #if (__cplusplus >= 199711L)
        #define STDCXX_VERSION_98
    #endif
    #if (__cplusplus >= 201103L)
        #define STDCXX_VERSION_11
    #endif
    #if (__cplusplus >= 201402L)
        #define STDCXX_VERSION_14
    #endif
    #if (__cplusplus >= 201703L)
        #define STDCXX_VERSION_14
    #endif

    #define C_LINKAGE_BEGIN extern "C" {
    #define C_LINKAGE_END   }
#else
    #define C_LINKAGE_BEGIN
    #define C_LINKAGE_END
#endif

#if defined(__ANDROID__)
    #define PLATFORM_ANDROID      __ANDROID__
    #define PLATFORM_ANDROID_API  __ANDROID_API__
#elif defined(__FreeBSD__)
    #define PLATFORM_FREEBSD  __FreeBSD__
#elif defined(__OpenBSD__)
    #define PLATFORM_OPENBSD  __OpenBSD__
#elif defined(__NetBSD__)
    #define PLATFORM_NETBSD   __NetBSD__
#elif defined(__DragonFly__)
    #define PLATFORM_DRAGONFLY  __DragonFly__
#elif defined(__linux__) || defined(__gnu_linux__)
    #define PLATFORM_LINUX    1
#elif defined(__APPLE__) && defined(__MACH__)
    #define PLATFORM_MAC  1
#elif defined(_WIN32) || defined(_WIN64)
    #define PLATFORM_WINDOWS  1
#endif

#if defined(PLATFORM_FREEBSD) || defined(PLATFORM_OPENBSD) || defined(PLATFORM_NETBSD) || defined(PLATFORM_DRAGONFLY)
    // Common macro for all BSD systems
    #define PLATFORM_BSD 1
#endif

#if defined(__unix__) || defined(PLATFORM_LINUX) || defined(PLATFORM_BSD) || defined(PLATFORM_MAC)
    // Common macro for Unix-like systems
    // FIXME: Should I include `PLATFORM_ANDROID` here?
    #define PLATFORM_UNIX 1
#endif

#define FUNCTION    static
#define LOCAL       static
#define GLOBAL      static



C_LINKAGE_BEGIN



////////////////////////////////////////////////////////////////////////////////
// Section: basic types

#include <stddef.h>
#include <stdint.h>

typedef int8_t   S8;
typedef int16_t  S16;
typedef int32_t  S32;
typedef int64_t  S64;

typedef uint8_t  U8;
typedef uint16_t U16;
typedef uint32_t U32;
typedef uint64_t U64;

typedef float  F32;
typedef double F64;



////////////////////////////////////////////////////////////////////////////////
// Section: basic helper macros

#define CONCAT_(A, B)   A##B
#define CONCAT(A, B)    CONCAT_(A, B)

#define STRINGIFY_(A)   #A
#define STRINGIFY(A)    STRINGIFY_(A)

#define INT_FROM_PTR(p)   ((uintptr_t)(p))
#define PTR_FROM_INT(i)   ((void*)(i))

#define OFFSET_OF(T, F) INT_FROM_PTR(&((T*)0)->F)

#define ARRAY_LEN(a)     (sizeof((a)) / sizeof(*(a)))

#define MIN(a, b)   (((a) < (b)) ? (a) : (b))
#define MAX(a, b)   (((a) > (b)) ? (a) : (b))

#if defined(STDC_VERSION_23)
    #define STATIC_ASSERT(condition, id) static_assert((condition), STRINGIFY(id))
#elif defined(STDC_VERSION_11) && !defined(STDC_VERSION_23)
    #define STATIC_ASSERT(condition, id) _Static_assert((condition), STRINGIFY(id))
#else
    #define STATIC_ASSERT(condition, id) extern char CONCAT(id, __LINE__)[ ((condition)) ? 1 : -1 ]
#endif

#ifdef __cplusplus
    #define DECLTYPE_CAST(v) (decltype(v))
#else
    #define DECLTYPE_CAST(v)
#endif

#define ASSERT  assert

#define KB(value) ((value) * 1024)
#define MB(value) (KB(value) * 1024)
#define GB(value) (MB(value) * 1024)

#define ALIGN_UP(value, alignment) \
    (((value) + ((alignment) - 1)) & (~((alignment) - 1)))

#define ADDR_ALIGN(addr, alignment) \
    PTR_FROM_INT(ALIGN_UP(INT_FROM_PTR(addr), (alignment)))



////////////////////////////////////////////////////////////////////////////////
// Section: Double linked-list, Queue, Stack

#define DLL_INIT(sentinel)              \
    do {                                \
        (sentinel)->prev = (sentinel);  \
        (sentinel)->next = (sentinel);  \
    } while (0)

#define DLL_IS_EMPTY(sentinel)    ((sentinel) == (sentinel)->prev)

#define DLL_INSERT_HEAD(sentinel, node)     \
    do {                                    \
        (node)->next = (sentinel)->next;    \
        (node)->next->prev = node;          \
        (node)->prev = sentinel;            \
        (sentinel)->next = (node);          \
    } while (0)

#define DLL_INSERT_AFTER  DLL_INSERT_HEAD

#define DLL_INSERT_TAIL(sentinel, node)     \
    do {                                    \
        (node)->prev = (sentinel)->prev;    \
        (node)->prev->next = (node);        \
        (node)->next = (sentinel);          \
        (sentinel)->prev = (node);          \
    } while (0)

#define DLL_PUSH            DLL_INSERT_TAIL
#define DLL_INSERT_BEFORE   DLL_INSERT_TAIL

#define DLL_HEAD(sentinel)      (sentinel)->next
#define DLL_TAIL(sentinel)      (sentinel)->prev
#define DLL_SENTINEL(sentinel)  (sentinel)

#define DLL_NEXT(node)    (node)->next
#define DLL_PREV(node)    (node)->prev

#define DLL_REMOVE(node)                    \
    do {                                    \
        (node)->next->prev = (node)->prev;  \
        (node)->prev->next = (node)->next;  \
        (node)->next = 0;                   \
        (node)->prev = 0;                   \
    } while (0)

#define DLL_POP(sentinel)   DLL_REMOVE(DLL_TAIL(sentinel))

#define DLL_DATA(sentinel, type, field) \
    (type*)(((U8*)(sentinel)) - OFFSET_OF(type, field))

#define DLL_FOREACH(var, sentinel, code)    \
    do {                                    \
        for (                               \
            var = DLL_HEAD(sentinel);       \
            var != DLL_SENTINEL(sentinel);  \
            var = DLL_NEXT(var)             \
            )                               \
        {                                   \
            do { code; } while (0);         \
        }                                   \
    } while (0)


#define QUEUE_INIT       DLL_INIT
#define QUEUE_IS_EMPTY   DLL_IS_EMPTY
#define QUEUE_ENQUEUE    DLL_INSERT_HEAD
#define QUEUE_DEQUEUE    DLL_POP
#define QUEUE_FIRST      DLL_TAIL
#define QUEUE_LAST       DLL_HEAD
#define QUEUE_SENTINEL   DLL_SENTINEL
#define QUEUE_NEXT       DLL_NEXT
#define QUEUE_PREV       DLL_PREV
#define QUEUE_DATA       DLL_DATA

#define STACK_INIT       DLL_INIT
#define STACK_IS_EMPTY   DLL_IS_EMPTY
#define STACK_PUSH       DLL_PUSH
#define STACK_POP        DLL_POP
#define STACK_FIRST      DLL_TAIL
#define STACK_LAST       DLL_HEAD
#define STACK_SENTINEL   DLL_SENTINEL
#define STACK_NEXT       DLL_NEXT
#define STACK_PREV       DLL_PREV
#define STACK_DATA       DLL_DATA



////////////////////////////////////////////////////////////////////////////////
// Section: Ring buffer

#define RING_BUFFER_FIELDS(type)    type *buffer; size_t cap, read, write

#define RING_BUFFER_MASK(cap, v) ((v) & ((cap) - 1))

#define RING_BUFFER_INIT(rb, backing_buffer, capacity) \
    do { \
        size_t _cap = (capacity); \
        ASSERT((_cap & (_cap-1)) == 0 && "ring buffer capacity must be a power of 2"); \
        (rb)->buffer = DECLTYPE_CAST((rb)->buffer) (backing_buffer); \
        (rb)->read = 0; \
        (rb)->write = 0; \
        (rb)->cap = _cap; \
    } while (0)

#define RING_BUFFER_IS_EMPTY(rb) ((rb)->read == (rb)->write)

#define RING_BUFFER_SIZE(rb) ((rb)->write - (rb)->read)

#define RING_BUFFER_IS_FULL(rb) \
    (RING_BUFFER_SIZE((rb)) == (rb)->cap)

#define RING_BUFFER_PUSH(rb, item) \
    ((!RING_BUFFER_IS_FULL((rb))) \
     ? ((rb)->write += 1, (rb)->buffer[RING_BUFFER_MASK((rb)->cap, (rb)->write)] = (item), 0) \
     : 1)

// Get first item and advance `read` pointer
#define RING_BUFFER_ADVANCE(rb) \
    ((!RING_BUFFER_IS_EMPTY((rb))) \
     ? ((rb)->read += 1, (rb)->buffer[RING_BUFFER_MASK((rb)->cap, (rb)->read)], 0) \
     : 1)

// Get first item, store it in `out` parameter and advance `read` pointer
#define RING_BUFFER_ADVANCE_OUT(rb, out) \
    ((!RING_BUFFER_IS_EMPTY((rb))) \
     ? ((rb)->read += 1, out = (rb)->buffer[RING_BUFFER_MASK((rb)->cap, (rb)->read)], 0) \
     : 1)

// Get first item without advancing
#define RING_BUFFER_PEEK(rb) \
    ((rb)->buffer[RING_BUFFER_MASK((rb)->cap, (rb)->read + 1)])



////////////////////////////////////////////////////////////////////////////////
// Section: Memory abstraction

#define MEMORY_DEFAULT_ALIGNMENT (sizeof(void*) * 2)

typedef enum {
    MEMORY_BASE_ERR,
    MEMORY_BASE_OK,
} MemoryBaseResult;


// `MemoryBase` is responsible for the OS interface to reserve, commit and release memory pages.
typedef struct {
    void *(*mem_reserve)(void *ctx, size_t size, size_t alignment);
    MemoryBaseResult (*mem_commit)(void *ctx, void *ptr, size_t size);
    MemoryBaseResult (*mem_release)(void *ctx, void *ptr, size_t size);
    void *ctx;
} MemoryBase;

#define MEMORY_BASE_RESERVE(mb, size, alignement)   (mb).mem_reserve((mb).ctx, (size), (alignement))
#define MEMORY_BASE_COMMIT(mb, ptr, size)           (mb).mem_commit((mb).ctx, (ptr), (size))
#define MEMORY_BASE_RELEASE(mb, ptr, size)          (mb).mem_release((mb).ctx, (ptr), (size))

MemoryBase memory_base_from_malloc(void);

typedef struct {
    void *(*alloc)(void *ctx, size_t size, size_t alignment);
    void  (*free)(void *ctx, void *ptr, size_t size);
    void *(*realloc)(void *ctx, void *oldptr, size_t oldsize, size_t newsize, size_t alignment);
    void *ctx;
} Allocator;

#define ALLOCATOR_ALLOC_ALIGNED(a, size, alignment) (a).alloc((a).ctx, (size), (alignment))
#define ALLOCATOR_ALLOC(a, size)                    (a).alloc((a).ctx, (size), MEMORY_DEFAULT_ALIGNMENT)
#define ALLOCATOR_FREE(a, ptr, size)                (a).free((a).ctx, (ptr), (size))

#define ALLOCATOR_REALLOC_ALIGNED(a, oldptr, oldsize, newsize, alignment) \
    (a).realloc((a).ctx, (oldptr), (oldsize), (newsize), (alignment))

#define ALLOCATOR_REALLOC(a, oldptr, oldsize, newsize) \
    (a).realloc((a).ctx, (oldptr), (oldsize), (newsize), MEMORY_DEFAULT_ALIGNMENT)

// Create an `Allocator` based on `malloc`
Allocator allocator_from_malloc(void);



////////////////////////////////////////////////////////////////////////////////
// Section: Arena memory allocator

#define ARENA_DEFAULT_RESERVE   MB(16)
#define ARENA_DEFAULT_COMMIT    KB(16)

typedef enum {
    ARENA_FLAG_NONE  = (1 << 0),
    ARENA_FLAG_FIXED = (1 << 1),
} ArenaFlag;

typedef struct Arena Arena;

Arena *arena_new(MemoryBase memory, size_t reserve, size_t commit, ArenaFlag flags);

Arena *arena_new_default(MemoryBase memory);

void *arena_alloc_aligned(Arena *arena, size_t size, size_t alignment);

#define arena_alloc(arena, size) \
    arena_alloc_aligned((arena), (size), MEMORY_DEFAULT_ALIGNMENT)

size_t arena_pos(const Arena *arena);

int arena_is_empty(const Arena *arena);

void arena_pop_to(Arena *arena, size_t pos);

void arena_pop(Arena *arena, size_t offset);

void arena_reset(Arena *arena);

void arena_destroy(Arena *arena);

char *arena_strndup(Arena *arena, const char *s, size_t size);

char *arena_strdup(Arena *arena, const char *s);


// By using frames you can take a snapshot from an existing arena,
// use that and restore the old state.
typedef struct {
    Arena *arena;
    size_t pos;
} ArenaFrame;

ArenaFrame arena_frame_begin(Arena *arena);

void arena_frame_end(ArenaFrame scope);


typedef struct ArenaFreelistNode ArenaFreelistNode;
typedef struct {
    Arena *arena;
    ArenaFreelistNode *list;
    size_t size;
} ArenaFreelist;

void arena_freelist_init(ArenaFreelist *list, Arena *arena, size_t size);

void *arena_freelist_get(ArenaFreelist *list);

void arena_freelist_put(ArenaFreelist *list, void *v);

// Create an `Allocator` based on an `Arena`
Allocator allocator_from_arena(Arena *arena);



////////////////////////////////////////////////////////////////////////////////
// Section: Memory/String view
// Desc: Memory view is an immutable pointer to a region of memory

typedef struct {
    U8 *data;
    size_t len;
} MemoryView;

typedef MemoryView StringView;

#define MEMORY_VIEW_NEW(ptr, length) \
    ((MemoryView){ (ptr), (length) })

#define STRING_VIEW_NEW(str, length) \
    ((StringView){ (U8*)(str), (length) })

#define STRING_VIEW_FROM_CSTR(cstr) \
    STRING_VIEW_NEW((cstr), strlen((cstr)))

char *string_view_to_cstr(Allocator allocator, StringView sv);



////////////////////////////////////////////////////////////////////////////////
// Section: String builder

typedef struct {
    char *data;
    size_t len, capacity;
    Allocator allocator;
} StringBuilder;

void string_builder_init(StringBuilder *sb, Allocator allocator, size_t capacity);

size_t string_builder_append(StringBuilder *sb, const char *str, size_t size);

size_t string_builder_appends(StringBuilder *sb, const char *str);

size_t string_builder_appendf(StringBuilder *sb, const char *fmt, ...);

char *string_builder_to_cstr_nocopy(StringBuilder *sb);

char *string_builder_to_cstr_copy(StringBuilder *sb, Allocator allocator);



C_LINKAGE_END

#endif // BASEMENT_H
