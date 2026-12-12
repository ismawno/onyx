#pragma once

#ifndef ONYX_ENABLE_AUDIO
#    error "[ONYX] To include this file, the corresponding feature must be enabled in CMake with ONYX_ENABLE_AUDIO"
#endif

#include "onyx/core.hpp"
#include "onyx/handle.hpp"
#include "tkit/utils/optional.hpp"

namespace Onyx
{
struct AudioData
{
    void *Data;
    u64 FrameCount;
};

using AudioFlags = u8;
enum AudioFlagBit : AudioFlags
{
    AudioFlag_Spatialization = 1U << 0,
    AudioFlag_Loop = 1U << 1,
};

enum AudioDeviceEvent : u8
{
    AudioDeviceEvent_Started,
    AudioDeviceEvent_Stopped,
    AudioDeviceEvent_Rerouted,
    AudioDeviceEvent_InterruptionBegan,
    AudioDeviceEvent_InterruptionEnded,
};

using AudioEndCallback = TKit::TierFunction<void()>;
using AudioProcessorCallback = TKit::TierFunction<void(f32 *, u32, u32)>;
using AudioDeviceCallback = TKit::TierFunction<void(AudioDeviceEvent)>;
using AudioSourceCallback = TKit::TierFunction<u32(f32 *, u32, u32)>;
using AudioSeekCallback = TKit::TierFunction<bool(u64)>;
using AudioCursorCallback = TKit::TierFunction<TKit::Optional<u64>()>;
using AudioLengthCallback = TKit::TierFunction<TKit::Optional<u64>()>;

struct CustomAudioSpecs
{
    AudioSeekCallback SeekCallback = nullptr;
    AudioCursorCallback CursorCallback = nullptr;
    AudioLengthCallback LengthCallback = nullptr;
    // will be set to engine defaults if zero
    u32 Channels = 0;
    u32 SampleRate = 0;
    //
    AudioFlags Flags = 0;
};

u32 Audio_GetChannels();
u32 Audio_GetSampleRate();

// indicates whether audio initialization succeded. if false is returned, calling Audio_* is undefined behaviour. if
// true, Audio_* functions can be used reliably even if audio itself is not available (meaning a null backend is being
// used)
bool Audio_IsHealthy();
// indicates whether audio itself is available, meaning a null backend is not being used. if false, check
// Audio_IsHealthy() to ensure Audio_* functions are reliable
bool Audio_IsAvailable();
void Audio_SetDeviceCallback(AudioDeviceCallback &&cbk);
ONYX_NO_DISCARD Result<> Audio_SetMasterProcessor(AudioProcessorCallback &&cbk);

f32 Audio_GetVolume();
void Audio_SetVolume(f32 volume);

ONYX_NO_DISCARD Result<Audio> Audio_Create(const AudioData &data, AudioFlags flags = 0);
// audio stream path
ONYX_NO_DISCARD Result<Audio> Audio_Create(const TKit::TierPath &filepath, AudioFlags flags = 0);
ONYX_NO_DISCARD Result<Audio> Audio_Create(AudioSourceCallback &&sourceCallback, CustomAudioSpecs &&specs = {});

void Audio_Destroy(Audio audio);

ONYX_NO_DISCARD Result<> Audio_Play(const TKit::TierPath &filepath);

ONYX_NO_DISCARD Result<> Audio_Play(Audio audio);
ONYX_NO_DISCARD Result<> Audio_PlayFrom(Audio audio, u64 frame);
ONYX_NO_DISCARD inline Result<> Audio_PlayFromBeginning(const Audio audio)
{
    return Audio_PlayFrom(audio, 0);
}

ONYX_NO_DISCARD Result<> Audio_Stop(Audio audio);

f32 Audio_GetVolume(Audio audio);
f32 Audio_GetPitch(Audio audio);
f32 Audio_GetPan(Audio audio);

void Audio_SetVolume(Audio audio, f32 volume);
void Audio_SetPitch(Audio audio, f32 pitch);
void Audio_SetPan(Audio audio, f32 pan);

bool Audio_IsPlaying(Audio audio);
bool Audio_IsLooping(Audio audio);
void Audio_EnableLooping(Audio audio, bool loop = true);

ONYX_NO_DISCARD Result<> Audio_SetAudioThreadEndCallback(Audio audio, AudioEndCallback &&cbk);
ONYX_NO_DISCARD Result<> Audio_SetMainThreadEndCallback(Audio audio, AudioEndCallback &&cbk);

ONYX_NO_DISCARD Result<> Audio_SetProcessorCallback(Audio audio, AudioProcessorCallback &&cbk);

u64 Audio_GetFrameCount(Audio audio);
ONYX_NO_DISCARD Result<> Audio_SeekFrame(Audio audio, u64 frame);

ONYX_NO_DISCARD Result<AudioData> Audio_LoadData(const TKit::TierPath &filepath);
void Audio_UnloadData(const AudioData &data);

template <Dimension D> f32v<D> Audio_GetPosition(Audio audio);
template <Dimension D> f32v<D> Audio_GetVelocity(Audio audio);

template <Dimension D> void Audio_SetPosition(Audio audio, const f32v<D> &position);
template <Dimension D> void Audio_SetVelocity(Audio audio, const f32v<D> &velocity);

bool Listener_IsEnabled(u32 index);
void Listener_Enable(u32 index, bool enable = true);

template <Dimension D> f32v<D> Listener_GetPosition(u32 index);
template <Dimension D> f32v<D> Listener_GetVelocity(u32 index);

template <Dimension D> void Listener_SetPosition(u32 index, const f32v<D> &position);
template <Dimension D> void Listener_SetVelocity(u32 index, const f32v<D> &velocity);

f32v3 Listener_GetWorldUp(u32 index);
f32v3 Listener_GetDirection(u32 index);

void Listener_SetWorldUp(u32 index, const f32v3 &up);
void Listener_SetDirection(u32 index, const f32v3 &direction);
} // namespace Onyx
