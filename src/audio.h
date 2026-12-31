#pragma once
#include <string>
#include <list>

constexpr int kChannels = 16;

enum AudioChannel : int
{
    CH_AUTO     = -1, // pick any free SFX channel
    CH_MUSIC    = 0,
    CH_CREATURE = 1,  // mello scared/die voices: new one overwrites old
    CH_ROAR     = 2,  // mint roars
	CH_ATMOSPHERE = 3,
	CH_GUI = 4,
    CH_FIRST_SFX = 5  // 5..15 is the auto pool
};

bool AudioInit();
void AudioShutdown();
void PlayAudio(std::string path, int channel = CH_AUTO, bool loop = false, bool isMusic = false);
void StopChannel(int channel);
bool IsChannelBusy(int channel);
int  FindFreeChannel(int first = CH_FIRST_SFX);
const std::string& GetChannelPath(int channel);

void PlayVoice(const std::string& path, const void* owner = nullptr);
void StopVoice(const void* owner);
void AudioUpdate(); 

void AudioSetListener(float x, float y, float z, float fx, float fy, float fz);
void PlayVoice3D(const std::string& path, float x, float y, float z,
                 const void* owner = nullptr, float minDist = 400.f, float maxDist = 10000.f);
void SetVoicePosition(const void* owner, float x, float y, float z);