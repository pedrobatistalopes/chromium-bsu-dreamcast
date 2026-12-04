// Target ABI checks only. No entry point or substitute gameplay.
#include "Ammo.h"
#include "Explosions.h"
static_assert(sizeof(void*) == 4, "Dreamcast requires 32-bit pointers");
static_assert(sizeof(double) == 8, "Use KOS m4-single, not m4-single-only");
static_assert(sizeof(ActiveAmmo) == 36, "Review SH-4 ammo memory budget");
static_assert(sizeof(Explo) == 56, "Review SH-4 explosion memory budget");
