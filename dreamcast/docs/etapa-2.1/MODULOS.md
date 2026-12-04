# Compilação SH-4 — Etapa 2.1

32 de 40 módulos originais selecionados compilados; 8 com erro. `OK` significa objeto relocável, não link ou execução.

| Fonte original | Resultado | Diagnóstico integral |
| --- | --- | --- |
| src/Ammo.cpp | OK | [log](logs/Ammo.log) |
| src/Audio.cpp | OK | [log](logs/Audio.log) |
| src/AudioOpenAL.cpp | ERROR | [log](logs/AudioOpenAL.log) |
| src/Config.cpp | OK | [log](logs/Config.log) |
| src/EnemyAircraft.cpp | OK | [log](logs/EnemyAircraft.log) |
| src/EnemyAircraft_Boss00.cpp | OK | [log](logs/EnemyAircraft_Boss00.log) |
| src/EnemyAircraft_Boss01.cpp | OK | [log](logs/EnemyAircraft_Boss01.log) |
| src/EnemyAircraft_Gnat.cpp | OK | [log](logs/EnemyAircraft_Gnat.log) |
| src/EnemyAircraft_Omni.cpp | OK | [log](logs/EnemyAircraft_Omni.log) |
| src/EnemyAircraft_RayGun.cpp | OK | [log](logs/EnemyAircraft_RayGun.log) |
| src/EnemyAircraft_Straight.cpp | OK | [log](logs/EnemyAircraft_Straight.log) |
| src/EnemyAircraft_Tank.cpp | OK | [log](logs/EnemyAircraft_Tank.log) |
| src/EnemyAmmo.cpp | OK | [log](logs/EnemyAmmo.log) |
| src/EnemyFleet.cpp | OK | [log](logs/EnemyFleet.log) |
| src/Explosions.cpp | OK | [log](logs/Explosions.log) |
| src/Global.cpp | ERROR | [log](logs/Global.log) |
| src/Ground.cpp | OK | [log](logs/Ground.log) |
| src/GroundMetal.cpp | ERROR | [log](logs/GroundMetal.log) |
| src/GroundMetalSegment.cpp | OK | [log](logs/GroundMetalSegment.log) |
| src/GroundSea.cpp | OK | [log](logs/GroundSea.log) |
| src/GroundSeaSegment.cpp | OK | [log](logs/GroundSeaSegment.log) |
| src/GroundSegment.cpp | OK | [log](logs/GroundSegment.log) |
| src/HeroAircraft.cpp | OK | [log](logs/HeroAircraft.log) |
| src/HeroAmmo.cpp | OK | [log](logs/HeroAmmo.log) |
| src/HiScore.cpp | OK | [log](logs/HiScore.log) |
| src/Image.cpp | ERROR | [log](logs/Image.log) |
| src/MainGL.cpp | ERROR | [log](logs/MainGL.log) |
| src/MainSDL.cpp | OK | [log](logs/MainSDL.log) |
| src/MainSDL_Event.cpp | OK | [log](logs/MainSDL_Event.log) |
| src/MainToolkit.cpp | OK | [log](logs/MainToolkit.log) |
| src/MenuGL.cpp | ERROR | [log](logs/MenuGL.log) |
| src/PowerUps.cpp | OK | [log](logs/PowerUps.log) |
| src/ScreenItem.cpp | OK | [log](logs/ScreenItem.log) |
| src/ScreenItemAdd.cpp | OK | [log](logs/ScreenItemAdd.log) |
| src/StatusDisplay.cpp | ERROR | [log](logs/StatusDisplay.log) |
| src/Text.cpp | OK | [log](logs/Text.log) |
| src/TextFTGL.cpp | ERROR | [log](logs/TextFTGL.log) |
| src/textGeometryBSU.cpp | OK | [log](logs/textGeometryBSU.log) |
| src/textGeometryChromium.cpp | OK | [log](logs/textGeometryChromium.log) |
| src/main.cpp | OK | [log](logs/main.log) |

AudioSDLMixer.cpp, MainGLUT.cpp e TextGLC.cpp são alternativas não selecionadas; não foram contadas como compiladas. Text.cpp é a classe base original; não é usado para substituir FTGL/GLC nem produzir executável sem texto.
