// SPDX-License-Identifier: GPL-3.0-or-later
// Prints the native hook sites of the main project's Lantern leftovers (gpu/shim/bbport_lantern_hooks_leftovers.cpp), by running it:
// the real source is built with BB_HOOK_SITE_DUMP, which makes bbport_hook_sites.h print every site it declares
// (`hook <image offset> <length> snap [resume=...]`) instead of installing it, and makes the patcher declare every slot whatever
// its switches say. Run by gen_hooks_leftovers.py against the game's flat image (out/boot-linked.bin's memory image). The
// patcher's own checks of the game's code run too: a feature whose code is not 1.09's prints "off (...)" and declares nothing.
//   usage: gen_hooks_leftovers IMAGE.bin
#include <sys/mman.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "guest_cpu.h" // the main project's src/ (gen_hooks_leftovers.py passes -I <main repo>/src)
#include "bbport_lantern_hooks_leftovers.h"

extern "C" {
uintptr_t guest_cpu_host_function(void* fn) { return uintptr_t(fn); }
uint64_t guest_cpu_call(uintptr_t, unsigned, const uint64_t*) { return 0; }
int guest_cpu_has_hook_slot(uintptr_t) { return 1; }
int guest_cpu_hook_slot(uintptr_t, size_t, GuestHookEx, void*) { return 1; }
void* runtime_low_map(size_t, int) { return nullptr; }
}

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: gen_hooks_leftovers IMAGE.bin\n"); return 2; }
    FILE* f = std::fopen(argv[1], "rb");
    if (!f) { std::perror(argv[1]); return 2; }
    std::fseek(f, 0, SEEK_END);
    const size_t size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    constexpr uintptr_t Base = 0x800000000ull;
    auto* image = static_cast<unsigned char*>(mmap(reinterpret_cast<void*>(Base), size + 0x1000, PROT_READ | PROT_WRITE,
                                                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0));
    if (image == MAP_FAILED || reinterpret_cast<uintptr_t>(image) != Base) { std::perror("mmap"); return 2; }
    if (std::fread(image, 1, size, f) != size) return 2;
    std::fclose(f);
    BbLanternLeftovers::PatchImage(image, size);
    return 0;
}
