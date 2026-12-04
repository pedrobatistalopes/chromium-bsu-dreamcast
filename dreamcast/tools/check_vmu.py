#!/usr/bin/env python3
"""Host regression tests with fake flash/Maple and real installed KOS pkg CRC.

No emulator/hardware execution. Reads the SDK; writes only under build/checks.
"""
from pathlib import Path
import os
import subprocess

dc=Path(__file__).resolve().parents[1]
out=dc/'build/checks/vmu'; out.mkdir(parents=True,exist_ok=True)
kos=Path(os.environ.get('KOS_BASE','/home/pedro/Dreamcast/sdk/kos'))
inc=out/'include'
for directory in ('dc/maple','arch'):
    (inc/directory).mkdir(parents=True,exist_ok=True)
(inc/'dc/maple.h').write_text('''#pragma once
#include <stdint.h>
struct maple_device_t { int port,unit; struct { uint32_t functions; } info; };
#define MAPLE_FUNC_MEMCARD 1
#define MAPLE_FUNC_LCD 2
#define MAPLE_EOK 0
maple_device_t* maple_enum_dev(int,int);
''')
(inc/'dc/maple/vmu.h').write_text('''#pragma once
#include <dc/maple.h>
int vmu_draw_lcd_rotated(maple_device_t*,const void*);
''')
(inc/'arch/timer.h').write_text('''#pragma once
#include <stdint.h>
uint64_t timer_us_gettime64();
''')
(inc/'dc/vmufs.h').write_text('''#pragma once
#include <dc/maple.h>
#define VMUFS_OVERWRITE 1
int vmufs_read(maple_device_t*,const char*,void**,int*);
int vmufs_write(maple_device_t*,const char*,void*,int,int);
int vmufs_free_blocks(maple_device_t*);
''')
header=kos/'kernel/arch/dreamcast/include/dc/vmu_pkg.h'
(inc/'dc/vmu_pkg.h').write_text('#pragma once\n#include <stddef.h>\n#include "'+str(header)+'"\n')
# Extract the actual package/CRC functions, excluding unrelated ICO filesystem IO.
source=(kos/'kernel/arch/dreamcast/util/vmu_pkg.c').read_text()
source=source[source.index('static uint16_t vmu_pkg_crc'):source.index('static unsigned int pal_get_map')]
(out/'package.c').write_text('''#include <dc/vmu_pkg.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#define DBG_ERROR 0
#define dbglog(...) ((void)0)
'''+source+'''
uint16_t test_pkg_crc(const uint8_t* data,size_t size) { return vmu_pkg_crc(data,size); }
''')
subprocess.run(['gcc','-O2','-g','-fsanitize=address,undefined','-I'+str(inc),'-c',str(out/'package.c'),'-o',str(out/'package.o')],check=True)
global_source=(dc.parent/'src/Global.cpp').read_text()
method=global_source[global_source.index('int Global::recordScoreOnce()'):global_source.index('\n#endif',global_source.index('int Global::recordScoreOnce()'))]
(out/'record_score_once.h').write_text('''#include "HiScore.h"
class Config { public: static Config* instance(){ static Config c; return &c; } int intSkill(){return 1;} };
struct FakeHero { float score=0; float getScore(){return score;} };
class Global { public: int scoreRank=-1,gameFrame=0; FakeHero heroScore; FakeHero* hero=&heroScore; int recordScoreOnce(); };
'''+method)
(out/'test.cpp').write_text((dc/'checks/vmu.cpp').read_text())
cmd=['g++','-std=c++11','-O2','-g','-Wall','-Wextra','-fsanitize=address,undefined',
     '-fno-omit-frame-pointer','-DCHROMIUM_DREAMCAST','-DConfig_h','-DHeroAircraft_h','-DPACKAGE=\"chromium-bsu\"','-I'+str(out),'-I'+str(dc.parent/'src'),'-I'+str(inc),'-I'+str(dc/'platform'),
     str(out/'test.cpp'),str(out/'package.o'),str(dc/'platform/Vmu.cpp'),
     str(dc/'platform/ScoreCodec.cpp'),str(dc.parent/'src/HiScore.cpp'),'-o',str(out/'vmu_check')]
subprocess.run(cmd,check=True)
test_env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0',UBSAN_OPTIONS='halt_on_error=1') # LSan cannot run under sandbox ptrace.
for scenario in ('codec','highscores','absent','full','read-failure','write-failure','verify-failure',
                 'roundtrip','corrupt','removed','different','multiple'):
    subprocess.run([str(out/'vmu_check'),scenario],check=True,env=test_env)
print('PASS: codec, CRC, two-block package, save/load, full/absent/removed/corrupt cards, IO failures, multiple cards, LCD attachment; host mocks only')
