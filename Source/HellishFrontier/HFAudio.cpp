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

        // Only accept the fixed mono PCM16 layout shared by the effects and the instructor.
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
            static const TArray<uint8> Library[] = {
                ReadClip(TEXT("Shot.wav")), ReadClip(TEXT("Hit.wav")),
                ReadClip(TEXT("Reload07.wav")), ReadClip(TEXT("Reload09.wav")), ReadClip(TEXT("Reload12.wav")),
                ReadClip(TEXT("ThreadOn.wav")), ReadClip(TEXT("ThreadOff.wav")),
                ReadClip(TEXT("Thunder.wav")), ReadClip(TEXT("Clear.wav")), ReadClip(TEXT("Final.wav")),
                ReadClip(TEXT("Retry.wav")), ReadClip(TEXT("Brief0.wav")), ReadClip(TEXT("Brief1.wav")),
                ReadClip(TEXT("Brief2.wav")), ReadClip(TEXT("Brief3.wav")), ReadClip(TEXT("Brief4.wav")),
                ReadClip(TEXT("Brief5.wav")), ReadClip(TEXT("Brief6.wav")),
                ReadClip(TEXT("Shot07.wav")), ReadClip(TEXT("Shot09.wav")), ReadClip(TEXT("Shot12.wav")),
                ReadClip(TEXT("StepStone1.wav")), ReadClip(TEXT("StepStone2.wav")),
                ReadClip(TEXT("StepWet1.wav")), ReadClip(TEXT("StepWet2.wav")),
                ReadClip(TEXT("StepWood1.wav")), ReadClip(TEXT("StepWood2.wav")),
                ReadClip(TEXT("StepDirt1.wav")), ReadClip(TEXT("StepDirt2.wav")), ReadClip(TEXT("Slide.wav")),
                ReadClip(TEXT("ImpactStone.wav")), ReadClip(TEXT("ImpactMetal.wav")),
                ReadClip(TEXT("ImpactGlass.wav")), ReadClip(TEXT("ImpactWood.wav")),
                ReadClip(TEXT("ImpactLeaf.wav")), ReadClip(TEXT("ImpactEarth.wav")),
                ReadClip(TEXT("ImpactRubber.wav")), ReadClip(TEXT("ImpactCloth.wav")),
                ReadClip(TEXT("ImpactWater.wav")), ReadClip(TEXT("RainEaves.wav")),
                ReadClip(TEXT("RainLeaves.wav")), ReadClip(TEXT("TireLeak.wav")),
                ReadClip(TEXT("GlassBreak.wav")), ReadClip(TEXT("KnifeSwing.wav")),
                ReadClip(TEXT("Medkit.wav")), ReadClip(TEXT("ArmorHit.wav")),
                ReadClip(TEXT("GrenadeThrow.wav")), ReadClip(TEXT("GrenadeBlast.wav")),
                ReadClip(TEXT("GrenadeBounce.wav"))
            };
            static_assert(UE_ARRAY_COUNT(Library) == static_cast<int32>(ECue::Count));
            return Library[static_cast<int32>(Cue)];
        }
    }

    void Preload()
    {
        // All clips are cached on the first call, before the first input.
        Clip(ECue::Shot);
    }

    USoundWaveProcedural* UpdateLoop(UAudioComponent* Channel, USoundWaveProcedural* Wave,
                                    ECue Cue, float Volume)
    {
        if (!Channel) return nullptr;
        if (Volume<=.001f)
        {
            if (Wave)
            {
                Channel->Stop();
                Channel->SetSound(nullptr);
            }
            return nullptr;
        }
        const auto& Bytes=Clip(Cue);
        if (Bytes.IsEmpty()) return nullptr;
        const bool bStart=Wave==nullptr;
        if (bStart)
        {
            Wave=NewObject<USoundWaveProcedural>(Channel);
            Wave->SetSampleRate(SampleRate);
            Wave->NumChannels=1;
            Wave->Duration=INDEFINITELY_LOOPING_DURATION;
            Wave->bLooping=false;
            Channel->SetSound(Wave);
        }
        // Feed complete seamless cycles from the game thread whenever the
        // FIFO drops below 250 ms. No timer or audio-thread UObject access.
        if (Wave->GetAvailableAudioByteCount()<SampleRate/2)
            Wave->QueueAudio(Bytes.GetData()+HeaderBytes,Bytes.Num()-HeaderBytes);
        Channel->SetVolumeMultiplier(Volume);
        if (bStart) Channel->Play();
        return Wave;
    }

    UAudioComponent* Play(const UObject* WorldContext, ECue Cue, float Volume, float Pitch,
                          const FVector* Location, USoundAttenuation* Attenuation)
    {
        const TArray<uint8>& Bytes = Clip(Cue);
        if (Bytes.IsEmpty() || Volume<=0.f || Pitch<=0.f) return nullptr;

        // A separate FIFO per voice lets rapid shots and impacts overlap.
        const int32 Count = Bytes.Num() - HeaderBytes;
        const float Seconds = static_cast<float>(Count) / (2.f * SampleRate);
        USoundWaveProcedural* Voice = NewObject<USoundWaveProcedural>();
        Voice->SetSampleRate(SampleRate);
        Voice->NumChannels = 1;
        Voice->Duration = Seconds;
        Voice->bLooping = false;
        Voice->QueueAudio(Bytes.GetData() + HeaderBytes, Count);
        UAudioComponent* Playing = Location ? UGameplayStatics::SpawnSoundAtLocation(
            WorldContext, Voice, *Location, FRotator::ZeroRotator, Volume, Pitch, 0.f, Attenuation) :
            UGameplayStatics::SpawnSound2D(WorldContext, Voice, Volume, Pitch, 0.f, nullptr, false, true);
        // A procedural stream may return silence forever after draining its FIFO.
        // The component is auto-destroyed when this scheduled stop completes.
        if (Playing) Playing->StopDelayed(Seconds/Pitch + .05f);
        return Playing;
    }
}
