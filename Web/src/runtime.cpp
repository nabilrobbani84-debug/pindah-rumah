// Runtime C/C++ minimal untuk WebAssembly tanpa libc: hanya yang dipakai PRSimCore.
// Fungsi matematika yang tidak punya instruksi wasm diimpor dari Math milik JavaScript.
#include <cstddef>
#include <cstdint>
#include <new>

extern "C"
{
extern unsigned char __heap_base;

// Alokator kelas pangkat dua dengan daftar bebas. Cukup untuk std::vector berumur pendek milik simulasi.
static std::uintptr_t GHeap = 0;
static void* GFree[32] = {};

void* malloc(std::size_t Size)
{
    int Class = 4;
    while ((std::size_t(1) << Class) < Size + 16) { ++Class; }
    if (void* Block = GFree[Class])
    {
        GFree[Class] = *reinterpret_cast<void**>(Block);
        return Block;
    }
    if (GHeap == 0) { GHeap = (reinterpret_cast<std::uintptr_t>(&__heap_base) + 15) & ~std::uintptr_t(15); }
    const std::uintptr_t At = GHeap;
    GHeap += std::size_t(1) << Class;
    const std::size_t Pages = (GHeap + 65535) / 65536, Have = __builtin_wasm_memory_size(0);
    if (Pages > Have && __builtin_wasm_memory_grow(0, Pages - Have + 16) == static_cast<std::size_t>(-1)) { __builtin_trap(); }
    *reinterpret_cast<int*>(At) = Class;
    return reinterpret_cast<void*>(At + 16);
}

void free(void* Block)
{
    if (!Block) { return; }
    const int Class = *reinterpret_cast<int*>(static_cast<unsigned char*>(Block) - 16);
    *reinterpret_cast<void**>(Block) = GFree[Class];
    GFree[Class] = Block;
}

void* memcpy(void* To, const void* From, std::size_t Size)
{
    for (std::size_t I = 0; I < Size; ++I) { static_cast<unsigned char*>(To)[I] = static_cast<const unsigned char*>(From)[I]; }
    return To;
}
void* memmove(void* To, const void* From, std::size_t Size)
{
    unsigned char* T = static_cast<unsigned char*>(To);
    const unsigned char* F = static_cast<const unsigned char*>(From);
    if (T < F) { for (std::size_t I = 0; I < Size; ++I) { T[I] = F[I]; } }
    else { for (std::size_t I = Size; I > 0; --I) { T[I - 1] = F[I - 1]; } }
    return To;
}
void* memset(void* To, int Value, std::size_t Size)
{
    for (std::size_t I = 0; I < Size; ++I) { static_cast<unsigned char*>(To)[I] = static_cast<unsigned char>(Value); }
    return To;
}
int memcmp(const void* A, const void* B, std::size_t Size)
{
    const unsigned char* L = static_cast<const unsigned char*>(A);
    const unsigned char* R = static_cast<const unsigned char*>(B);
    for (std::size_t I = 0; I < Size; ++I) { if (L[I] != R[I]) { return L[I] - R[I]; } }
    return 0;
}
int strcmp(const char* A, const char* B) { while (*A && *A == *B) { ++A; ++B; } return static_cast<unsigned char>(*A) - static_cast<unsigned char>(*B); }
std::size_t strlen(const char* Text) { std::size_t N = 0; while (Text[N]) { ++N; } return N; }
[[noreturn]] void abort() { __builtin_trap(); }
double round(double X) { return X < 0.0 ? __builtin_ceil(X - 0.5) : __builtin_floor(X + 0.5); }
long lround(double X) { return static_cast<long>(round(X)); }
long long llround(double X) { return static_cast<long long>(round(X)); }
int __cxa_atexit(void (*)(void*), void*, void*) { return 0; }
int __cxa_guard_acquire(char* Guard) { return *Guard == 0; }
void __cxa_guard_release(char* Guard) { *Guard = 1; }
[[noreturn]] void __cxa_pure_virtual() { __builtin_trap(); }
void* __dso_handle = nullptr;
}

void* operator new(std::size_t Size) { return malloc(Size); }
void* operator new[](std::size_t Size) { return malloc(Size); }
void operator delete(void* Block) noexcept { free(Block); }
void operator delete[](void* Block) noexcept { free(Block); }
void operator delete(void* Block, std::size_t) noexcept { free(Block); }
void operator delete[](void* Block, std::size_t) noexcept { free(Block); }

namespace std
{
[[noreturn]] void __throw_length_error(const char*) { __builtin_trap(); }
[[noreturn]] void __throw_bad_alloc() { __builtin_trap(); }
[[noreturn]] void __throw_bad_array_new_length() { __builtin_trap(); }
[[noreturn]] void __throw_bad_function_call() { __builtin_trap(); }
[[noreturn]] void __throw_logic_error(const char*) { __builtin_trap(); }
[[noreturn]] void __throw_out_of_range_fmt(const char*, ...) { __builtin_trap(); }
}
