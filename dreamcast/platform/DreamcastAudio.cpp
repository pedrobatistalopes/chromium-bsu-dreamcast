#include "DreamcastAudio.h"
#include "Config.h"
#include "Global.h"
#include <algorithm>
#include <arch/timer.h>
#include <dc/sound/aica_comm.h>
#include <dc/sound/sound.h>
#include <memory>
#include <cstdio>
#include <cstring>
#include <malloc.h>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
constexpr int rate=22050, streamBytes=8192, maxFrames=streamBytes/2;
constexpr size_t maxEffectFrames=65534;

int effectVolume(int gain,int level) {
    return std::min(255,gain*level/256);
}

int gain(float value) { return int(std::max(0.0f,std::min(value,1.0f))*256); }
struct Lock {
    SDL_mutex* mutex;
    explicit Lock(SDL_mutex* m):mutex(m){SDL_LockMutex(mutex);}
    ~Lock(){SDL_UnlockMutex(mutex);}
};
}

AudioOpenAL::AudioOpenAL():Audio() {
    if(!Config::instance()->audioEnabled()) return;
    try {
        mutex=SDL_CreateMutex();
        if(!mutex) throw std::runtime_error(SDL_GetError());
        mixer.musicGain=gain(Config::instance()->volMusic());
        soundGain=gain(Config::instance()->volSound());
        if(snd_stream_init_ex(1,streamBytes)!=0)
            throw std::runtime_error("AICA stream initialization failed");
        streamReady=true;
        for(auto& voice:voices) {
            voice.channel=snd_sfx_chn_alloc();
            if(voice.channel<0) throw std::runtime_error("AICA effect channel allocation failed");
        }
        for(int i=0;i<NumSoundTypes;++i) {
            const std::string path=std::string("/cd/data/")+fileNames[i];
            SDL_AudioSpec spec{};
            Uint8* wav=nullptr;
            Uint32 bytes=0;
            if(!SDL_LoadWAV(path.c_str(),&spec,&wav,&bytes))
                throw std::runtime_error(path+": "+SDL_GetError());
            const std::unique_ptr<Uint8,decltype(&SDL_FreeWAV)> wavData(wav,SDL_FreeWAV);
            if(spec.freq!=rate || spec.channels!=1 ||
               (spec.format!=AUDIO_U8 && spec.format!=AUDIO_S16LSB))
                throw std::runtime_error("Unsupported original WAV format: "+path);

            std::vector<int16_t> data(bytes/(spec.format==AUDIO_U8?1:2));
            for(size_t j=0;j<data.size();++j) {
                if(spec.format==AUDIO_U8) data[j]=(int(wav[j])-128)*256;
                else {
                    Uint16 value;
                    std::memcpy(&value,wav+2*j,2);
                    data[j]=Sint16(SDL_SwapLE16(value));
                }
            }
            if(data.empty()) throw std::runtime_error("Empty WAV: "+path);
            if(i>=MusicGame) {
                mixer.samples[i-MusicGame]=std::move(data);
                continue;
            }

            int sampleRate=rate;
            if(data.size()>maxEffectFrames) {
                // ExploPop is too long for one AICA channel at 22050 Hz.
                // Resample by 8/9 at load time, preserving pitch and duration.
                const size_t frames=(data.size()*8+8)/9;
                if(frames>maxEffectFrames)
                    throw std::runtime_error("Effect exceeds AICA channel length: "+path);
                for(size_t j=0;j<frames;++j) {
                    const size_t index=j*9/8;
                    const int fraction=j*9%8;
                    const int next=data[std::min(index+1,data.size()-1)];
                    data[j]=int16_t((data[index]*(8-fraction)+next*fraction)/8);
                }
                data.resize(frames);
                sampleRate=rate*8/9;
            }
            auto& effect=effects[i];
            effect.durationMs=(data.size()*1000+sampleRate-1)/sampleRate;
            effect.level=i==PowerUp?179:i==ExploPop?205:256;
            // The local KOS SPU upload rounds byte counts to a word.
            if(data.size()%2) data.push_back(0);
            effect.handle=snd_sfx_load_raw_buf(reinterpret_cast<char*>(data.data()),
                                              data.size()*sizeof(int16_t),sampleRate,16,1);
            if(effect.handle==SFXHND_INVALID)
                throw std::runtime_error("AICA effect upload failed: "+path);
            std::printf("[audio:load] %s AICA samples=%u rate=%d\n",
                        path.c_str(),unsigned(data.size()),sampleRate);
        }
        output=static_cast<Sint16*>(memalign(32,streamBytes));
        if(!output) throw std::runtime_error("AICA music buffer allocation failed");
        stream=snd_stream_alloc(callback,streamBytes);
        if(stream==SND_STREAM_INVALID) throw std::runtime_error("AICA stream allocation failed");
        snd_stream_set_userdata(stream,this);
        snd_stream_start(stream,rate,0);
        SDL_AtomicSet(&running,1);
        thread=SDL_CreateThread(poll,"chromium-aica",this);
        if(!thread) throw std::runtime_error(SDL_GetError());
        std::puts("[audio] AICA hardware mixing: 16 effect channels + mono music stream");
    } catch(const std::exception& error) {
        std::fprintf(stderr,"[audio:error] %s\n",error.what());
        close();
        Config::instance()->setAudio(false);
    }
}
AudioOpenAL::~AudioOpenAL(){close();}
void AudioOpenAL::close() {
    SDL_AtomicSet(&running,0);
    if(thread){SDL_WaitThread(thread,nullptr);thread=nullptr;}
    if(stream!=SND_STREAM_INVALID){snd_stream_stop(stream);snd_stream_destroy(stream);stream=SND_STREAM_INVALID;}
    if(streamReady) {
        for(auto& voice:voices) {
            if(voice.channel>=0) {
                snd_sfx_stop(voice.channel);
                snd_sfx_chn_free(voice.channel);
                voice.channel=-1;
            }
        }
        for(auto& effect:effects) {
            if(effect.handle!=SFXHND_INVALID) {
                snd_sfx_unload(effect.handle);
                effect.handle=SFXHND_INVALID;
            }
        }
        snd_stream_shutdown();
        streamReady=false;
    }
    free(output);output=nullptr;
    if(mutex){SDL_DestroyMutex(mutex);mutex=nullptr;}
}
int SDLCALL AudioOpenAL::poll(void* ptr) {
    auto* self=static_cast<AudioOpenAL*>(ptr);
    while(SDL_AtomicGet(&self->running)) {
        if(snd_stream_poll(self->stream)<0) {
            std::fputs("[audio:error] AICA stream polling failed\n",stderr);
            SDL_AtomicSet(&self->running,0);break;
        }
        SDL_Delay(5);
    }
    return 0;
}
void* AudioOpenAL::callback(snd_stream_hnd_t handle,int bytes,int* received) {
    auto* self=static_cast<AudioOpenAL*>(snd_stream_get_userdata(handle));
    Lock lock(self->mutex);
    // Installed KOS snd_stream.c passes byte counts despite the header
    // describing samples. Mono S16 uses two bytes per frame.
    const int frames=std::min(bytes/2,maxFrames);
    self->mixer.mix(self->output,frames);
    *received=frames*2;return self->output;
}
void AudioOpenAL::playSound(SoundType type,float* position,int age) {
    if(!mutex || !Config::instance()->audioEnabled() || type<0 || type>=MusicGame)return;
    if(age<0) {
        Pending item{type,{position?position[0]:0,position?position[1]:0,position?position[2]:0},age};
        pending.push_back(item);return;
    }
    if(++requests[type]>1)return;
    const auto& effect=effects[type];
    const uint64_t now=timer_ms_gettime64();
    auto target=std::find_if(voices.begin(),voices.end(),
                             [now](const Voice& voice){return voice.endsAt<=now;});
    if(target==voices.end()) target=voices.begin()+nextVoice++%voices.size();
    const float x=position?position[0]:0;
    const float pan=std::max(-1.0f,std::min(1.0f,x/10.0f));
    snd_sfx_play_chn(target->channel,effect.handle,effectVolume(soundGain,effect.level),
                     int((pan+1.0f)*127.5f+0.5f));
    target->type=type;
    target->endsAt=now+effect.durationMs;
}
void AudioOpenAL::update() {
    for(auto it=pending.begin();it!=pending.end();) {
        if(++it->age>=0){playSound(it->type,it->position,0);it=pending.erase(it);}else ++it;
    }
    requests.fill(0);
}
void AudioOpenAL::stopMusic(){if(mutex){Lock lock(mutex);mixer.playing=false;}}
void AudioOpenAL::pauseGameMusic(bool status){if(mutex){Lock lock(mutex);mixer.paused=status;}}
void AudioOpenAL::setMusicMode(SoundType value) {
    if(!mutex || (value!=MusicGame && value!=MusicMenu))return;
    Lock lock(mutex);
    if(mixer.mode!=value && value==MusicMenu)mixer.musicCursor[1]=0;
    mixer.mode=value;mixer.playing=true;mixer.paused=Global::getInstance()->game_pause;
}
void AudioOpenAL::setMusicVolume(float value){if(mutex){Lock lock(mutex);mixer.musicGain=gain(value);}}
void AudioOpenAL::setSoundVolume(float value) {
    soundGain=gain(value);
    if(!streamReady) return;
    const uint64_t now=timer_ms_gettime64();
    for(const auto& voice:voices) {
        if(voice.endsAt<=now) continue;
        AICA_CMDSTR_CHANNEL(packet,command,channel);
        command->cmd=AICA_CMD_CHAN;
        command->timestamp=0;
        command->size=AICA_CMDSTR_CHANNEL_SIZE;
        command->cmd_id=voice.channel;
        channel->cmd=AICA_CH_CMD_UPDATE | AICA_CH_UPDATE_SET_VOL;
        channel->vol=effectVolume(soundGain,effects[voice.type].level);
        snd_sh4_to_aica(packet,command->size);
    }
}
void AudioOpenAL::setMusicIndex(int index) {
    Audio::setMusicIndex(index);
    if(mutex){Lock lock(mutex);mixer.musicCursor[0]=0;}
}
