#include "HFAudio.h"

#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

namespace HFAudio
{
    namespace
    {
        constexpr int32 HeaderBytes = 44;
        constexpr int32 SampleRate = 44100;

        uint32 ReadLittleEndian(const uint8* Data)
        {
            return uint32(Data[0]) | (uint32(Data[1]) << 8) |
                (uint32(Data[2]) << 16) | (uint32(Data[3]) << 24);
        }

        // Only accept the fixed mono PCM16 layout written by Art/effects.py.
        bool ValidClip(const TArray<uint8>& Bytes)
        {
            if (Bytes.Num() <= HeaderBytes || Bytes.Num() % 2 != 0) return false;
            const uint8* Data = Bytes.GetData();
            return FMemory::Memcmp(Data, "RIFF", 4) == 0 &&
                ReadLittleEndian(Data + 4) == uint32(Bytes.Num() - 8) &&
                FMemory::Memcmp(Data + 8, "WAVEfmt ", 8) == 0 &&
                ReadLittleEndian(Data + 16) == 16 &&
                ReadLittleEndian(Data + 20) == 0x00010001 && // PCM, one channel
                ReadLittleEndian(Data + 24) == SampleRate &&
                ReadLittleEndian(Data + 28) == SampleRate * 2 &&
                ReadLittleEndian(Data + 32) == 0x00100002 && // Two bytes per sample, 16 bits
                FMemory::Memcmp(Data + 36, "data", 4) == 0 &&
                ReadLittleEndian(Data + 40) == uint32(Bytes.Num() - HeaderBytes);
        }

        TArray<uint8> ReadClip(const TCHAR* Name)
        {
            TArray<uint8> Bytes;
            const FString File = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("AudioPCM"), Name);
            if (!FFileHelper::LoadFileToArray(Bytes, *File) || !ValidClip(Bytes))
            {
                UE_LOG(LogTemp, Warning, TEXT("Audio PCM ausente ou incompatível: %s"), *File);
                Bytes.Reset();
            }
            return Bytes;
        }

        const TArray<uint8>& Clip(ECue Cue)
        {
            static const TArray<uint8> Shot = ReadClip(TEXT("Shot.wav"));
            static const TArray<uint8> Hit = ReadClip(TEXT("Hit.wav"));
            static const TArray<uint8> Reload = ReadClip(TEXT("Reload.wav"));
            return Cue == ECue::Shot ? Shot : (Cue == ECue::Hit ? Hit : Reload);
        }
    }

    void Preload()
    {
        // All three clips are cached on the first call, before the first input.
        Clip(ECue::Shot);
    }

    void Play(const UObject* WorldContext, ECue Cue)
    {
        const TArray<uint8>& Bytes = Clip(Cue);
        if (Bytes.IsEmpty()) return;

        // A separate FIFO per voice lets rapid shots and impacts overlap.
        const int32 Count = Bytes.Num() - HeaderBytes;
        const float Seconds = static_cast<float>(Count) / (2.f * SampleRate);
        USoundWaveProcedural* Voice = NewObject<USoundWaveProcedural>();
        Voice->SetSampleRate(SampleRate);
        Voice->NumChannels = 1;
        Voice->Duration = Seconds;
        Voice->bLooping = false;
        Voice->QueueAudio(Bytes.GetData() + HeaderBytes, Count);
        const float Volume = Cue == ECue::Reload ? .44f : .65f;
        UAudioComponent* Playing = UGameplayStatics::SpawnSound2D(
            WorldContext, Voice, Volume, 1.f, 0.f, nullptr, false, true);
        // A procedural stream may return silence forever after draining its FIFO.
        // The component is auto-destroyed when this scheduled stop completes.
        if (Playing) Playing->StopDelayed(Seconds + .05f);
    }
}
