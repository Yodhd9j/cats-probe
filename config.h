#pragma once
#include <stdint.h>

/* ---- Build identity: from the decrypted IPA you supplied ---- */
#define CFG_BUNDLE_ID          "com.zeptolab.cats"
#define CFG_APP_VERSION        "3.36"
#define CFG_BUILD_NUMBER       "1883"
#define CFG_EXECUTABLE_SUFFIX  "/CATS"

/* ---- __TEXT,__text of that build, measured statically (file-relative VAs, not runtime) ---- */
#define CFG_TEXT_VA            0x100004000ULL
#define CFG_TEXT_SIZE          0x2a783bcULL

/*
 * Candidate function for the damage path.
 * Static evidence: it is the only code that references the "Damage factor: " string
 * (string VA 0x1032d99c7, one xref at 0x10252e960). It loads a float from a getter and
 * subtracts it from another. Its exact return semantics are NOT verified.
 * Status: UNVERIFIED IN-GAME. Treat as a probe target only.
 * A value of 0 means unset and the probe will refuse to install.
 */
#define CFG_CANDIDATE_VA       0x10252e8b4ULL
#define CFG_CANDIDATE_PROLOGUE_LEN 16
static const unsigned char CFG_CANDIDATE_PROLOGUE[CFG_CANDIDATE_PROLOGUE_LEN] = {
    0xff, 0x83, 0x01, 0xd1,   /* sub  sp, sp, #0x60            */
    0xe9, 0x23, 0x01, 0x6d,   /* stp  d9, d8, [sp, #0x10]      */
    0xf8, 0x5f, 0x02, 0xa9,   /* stp  x24, x23, [sp, #0x20]    */
    0xf6, 0x57, 0x03, 0xa9    /* stp  x22, x21, [sp, #0x30]    */
};
/* The first 16 bytes contain no PC-relative instruction, so they can be copied to a trampoline. */

/*
 * 1 = probe only: log entry arguments and return value, never change a value.
 * Switch to 0 only after the logs prove which argument or return value is the damage number.
 */
#define CFG_PROBE_ONLY         1
