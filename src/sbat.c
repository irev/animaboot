#define SBAT_CSV                                                                    \
    "sbat,1,SBAT Version,sbat,1,https://github.com/rhboot/shim/blob/main/SBAT.md\n" \
    "animaboot,1,AnimaBoot,animaboot," ANIMABOOT_VERSION ",https://github.com/irev/animaboot\n"

/* The .sbat section holds the CSV without its trailing NUL, so the array is one
 * short on purpose; nonstring tells GCC 14+ that is intended, not a bug. */
const char sbat[sizeof(SBAT_CSV) - 1]
    __attribute__((section(".sbat"), used, aligned(4096), nonstring)) = SBAT_CSV;