// Native KOS entry calling the original complete Chromium main, not a demo.
#include <kos.h>
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <exception>
#include <dirent.h>
#include <cstring>
#include <limits.h>
#include <strings.h>
#include <sys/stat.h>
#include <kos/dbglog.h>
#include <unistd.h>
#include "Telemetry.h"
#include "Video.h"
#include "BootMarker.h"
KOS_INIT_FLAGS(INIT_DEFAULT);
extern int chromiumOriginalMain(int,char**);

static int auditStat(unsigned id, const char *path) {
    struct stat st;
    errno = 0;
    const int rv = stat(path, &st);
    const int savedErrno = errno;
    if(rv == 0) dbglog(DBG_NOTICE, "[cd-audit:stat] %s size=%ld mode=%o\n", path,
                        static_cast<long>(st.st_size), static_cast<unsigned>(st.st_mode));
    const int result = rv == 0 ? 0 : -(savedErrno ? savedErrno : 999);
    dc::bootDiagnostic(id, result, path);
    return rv == 0;
}

static bool auditDirectory(unsigned openId, unsigned foundId, const char *path,
                           const char *expected, char *actual, size_t actualSize) {
    errno = 0;
    DIR *dir = opendir(path);
    const int openErrno = errno;
    dc::bootDiagnostic(openId, dir ? 0 : -(openErrno ? openErrno : 999), path);
    if(!dir) return false;
    bool found = false;
    int readErrno = 0;
    for(;;) {
        errno = 0;
        struct dirent *entry = readdir(dir);
        const int entryErrno = errno;
        if(!entry) { readErrno = entryErrno; break; }
        dbglog(DBG_NOTICE, "[cd-audit:readdir] %s/%s\n", path, entry->d_name);
        if(!strcasecmp(entry->d_name, expected)) {
            found = true;
            if(actual && actualSize) {
                std::strncpy(actual, entry->d_name, actualSize - 1);
                actual[actualSize - 1] = 0;
            }
        }
    }
    closedir(dir);
    dc::bootDiagnostic(foundId, found ? 1 : readErrno ? -readErrno : 0,
                       found ? "expected name returned by readdir" : "expected name absent or readdir error");
    return found;
}

static bool auditRead(unsigned openId, unsigned readId, const char *path, bool png) {
    errno = 0;
    FILE *file = std::fopen(path, "rb");
    const int openErrno = errno;
    dc::bootDiagnostic(openId, file ? 0 : -(openErrno ? openErrno : 999), path);
    if(!file) return false;
    unsigned char bytes[32] = {};
    errno = 0;
    const size_t count = std::fread(bytes, 1, sizeof(bytes), file);
    const int readErrno = errno;
    const bool validPng = !png || (count >= 8 && bytes[0] == 0x89 && bytes[1] == 'P' &&
        bytes[2] == 'N' && bytes[3] == 'G' && bytes[4] == 0x0d && bytes[5] == 0x0a &&
        bytes[6] == 0x1a && bytes[7] == 0x0a);
    dc::bootDiagnostic(readId, count ? static_cast<int>(count) : -(readErrno ? readErrno : 999),
                       validPng ? "bytes read; PNG signature checked" : "read failed or PNG signature mismatch");
    std::fclose(file);
    return count > 0 && validPng;
}

int main(int,char**) {
    dc::bootMarker(1,"KOS native main entered");
    std::setvbuf(stdout,nullptr,_IONBF,0);std::setvbuf(stderr,nullptr,_IONBF,0);
    std::puts("[startup] Chromium B.S.U. 0.9.16.1 Dreamcast stage 2.3, real original core");
    setenv("HOME","/ram",1); // settings remain volatile; scores use the native VMU backend
    setenv("CHROMIUM_BSU_DATA","/cd/data",1);
    chdir("/cd");
    char dataName[NAME_MAX + 1] = {}, pngName[NAME_MAX + 1] = {}, heroName[NAME_MAX + 1] = {};
    bool auditOk = auditStat(20, "/cd");
    auditOk = auditDirectory(21, 22, "/cd", "data", dataName, sizeof(dataName)) && auditOk;
    auditOk = auditStat(23, "/cd/data") && auditOk;
    auditOk = auditDirectory(24, 25, "/cd/data", "png", pngName, sizeof(pngName)) && auditOk;
    auditOk = auditStat(26, "/cd/data/png") && auditOk;
    auditOk = auditDirectory(27, 28, "/cd/data/png", "hero.png", heroName, sizeof(heroName)) && auditOk;
    const bool heroExact = auditRead(29, 30, "/cd/data/png/hero.png", true);
    char returnedHeroPath[NAME_MAX * 3 + 16] = {};
    if(dataName[0] && pngName[0] && heroName[0])
        std::snprintf(returnedHeroPath, sizeof(returnedHeroPath), "/cd/%s/%s/%s", dataName, pngName, heroName);
    const bool heroReturnedName = heroName[0] && auditRead(31, 32, returnedHeroPath, true);
    const bool casePath = auditRead(33, 34, "/cd/data/png/HERO.PNG", true);
    const bool versionPath = auditRead(35, 36, "/cd/data/png/HERO.PNG;1", true);
    const bool secondFile = auditRead(37, 38, "/cd/data/doc/info.html", false);
    // Case/version aliases are recorded for comparison but are not required by
    // the original game; the exact and enumerated Rock Ridge paths are required.
    (void)casePath;
    (void)versionPath;
    auditOk = auditOk && heroExact && heroReturnedName && secondFile;
    if(!auditOk) {
        std::puts("[startup] CD-ROM resource audit failed; see numbered status display and dbglog");
        return 1;
    }
    dc::bootMarker(13,"required resources read from ISO9660",false);dc::logMemory("startup");
    // Do not force the original --debug option on the console port: it emits
    // fprintf traffic from enemy movement and ammunition every logic step.
    // Keep the production default quiet; [timing]/[render-profile] remain on.
    char name[]="chromium-bsu";char* args[]={name,nullptr};
    dc::bootMarker(2,"KOS startup and required asset check passed");
    try {return chromiumOriginalMain(1,args);}
    catch(const std::exception& e){std::fprintf(stderr,"[fatal] %s\n",e.what());}
    catch(const char* e){std::fprintf(stderr,"[fatal] %s\n",e);}
    catch(...){std::fputs("[fatal] unhandled original-core exception\n",stderr);}
    dc::videoShutdown();return 1;
}
