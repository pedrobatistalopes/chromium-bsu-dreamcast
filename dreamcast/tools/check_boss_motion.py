#!/usr/bin/env python3
"""Exercise the actual move() method bodies on the host; not an SH-4 runtime test."""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[2]
out=root/'dreamcast/build/checks'
out.mkdir(parents=True,exist_ok=True)
source='''#include <cmath>
#include <cassert>
#include <cstdio>
struct Config { static Config* instance(){static Config c;return &c;} float screenBoundX(){return 11;} };
struct Game { float gameSkill=1,speedAdj=1; int frame=0; };
struct Target {float pos[3]={0,-3,0};float* getPos(){return pos;}};
struct Motion {Game* game;Target* target;float pos[3]={0,15,0},lastMoveX=0,lastMoveY=0,vel[3]={0,.02f,0};int age=0;};
struct EnemyAircraft_Boss00:Motion{void move();};
struct EnemyAircraft_Boss01:Motion{void move();};
'''
for name in ('EnemyAircraft_Boss00','EnemyAircraft_Boss01'):
 text=(root/'src'/f'{name}.cpp').read_text()
 source+=text[text.index('void '+name+'::move()'):]
source+='''
template<class Boss> void check(){
 for(float skill:{.5f,1.f,1.5f,1.9f})for(float y:{-8.f,-3.f,3.f,8.f}) {
  Game game;game.gameSkill=skill;Target target;target.pos[1]=y;
  Boss boss;boss.game=&game;boss.target=&target;bool entered=false;
  for(int frame=0;frame<20000;++frame){
   game.frame=frame;boss.age=frame;boss.move();
   assert(std::isfinite(boss.pos[0]) && std::isfinite(boss.pos[1]));
   assert(std::fabs(boss.pos[0])<=11);
   if(boss.pos[1]<10)entered=true;
  }
  if(y<=-3.f)assert(entered);
 }
}
int main(){check<EnemyAircraft_Boss00>();check<EnemyAircraft_Boss01>();puts("Boss movement: 640000 steps finite; both bosses enter the screen");}
'''
source='#include <initializer_list>\n'+source
(out/'boss_motion.cpp').write_text(source)
subprocess.run(['g++','-std=c++11','-O2','-Wall','-Wextra','-fsanitize=undefined',str(out/'boss_motion.cpp'),'-o',str(out/'boss_motion')],check=True)
subprocess.run([str(out/'boss_motion')],check=True)
