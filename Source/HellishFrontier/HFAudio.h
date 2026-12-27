#pragma once

class UObject;

namespace HFAudio
{
    enum class ECue { Shot, Hit, Reload };

    void Preload();
    void Play(const UObject* WorldContext, ECue Cue);
}
