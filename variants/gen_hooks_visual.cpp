// SPDX-License-Identifier: GPL-3.0-or-later
// Prints the native hook sites of the port's Lantern graphics/camera options (gpu/shim/bbport_lantern_hooks_visual.cpp), by running it:
// the real source is built with BB_HOOK_SITE_DUMP, which makes bbport_hook_sites.h print every site it declares
// (`hook <image offset> <length> snap [resume=...]`) instead of installing it, and makes the patcher declare every slot whatever the
// options say. Run by gen_hooks_visual.py against the game's flat image (out/boot-linked.bin's memory image).
//   usage: gen_hooks_visual IMAGE.bin
#include <sys/mman.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "guest_cpu.h" // the main project's src/ (gen_hooks_visual.py passes -I <main repo>/src)
#include "bbport_lantern_hooks_visual.h"

extern "C" {
uint64_t guest_cpu_call(uintptr_t, unsigned, const uint64_t*) { return 0; }
int guest_cpu_has_hook_slot(uintptr_t) { return 1; }
int guest_cpu_hook_slot(uintptr_t, size_t, GuestHookEx, void*) { return 1; }
int runtime_memory_is_mapped(uintptr_t, uint64_t) { return 0; }
void* runtime_low_map(size_t, int) { return nullptr; }
}

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: gen_hooks_visual IMAGE.bin\n"); return 2; }
    FILE* f = std::fopen(argv[1], "rb");
    if (!f) { std::perror(argv[1]); return 2; }
    std::fseek(f, 0, SEEK_END);
    const size_t size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    constexpr uintptr_t Base = 0x800000000ull;
    auto* image = static_cast<unsigned char*>(mmap(reinterpret_cast<void*>(Base), size + 0x1000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0));
    if (image == MAP_FAILED || reinterpret_cast<uintptr_t>(image) != Base) { std::perror("mmap"); return 2; }
    if (std::fread(image, 1, size, f) != size) return 2;
    std::fclose(f);
    BbLanternVisual::PatchImage(image, size);
    return 0;
}
