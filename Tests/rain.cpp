#include "../Source/HellishFrontier/HFRainAudio.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>

int main()
{
    using Audio = FHFRainAudio;
    using Block = std::array<std::int16_t,Audio::BlockFrames*Audio::Channels>;
    Audio Street, TruckLeft, TruckRight, Split;
    Block Far{}, Left{}, Right{}, Parts{};
    double Background = 0, Closer = 0, Opposite = 0;
    for (int N=0; N<120; ++N)
    {
        Street.Render(Far.data(),Audio::BlockFrames,0,0);
        TruckLeft.Render(Left.data(),Audio::BlockFrames,1,-1);
        TruckRight.Render(Right.data(),Audio::BlockFrames,1,1);
        Split.Render(Parts.data(),137,1,-1);
        Split.Render(Parts.data()+274,Audio::BlockFrames-137,1,-1);
        assert(Parts==Left);
        for (unsigned I=0; I<Far.size(); ++I)
        {
            assert(std::abs(Left[I]) < 32500 && std::abs(Right[I]) < 32500);
            const double Ambient = Far[I]/32768.;
            const double Close = ((I%2 ? Right : Left)[I]-Far[I])/32768.;
            const double Other = ((I%2 ? Left : Right)[I]-Far[I])/32768.;
            Background += Ambient*Ambient;
            Closer += Close*Close;
            Opposite += Other*Other;
        }
    }
    const double Frames = 120.*Far.size();
    const double Rms = std::sqrt(Background/Frames);
    assert(.005 < Rms && Rms < .05);
    assert(Closer>20*Opposite && Closer>0 && Closer<2*Background);
    std::printf("OK: 12 seconds stereo, RMS %.5f / hood %.5f, stable across blocks, no clipping.\n",
                Rms, std::sqrt(Closer/Frames));
}
