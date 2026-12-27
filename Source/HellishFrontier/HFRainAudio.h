#pragma once

#include <cstdint>

// Streaming stereo PCM. State carries across blocks, including partial impacts.
// Distances and listener orientation are handled outside the audio generator.
class FHFRainAudio
{
    std::uint32_t Seed = 0x53117u;
    float Air = 0.f, Low = 0.f;
    float Metal = 0.f, LastMetal = 0.f, Excitation = 0.f;
    float Near[2]{}, Intensity[2]{}, Gain[2]{};

    float Random()
    {
        Seed ^= Seed << 13;
        Seed ^= Seed >> 17;
        Seed ^= Seed << 5;
        return static_cast<float>(Seed >> 8) / 16777216.f;
    }

public:
    static constexpr int SampleRate = 24000;
    static constexpr int Channels = 2;
    static constexpr int BlockFrames = SampleRate / 10;

    // Hood is proximity in [0,1]. Pan ranges from -1 (left) to +1 (right).
    void Render(std::int16_t* Output, int Frames, float Hood, float Pan)
    {
        const float Target[] = {Hood*(.7f-.55f*Pan), Hood*(.7f+.55f*Pan)};
        for (int Frame=0; Frame<Frames; ++Frame)
        {
            Air += .22f*(2.f*Random()-1.f-Air);
            Low += .026f*(Air-Low);
            // Short, damped sheet-metal response to irregular noise impulses.
            if (Random() < 15.f/SampleRate) Excitation = .003f+.009f*Random();
            Excitation *= .95f;
            const float Position = 1.919f*Metal-.983f*LastMetal + Excitation*(2.f*Random()-1.f);
            LastMetal = Metal;
            Metal = Position;
            for (int Ear=0; Ear<Channels; ++Ear)
            {
                Near[Ear] += .58f*(2.f*Random()-1.f-Near[Ear]);
                if (Random()<113.f/SampleRate) Intensity[Ear] = .021f+.064f*Random();
                Intensity[Ear] *= .991f;
                Gain[Ear] += .001f*(Target[Ear]-Gain[Ear]);
                const float Level = .045f*(Air-Low) + Near[Ear]*(.022f+Intensity[Ear])
                    + Metal*Gain[Ear];
                *Output++ = static_cast<std::int16_t>(32767.f *
                    (Level < -1.f ? -1.f : Level > 1.f ? 1.f : Level));
            }
        }
    }
};
