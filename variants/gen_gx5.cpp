// SPDX-License-Identifier: GPL-3.0-or-later
// Prints hooks-gx5.txt: the native hook sites of the main project's GX stage 5 (GX records -> draws; Lantern Engine's
// gx_records / gx_draws hooks, gpu/shim/bbport_lantern_hooks_gx5.cpp), by running that patcher built with BB_HOOK_SITE_DUMP
// (bbport_hook_sites.h then prints `hook <image offset> <length> snap [resume=...]` for every site instead of installing
// it; in that build the patcher declares every site whatever its switches say) against the game's flat image (the memory
// image of the 1.09 eboot: offset = virtual address). A file of its own, beside hooks-gx-native.txt: the loader merges
// every *.txt. The records ride on the draw-method and Gnm-writer sites of hooks-gx-native.txt (no site of their own).
//   build: c++ -std=c++20 -O1 -DBB_HOOK_SITE_DUMP -I <main>/gpu/shim -I <main>/src (and, on one line)
//              variants/gen_gx5.cpp <main>/gpu/shim/bbport_lantern_hooks_gx5.cpp <main>/gpu/shim/gx/*.cpp -o gen_gx5
//   run:   (header lines of hooks-gx5.txt, then) ./gen_gx5 IMAGE.bin | grep '^hook ' | sort
#include <sys/mman.h>

#include <cstdint>
#include <cstdio>

#include "guest_cpu.h"
#include "bbport_lantern_hooks_gx5.h"

extern "C" {
uintptr_t guest_cpu_host_function(void* fn) { return uintptr_t(fn); }
uint64_t guest_cpu_call(uintptr_t, unsigned, const uint64_t*) { return 0; }
int guest_cpu_has_hook_slot(uintptr_t) { return 1; }
int guest_cpu_hook_slot(uintptr_t, size_t, GuestHookEx, void*) { return 1; }
}

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: gen_gx5 IMAGE.bin\n"); return 2; }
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
    BbLanternGx5::PatchImage(image, size);
    return 0;
}
