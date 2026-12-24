
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-overflow"
#endif

#include <wchar.h>
#include <stdlib.h>

// mingw32 static link can't resolve wcsrtombs; miniaudio only needs it for wide paths
static size_t ma_wcsrtombs_shim(char* dst, const wchar_t** src, size_t len, mbstate_t*)
{
    return wcstombs(dst, *src, len);
}
#define wcsrtombs ma_wcsrtombs_shim

#include "stb_vorbis.c"   // from miniaudio's extras/ folder
#undef L
#undef C
#undef R                  // stb_vorbis leaks these macros

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
#include "audio.h"
#include <list>

static ma_engine g_engine;
static bool g_audioReady = false;

static ma_sound    g_ch[kChannels];
static bool        g_chUsed[kChannels] = {};
static std::string g_chPath[kChannels];

bool AudioInit()
{
    g_audioReady = (ma_engine_init(nullptr, &g_engine) == MA_SUCCESS);
    if(g_audioReady)
	{
		ma_engine_listener_set_world_up(&g_engine, 0, 0, -1, 0);
		return true;
	}
	return false;
}

struct Voice { ma_sound snd; const void* owner = nullptr; };
static std::list<Voice> g_voices;   // list: addresses stay stable

void StopVoice(const void* owner)
{
    for(auto it = g_voices.begin(); it != g_voices.end();)
    {
        if(it->owner == owner) { ma_sound_uninit(&it->snd); it = g_voices.erase(it); }
        else ++it;
    }
}

void PlayVoice(const std::string& path, const void* owner)
{
    if(!g_audioReady) return;
    if(owner) StopVoice(owner);              // overwrite only this owner's sound

    g_voices.emplace_back();
    Voice& v = g_voices.back();
    v.owner = owner;
    if(ma_sound_init_from_file(&g_engine, path.c_str(), MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION,
                               nullptr, nullptr, &v.snd) != MA_SUCCESS)
    { g_voices.pop_back(); return; }
    ma_sound_start(&v.snd);
}

void AudioUpdate()
{
    for(auto it = g_voices.begin(); it != g_voices.end();)
    {
        if(ma_sound_at_end(&it->snd)) { ma_sound_uninit(&it->snd); it = g_voices.erase(it); }
        else ++it;
    }
}


void StopChannel(int channel)
{
    if (channel < 0 || channel >= kChannels || !g_chUsed[channel]) return;
    ma_sound_uninit(&g_ch[channel]);  // stops playback and frees it
    g_chUsed[channel] = false;
	g_chPath[channel].clear();
}

int FindFreeChannel(int first)
{
    for (int i = first; i < kChannels; ++i)
        if (!IsChannelBusy(i)) return i;
    return -1;
}

void PlayAudio(std::string path, int channel, bool loop, bool isMusic)
{
    if (!g_audioReady) return;
    if (channel == CH_AUTO)
    {
        channel = FindFreeChannel();
        if (channel < 0) return;   // pool full: drop the sound
    }
    if (channel < 0 || channel >= kChannels) return;
	
    StopChannel(channel);             // overwrite whatever is there

	ma_uint32 flags = (isMusic ? MA_SOUND_FLAG_STREAM : MA_SOUND_FLAG_DECODE)
					| MA_SOUND_FLAG_NO_SPATIALIZATION;

    if(ma_sound_init_from_file(&g_engine, path.c_str(),
    flags, // MA_SOUND_FLAG_STREAM for music
    nullptr, nullptr, &g_ch[channel]) != MA_SUCCESS)
        return;

    g_chUsed[channel] = true;
	g_chPath[channel] = path;
    ma_sound_set_looping(&g_ch[channel], loop ? MA_TRUE : MA_FALSE);
    ma_sound_start(&g_ch[channel]);
}

void AudioShutdown()
{
	for(auto& v : g_voices) ma_sound_uninit(&v.snd);
		g_voices.clear();
    for(int i = 0; i < kChannels; ++i) 
		StopChannel(i);
    if(g_audioReady) 
	{ 
		ma_engine_uninit(&g_engine); 
		g_audioReady = false; 
	}
}

bool IsChannelBusy(int channel)
{
    if (channel < 0 || channel >= kChannels || !g_chUsed[channel]) return false;
    return ma_sound_is_playing(&g_ch[channel]) == MA_TRUE;
}

const std::string& GetChannelPath(int channel)
{
    static const std::string kEmpty;
    if (channel < 0 || channel >= kChannels || !g_chUsed[channel]) return kEmpty;
    return g_chPath[channel];
}

void AudioSetListener(float x, float y, float z, float fx, float fy, float fz)
{
    if(!g_audioReady) return;
    ma_engine_listener_set_position(&g_engine, 0, x, y, z);
    ma_engine_listener_set_direction(&g_engine, 0, fx, fy, fz);   // where the camera faces
    ma_engine_listener_set_world_up(&g_engine, 0, 0, 1, 0);
}

void PlayVoice3D(const std::string& path, float x, float y, float z,
                 const void* owner, float minDist, float maxDist)
{
    if(!g_audioReady) return;
    if(owner) StopVoice(owner);

    g_voices.emplace_back();
    Voice& v = g_voices.back();
    v.owner = owner;
    if(ma_sound_init_from_file(&g_engine, path.c_str(), MA_SOUND_FLAG_DECODE,
                               nullptr, nullptr, &v.snd) != MA_SUCCESS)
    { g_voices.pop_back(); return; }

    ma_sound_set_attenuation_model(&v.snd, ma_attenuation_model_linear);
    ma_sound_set_min_distance(&v.snd, minDist);   // full volume inside this
    ma_sound_set_max_distance(&v.snd, maxDist);   // silent beyond this
    ma_sound_set_position(&v.snd, x, y, z);       // set before start to avoid a pop
    ma_sound_start(&v.snd);
}

void SetVoicePosition(const void* owner, float x, float y, float z)
{
    for(auto& v : g_voices)
        if(v.owner == owner) ma_sound_set_position(&v.snd, x, y, z);
}