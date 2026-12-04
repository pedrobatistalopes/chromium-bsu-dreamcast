// Standalone ISO9660/Rock Ridge probe, packaged separately from Chromium.
#include <kos.h>
#include <kos/dbglog.h>
#include <dirent.h>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <strings.h>
#include <sys/stat.h>
#include "BootMarker.h"

KOS_INIT_FLAGS(INIT_DEFAULT);

static bool probeStat(unsigned id, const char *path) {
    struct stat st;
    errno = 0;
    int rv = stat(path, &st);
    int saved = errno;
    dc::bootDiagnostic(id, rv == 0 ? 0 : -(saved ? saved : 999), path);
    return rv == 0;
}

static bool probeDirectory(unsigned id, const char *path, const char *expected) {
    errno = 0;
    DIR *dir = opendir(path);
    int saved = errno;
    dc::bootDiagnostic(id, dir ? 0 : -(saved ? saved : 999), path);
    if(!dir) return false;
    bool found = false;
    int readError = 0;
    for(;;) {
        errno = 0;
        struct dirent *entry = readdir(dir);
        int entryError = errno;
        if(!entry) { readError = entryError; break; }
        dbglog(DBG_NOTICE, "[cd-probe:readdir] %s/%s\n", path, entry->d_name);
        if(!strcasecmp(entry->d_name, expected)) found = true;
    }
    closedir(dir);
    dc::bootDiagnostic(id + 1, found ? 1 : readError ? -readError : 0,
                       "directory entry match; positive means found");
    return found;
}

static bool probeFile(unsigned id, const char *path, bool png) {
    errno = 0;
    FILE *f = std::fopen(path, "rb");
    int openError = errno;
    dc::bootDiagnostic(id, f ? 0 : -(openError ? openError : 999), path);
    if(!f) return false;
    unsigned char bytes[32] = {};
    errno = 0;
    size_t n = std::fread(bytes, 1, sizeof(bytes), f);
    int readError = errno;
    bool signature = !png || (n >= 8 && bytes[0] == 0x89 && bytes[1] == 'P' &&
        bytes[2] == 'N' && bytes[3] == 'G' && bytes[4] == 13 && bytes[5] == 10 &&
        bytes[6] == 26 && bytes[7] == 10);
    dc::bootDiagnostic(id + 1, n ? static_cast<int>(n) : -(readError ? readError : 999),
                       signature ? "read bytes; signature checked" : "read/signature failure");
    std::fclose(f);
    return n && signature;
}

int main() {
    dc::bootMarker(1, "standalone KOS CD read probe entered", false);
    bool ok = probeStat(1, "/cd");
    ok = probeDirectory(2, "/cd", "data") && ok;
    ok = probeStat(4, "/cd/data") && ok;
    ok = probeDirectory(5, "/cd/data", "png") && ok;
    ok = probeStat(7, "/cd/data/png") && ok;
    ok = probeDirectory(8, "/cd/data/png", "hero.png") && ok;
    ok = probeFile(10, "/cd/data/png/hero.png", true) && ok;
    ok = probeFile(12, "/cd/data/doc/info.html", false) && ok;
    dc::bootDiagnostic(14, ok ? 1 : -1, "standalone CD read probe final status");
    return ok ? 0 : 1;
}
