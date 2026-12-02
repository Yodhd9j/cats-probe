/* probe.c */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <mach-o/dyld.h>
#include <mach-o/getsect.h>
#include <mach/mach.h>
#include <mach/vm_map.h>
#include <mach/vm_prot.h>
#include <sys/mman.h>
#include <libkern/OSCacheControl.h>
#include <os/log.h>
#include "config.h"

typedef uint64_t (*orig_fn_t)(uint64_t, uint64_t, uint64_t, uint64_t,
                              uint64_t, uint64_t, uint64_t, uint64_t);

static orig_fn_t g_original = NULL;
static os_log_t  g_log;

/* Confirm this is the expected build before touching any memory. */
static uint8_t *module_text_if_expected(void) {
    const struct mach_header_64 *hdr =
        (const struct mach_header_64 *)_dyld_get_image_header(0);
    const char *name = _dyld_get_image_name(0);
    if (!hdr || !name) return NULL;

    size_t len = strlen(name);
    size_t suf = strlen(CFG_EXECUTABLE_SUFFIX);
    if (len < suf || strcmp(name + len - suf, CFG_EXECUTABLE_SUFFIX) != 0) return NULL;

    unsigned long size = 0;
    uint8_t *text = getsectiondata(hdr, "__TEXT", "__text", &size);
    if (!text || (uint64_t)size != CFG_TEXT_SIZE) return NULL;

    uint64_t off = CFG_CANDIDATE_VA - CFG_TEXT_VA;
    if (CFG_CANDIDATE_VA == 0 || off + CFG_CANDIDATE_PROLOGUE_LEN > size) return NULL;
    if (memcmp(text + off, CFG_CANDIDATE_PROLOGUE, CFG_CANDIDATE_PROLOGUE_LEN) != 0) return NULL;

    return text + off;
}

/* Write code bytes into a read-only code page through a private copy. */
static bool write_code(void *dst, const void *src, size_t n) {
    vm_size_t    pg    = (vm_size_t)getpagesize();
    vm_address_t start = (vm_address_t)dst & ~(vm_address_t)(pg - 1);
    vm_address_t end   = ((vm_address_t)dst + n + pg - 1) & ~(vm_address_t)(pg - 1);
    vm_size_t    size  = (vm_size_t)(end - start);

    kern_return_t kr = vm_protect(mach_task_self(), start, size, FALSE,
                                  VM_PROT_READ | VM_PROT_WRITE | VM_PROT_COPY);
    if (kr != KERN_SUCCESS) return false;
    memcpy(dst, src, n);
    vm_protect(mach_task_self(), start, size, FALSE, VM_PROT_READ | VM_PROT_EXECUTE);
    sys_icache_invalidate(dst, n);
    return true;
}

static uint64_t probe_replacement(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3,
                                  uint64_t a4, uint64_t a5, uint64_t a6, uint64_t a7) {
    os_log(g_log, "damage entry a0=%llx a1=%llx a2=%llx",
           (unsigned long long)a0, (unsigned long long)a1, (unsigned long long)a2);
    uint64_t r = g_original(a0, a1, a2, a3, a4, a5, a6, a7);
    os_log(g_log, "damage return x0=%llx", (unsigned long long)r);
#if !CFG_PROBE_ONLY
    /* Value changes go here only after the logs confirm semantics. */
#endif
    return r;
}

static bool install_probe(uint8_t *target) {
    /* Trampoline: 16 copied bytes, then LDR x16,#8 / BR x16 back to target+16. */
    uint8_t *tramp = mmap(NULL, 4096, PROT_READ | PROT_WRITE | PROT_EXEC,
                          MAP_PRIVATE | MAP_ANON, -1, 0);
    if (tramp == MAP_FAILED) {
        os_log_error(g_log, "trampoline mmap failed; no hook installed");
        return false;
    }

    uint8_t t[32];
    memcpy(t, target, 16);                              /* copied prologue */
    const uint32_t ldr_x16_8 = 0x58000050u;             /* ldr x16, #8 */
    const uint32_t br_x16    = 0xD61F0200u;             /* br  x16     */
    uint64_t back = (uint64_t)(uintptr_t)(target + 16);
    memcpy(t + 16, &ldr_x16_8, 4);
    memcpy(t + 20, &br_x16, 4);
    memcpy(t + 24, &back, 8);
    memcpy(tramp, t, sizeof(t));
    sys_icache_invalidate(tramp, sizeof(t));

    g_original = (orig_fn_t)(uintptr_t)tramp;

    /* Hook: LDR x16,#8 / BR x16 / replacement address, overwriting the first 16 bytes. */
    uint8_t h[16];
    uint64_t rep = (uint64_t)(uintptr_t)(void *)probe_replacement;
    memcpy(h, &ldr_x16_8, 4);
    memcpy(h + 4, &br_x16, 4);
    memcpy(h + 8, &rep, 8);

    if (!write_code(target, h, sizeof(h))) {
        os_log_error(g_log, "could not write hook; no change to the game code");
        g_original = NULL;
        return false;
    }
    return true;
}

__attribute__((constructor))
static void cats_damage_probe_init(void) {
    g_log = os_log_create("com.ritmada.catsprobe", "damage");
    uint8_t *target = module_text_if_expected();
    if (!target) {
        os_log_error(g_log, "module or candidate check failed; probe not loaded");
        return;
    }
    if (!install_probe(target)) return;
    os_log(g_log, "probe installed at candidate VA %llx (build %s/%s)",
           (unsigned long long)CFG_CANDIDATE_VA, CFG_APP_VERSION, CFG_BUILD_NUMBER);
}
