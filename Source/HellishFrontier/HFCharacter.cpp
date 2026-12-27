#include "HFCharacter.h"
#include "HFCareer.h"
#include "HFCampus.h"
#include "InputCoreTypes.h"
#include "HFGameMode.h"
#include "HFImpacts.h"
#include "Components/AudioComponent.h"
#include "HFWeather.h"

#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundAttenuation.h"

namespace
{
    const FVector HipPosition(2, 14, -6.9);
    const FRotator HipRotation(0, -6, 0);
    const FString CareerSlot(TEXT("SerraDoSino_Training"));
    const TCHAR* GunModel[] = {TEXT("Body07"),TEXT("Body09"),TEXT("Body12")};
    const TCHAR* MagModel[] = {TEXT("Mag07"),TEXT("Mag09"),TEXT("Mag12")};
    const TCHAR* GunLabel[] = {TEXT("Carabina"),TEXT("Submetralhadora"),TEXT("Fuzil de precisão")};
    constexpr float Muzzles[] = {70.f,57.f,91.f};
    constexpr HFAudio::ECue Reports[] = {
        HFAudio::ECue::Shot07,HFAudio::ECue::Shot09,HFAudio::ECue::Shot12
    };
    constexpr HFAudio::ECue ReloadCues[] = {
        HFAudio::ECue::Reload07,HFAudio::ECue::Reload09,HFAudio::ECue::Reload12
    };
    // The split meshes have the same local origin as the full weapon. The
    // Blender X-axis tilt becomes pitch in Unreal, in right-handed art space.
    const FVector MagCenters[] = {FVector(30.2,0,-21.2),FVector(27.63,0,-23.85),FVector(28.3,0,-21.6)};
    constexpr float MagTilts[] = {.240f,-.055f,.160f};
    const FVector Handguard(42.5,0,-9.7);
    enum EBlastLayer : int32 { HotGas, Smoke, Sparks, LayerCount };
    constexpr int32 LayerSizes[]={9,19,40};
    static_assert(UE_ARRAY_COUNT(LayerSizes)==LayerCount);

    void PivotPart(UStaticMeshComponent* Part, const FVector& Rest, const FVector& Position,
                   const FQuat& Rotation)
    {
        Part->SetRelativeLocationAndRotation(Position-Rotation.RotateVector(Rest),Rotation);
    }

    UStaticMesh* LoadGun(const TCHAR* Name)
    {
        const FString Asset = FString::Printf(TEXT("/Game/Serra/V03/SM_%s.SM_%s"),Name,Name);
        return LoadObject<UStaticMesh>(nullptr,*Asset);
    }
}

AHFCharacter::AHFCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);
    bUseControllerRotationYaw = true;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("View"));
    Camera->SetupAttachment(GetCapsuleComponent());
    Camera->SetRelativeLocation(FVector(0, 0, 76));
    Camera->bUsePawnControlRotation = true;
    Camera->SetFieldOfView(88.f);

    const auto ViewPart=[this](const TCHAR* Name,USceneComponent* Parent)
    {
        auto* Part=CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));
        Part->SetupAttachment(Parent);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetOnlyOwnerSee(true);
        Part->SetCastShadow(false);
        return Part;
    };
    Carbine=ViewPart(TEXT("Carbine"),Camera);
    Carbine->SetRelativeLocationAndRotation(HipPosition, HipRotation);
    Magazine=ViewPart(TEXT("Magazine"),Carbine);
    Support=ViewPart(TEXT("Support"),Carbine);
    Grip=ViewPart(TEXT("Grip"),Carbine);
    Suppressor=ViewPart(TEXT("Suppressor"),Carbine);
    Blade=ViewPart(TEXT("Blade"),Camera);
    MedicalGrip=ViewPart(TEXT("MedicalGrip"),Camera);
    GearBackdrop=ViewPart(TEXT("GearBackdrop"),Camera);
    Gear.Add(ViewPart(TEXT("Vest"),Camera));
    Gear.Add(ViewPart(TEXT("Knife"),Camera));
    Gear.Add(ViewPart(TEXT("Medkit"),Camera));
    Gear.Add(ViewPart(TEXT("Grenade"),Camera));
    GrenadeHand=ViewPart(TEXT("GrenadeHand"),Camera);
    ThrowHand=ViewPart(TEXT("ThrowHand"),Camera);
    Projectile=ViewPart(TEXT("ThrownGrenade"),GetRootComponent());
    Projectile->SetAbsolute(true,true,true);
    BurstLight=CreateDefaultSubobject<UPointLightComponent>(TEXT("GrenadeFlash"));
    BurstLight->SetupAttachment(GetRootComponent());
    BurstLight->SetAbsolute(true,true,true);
    BurstLight->SetAttenuationRadius(780.f);
    BurstLight->SetLightColor(FLinearColor(1.f,.42f,.13f));
    BurstLight->SetCastShadow(false);
    BurstLight->SetVisibility(false);

    Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleFlash"));
    Flash->SetupAttachment(Carbine);
    Flash->SetRelativeLocation(FVector(71, 0, -9.7));
    Flash->SetAttenuationRadius(250.f);
    Flash->SetLightColor(FLinearColor(1.f, 0.45f, 0.1f));
    Flash->SetCastShadow(false);
    Flash->SetIntensity(3600.f);
    Flash->SetVisibility(false);
}

void AHFCharacter::BeginPlay()
{
    Super::BeginPlay();
    HFAudio::Preload();
    // HFTraining is the sole source of motion and contact rules in both builds.
    GetCharacterMovement()->DisableMovement();
    GetCharacterMovement()->SetComponentTickEnabled(false);
    SetActorEnableCollision(false);
    Suppressor->SetStaticMesh(LoadGun(TEXT("Silencer_Threaded")));
    Support->SetStaticMesh(LoadGun(TEXT("Support")));
    Grip->SetStaticMesh(LoadGun(TEXT("Grip")));
    MedicalGrip->SetStaticMesh(Grip->GetStaticMesh());
    Blade->SetStaticMesh(LoadGun(TEXT("KnifeHand")));
    GearBackdrop->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    GearBackdrop->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Serra/V03/M_Ferro.M_Ferro")));
    GearBackdrop->SetRelativeTransform(FTransform(FQuat::Identity,FVector(41,0,0),FVector(.01,1.6,1.6)));
    GearBackdrop->SetVisibility(false);
    Gear[0]->SetStaticMesh(LoadGun(TEXT("Vest")));
    Gear[1]->SetStaticMesh(LoadGun(TEXT("Knife")));
    Gear[2]->SetStaticMesh(LoadGun(TEXT("Medkit")));
    Gear[3]->SetStaticMesh(LoadGun(TEXT("Grenade")));
    SetupGrenade();
    for (auto& Part:Gear) Part->SetVisibility(false);
    if (UGameplayStatics::DoesSaveGameExist(CareerSlot,0))
        Career = Cast<UHFCareer>(UGameplayStatics::LoadGameFromSlot(CareerSlot,0));
    const bool bUpgradeKit=Career && Career->KitVersion<2;
    if (!Career) Career = NewObject<UHFCareer>(this);
    Career->Initialize();
    Session.Equip(Career->Gun,Career->Optic,Career->bSuppressor);
    Session.SetKit(Career->Kit);
    if (bUpgradeKit) SaveProgress();
    BeginStage(FHFTraining::Arsenal);
}

void AHFCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("HFForward", this, &AHFCharacter::Forward);
    Input->BindAxis("HFStrafe", this, &AHFCharacter::Strafe);
    Input->BindAxis("HFTurn", this, &AHFCharacter::Turn);
    Input->BindAxis("HFLook", this, &AHFCharacter::Look);
    Input->BindAction("HFJump", IE_Pressed, this, &AHFCharacter::StartJump);
    Input->BindAction("HFSprint", IE_Pressed, this, &AHFCharacter::StartSprint);
    Input->BindAction("HFSprint", IE_Released, this, &AHFCharacter::EndSprint);
    Input->BindAction("HFAim", IE_Pressed, this, &AHFCharacter::StartAim);
    Input->BindAction("HFAim", IE_Released, this, &AHFCharacter::EndAim);
    Input->BindAction("HFZoomIn", IE_Pressed, this, &AHFCharacter::ZoomIn);
    Input->BindAction("HFZoomOut", IE_Pressed, this, &AHFCharacter::ZoomOut);
    Input->BindAction("HFFire", IE_Pressed, this, &AHFCharacter::StartFire);
    Input->BindAction("HFFire", IE_Released, this, &AHFCharacter::EndFire);
    Input->BindAction("HFReload", IE_Pressed, this, &AHFCharacter::BeginReload);
    Input->BindAction("HFExplore", IE_Pressed, this, &AHFCharacter::ToggleExplore);
    Input->BindAction("HFRain", IE_Pressed, this, &AHFCharacter::ToggleRain);
    Input->BindAction("HFRetry", IE_Pressed, this, &AHFCharacter::RestartRun);
    Input->BindAction("HFVillage", IE_Pressed, this, &AHFCharacter::Village);
    Input->BindAction("HFRange", IE_Pressed, this, &AHFCharacter::Range);
    Input->BindAction("HFUrban", IE_Pressed, this, &AHFCharacter::Urban);
    Input->BindAction("HFCourse", IE_Pressed, this, &AHFCharacter::Course);
    Input->BindAction("HFPrecision", IE_Pressed, this, &AHFCharacter::Precision);
    Input->BindAction("HFRobots", IE_Pressed, this, &AHFCharacter::Robots);
    Input->BindAction("HFWorkshop", IE_Pressed, this, &AHFCharacter::Workshop);
    Input->BindKey(EKeys::M,IE_Pressed,this,&AHFCharacter::ToggleMap);
    Input->BindKey(EKeys::I,IE_Pressed,this,&AHFCharacter::ToggleGear);
    Input->BindKey(EKeys::Z,IE_Pressed,this,&AHFCharacter::ToggleVest);
    Input->BindKey(EKeys::N,IE_Pressed,this,&AHFCharacter::ToggleKnife);
    Input->BindKey(EKeys::J,IE_Pressed,this,&AHFCharacter::ToggleMedkit);
    Input->BindKey(EKeys::K,IE_Pressed,this,&AHFCharacter::ToggleGrenade);
    Input->BindKey(EKeys::T,IE_Pressed,this,&AHFCharacter::StartThrow);
    Input->BindKey(EKeys::Q,IE_Pressed,this,&AHFCharacter::StartKnife);
    Input->BindKey(EKeys::X,IE_Pressed,this,&AHFCharacter::StartHeal);
    Input->BindKey(EKeys::Eight,IE_Pressed,this,&AHFCharacter::Plaza);
    Input->BindAction("HFNext", IE_Pressed, this, &AHFCharacter::NextStage);
    Input->BindAction("HFWeather", IE_Pressed, this, &AHFCharacter::NextLight);
    Input->BindAction("HFHelp", IE_Pressed, this, &AHFCharacter::ShowHelp);
    Input->BindAction("HFSlide", IE_Pressed, this, &AHFCharacter::Slide);
    Input->BindAction("HFUse", IE_Pressed, this, &AHFCharacter::UseDoor);
    Input->BindAction("HFWeapon", IE_Pressed, this, &AHFCharacter::NextWeapon);
    Input->BindAction("HFOptic", IE_Pressed, this, &AHFCharacter::NextOptic);
    Input->BindAction("HFSuppressor", IE_Pressed, this, &AHFCharacter::ToggleSuppressor);
}

void AHFCharacter::PlayVoice(HFAudio::ECue Cue)
{
    if (Instructor.IsValid()) Instructor->Stop();
    Instructor=HFAudio::Play(this,Cue,.86f);
}

void AHFCharacter::SaveProgress()
{
    Career->Gun=Session.Weapon;
    Career->Optic=Session.Optic;
    Career->bSuppressor=Session.Suppressed;
    Career->Kit=Session.Kit;
    bSaved=UGameplayStatics::SaveGameToSlot(Career,CareerSlot,0);
}

void AHFCharacter::RestartRun()
{
    if (auto* Mode=GetWorld()->GetAuthGameMode<AHFGameMode>()) Mode->ResetDamage();
    BeginStage(Session.Stage,Session.Exploring);
}

void AHFCharacter::BeginStage(int32 Stage, bool bTour)
{
    CloseMap();
    StopHandlingSound();
    ResetGrenade();
    Session.Begin(Stage);
    Session.Exploring=bTour;
    bTrigger=bWantsAim=bWantsSprint=bImproved=bFinalized=bHelp=false;
    EndSlideSound();
    AimAlpha=FlashLeft=CaptionTime=0.f;
    StepProgress=.5f;
    bRightFoot=bStepping=false;
    if (GetController()) GetController()->SetControlRotation(FRotator::ZeroRotator);
    SetActorRotation(FRotator::ZeroRotator);
    SyncLoadout();
    SyncPosition();
    AnimateWeapon(0.f);
    AnnounceStage();
}

void AHFCharacter::AnnounceStage()
{
    if (Instructor.IsValid()) Instructor->Stop();
    if (Session.Exploring || Session.Stage==FHFTraining::Plaza) return;
    PlayVoice(static_cast<HFAudio::ECue>(static_cast<int32>(HFAudio::ECue::Brief0)+Session.Stage));
}

void AHFCharacter::Visit(int32 Sector)
{
    if (bMap && Sector>=0 && Sector<FHFTraining::Sectors) BeginStage(Sector);
}

void AHFCharacter::CloseMap()
{
    if (!bMap && !bGear) return;
    bMap=bHelp=false;
    if (bGear)
    {
        bGear=false;
        GearBackdrop->SetVisibility(false);
        for (auto& Part:Gear)
        {
            Part->SetVisibility(false);
            Part->SetRelativeTransform(FTransform::Identity);
        }
        SyncLoadout();
    }
    if (HandlingSound.IsValid()) HandlingSound->SetPaused(false);
    if (auto* PC=Cast<APlayerController>(GetController()))
    {
        PC->bShowMouseCursor=false;
        PC->bEnableClickEvents=false;
        PC->SetInputMode(FInputModeGameOnly());
    }
}

void AHFCharacter::ToggleMap()
{
    if (bMap || bGear) { CloseMap();return; }
    OpenPanel(false);
}

void AHFCharacter::ToggleGear()
{
    if (bGear) { CloseMap();return; }
    if (bHelp || Session.Stage!=FHFTraining::Arsenal || Session.Status || Busy() ||
        Session.AttachmentLeft || Session.ReloadLeft) return;
    OpenPanel(true);
    SyncLoadout();
    PresentGear();
}

void AHFCharacter::OpenPanel(bool bEquipment)
{
    if (!bHelp) ShowHelp();
    bMap=!bEquipment;
    bGear=bEquipment;
    if (auto* PC=Cast<APlayerController>(GetController()))
    {
        PC->bShowMouseCursor=true;
        PC->bEnableClickEvents=true;
        PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    }
}

void AHFCharacter::ShowHelp()
{
    if (bMap || bGear) { CloseMap();return; }
    bHelp=!bHelp;
    if (HandlingSound.IsValid()) HandlingSound->SetPaused(bHelp);
    if (!bHelp) return;
    bTrigger=bWantsAim=bWantsSprint=false;
    EndSlideSound();
    FlashLeft=0.f;
    Flash->SetVisibility(false);
}

void AHFCharacter::FinishStage()
{
    if (!Session.Status || bFinalized) return;
    bFinalized=true;
    bTrigger=bWantsSprint=bWantsAim=bHelp=false;
    EndSlideSound();
    StopHandlingSound();
    if (Session.Status==2)
    {
        PlayVoice(HFAudio::ECue::Retry);
        return;
    }
    if (!Career || !Career->Records.IsValidIndex(Session.Stage)) return;
    const bool bAlreadyWon=Career->Graduated();
    const int32 I=Session.Stage;
    bImproved=Session.Score()>Career->Records[I];
    Career->Records[I]=FMath::Max(Career->Records[I],Session.Score());
    Career->Medals[I]=FMath::Max(Career->Medals[I],Session.Medal());
    if (Career->BestTimes[I]==0.f || Session.Seconds<Career->BestTimes[I])
        Career->BestTimes[I]=Session.Seconds;
    SaveProgress();
    PlayVoice(!bAlreadyWon && Career->Graduated() ? HFAudio::ECue::Final : HFAudio::ECue::Clear);
}

void AHFCharacter::NextStage()
{
    if (bGear) CloseMap();
    else if (Session.Status==1) BeginStage(Session.Stage+1);
}

void AHFCharacter::NextLight()
{
    if (auto* Mode=GetWorld()->GetAuthGameMode<AHFGameMode>())
        if (auto* Weather=Mode->GetWeather())
        {
            Weather->NextSky();
            Feedback=Weather->Describe();
            CaptionTime=2.f;
        }
}

void AHFCharacter::ToggleRain()
{
    if (auto* Mode=GetWorld()->GetAuthGameMode<AHFGameMode>())
        if (auto* Weather=Mode->GetWeather())
        {
            Weather->ToggleRain();
            Feedback=Weather->Describe();
            CaptionTime=2.f;
        }
}

int32 AHFCharacter::DisplayWeapon() const
{
    // Three actual stands at -5.33, -4.00 and -2.67 m. Prefer where the
    // player is looking, with nearest-stand selection when looking sideways.
    const FVector Aim=GetControlRotation().Vector();
    const double Depth=2.144-Session.Y;
    const double X=Session.X+(Depth*Aim.X>0 && FMath::Abs(Aim.X)>.2 ? Depth*Aim.Y/Aim.X : 0.);
    return FMath::Clamp(FMath::RoundToInt((X+4.)/1.33)+1,0,2);
}

void AHFCharacter::UseDoor()
{
    if (bHelp) return;
    if (Session.Stage==FHFTraining::Arsenal && Session.Prompt==6)
    {
        SelectWeapon(DisplayWeapon());
        ToggleGear();
    }
    else Session.Use();
}

void AHFCharacter::Pick(int32 Slot)
{
    if (Session.Stage!=FHFTraining::Arsenal || bMap || Session.Status || Busy() ||
        Session.AttachmentLeft || Session.ReloadLeft) return;
    if (Slot==7 && bGear) CloseMap();
    else if (Slot>=0 && Slot<3 && bGear) SelectWeapon(Slot);
    else if (Slot>=3 && Slot<7 && Session.SetKit(Session.Kit^(1<<(Slot-3))))
    {
        SaveProgress();
        const TCHAR* Items[]={TEXT("Colete"),TEXT("Faca"),TEXT("Kit médico"),TEXT("Granada")};
        Feedback=FString::Printf(TEXT("%s   /   %s"),Items[Slot-3],
            (Session.Kit & (1<<(Slot-3))) ? TEXT("Em uso") : TEXT("Na bancada"));
        CaptionTime=1.f;
    }
}

void AHFCharacter::PresentGear()
{
    int32 W=0,H=0;
    if (auto* PC=Cast<APlayerController>(GetController())) PC->GetViewportSize(W,H);
    if (W<=0 || H<=0) return;

    Camera->SetFieldOfView(88.f);
    GearBackdrop->SetVisibility(true);
    // Four equipment columns span the same width as three weapon slots.
    constexpr float Depth=29.f;
    const float ScaleUI=FMath::Min(W/1280.f,H/720.f);
    const float Unit=2.f*Depth*FMath::Tan(FMath::DegreesToRadians(44.f))*ScaleUI/W;
    for (int32 I=0;I<Gear.Num();++I)
    {
        UStaticMeshComponent* Part=Gear[I];
        if (!Part->GetStaticMesh()) continue;
        const auto Bounds=Part->GetStaticMesh()->GetBounds();
        const double Radius=FMath::Max(Bounds.BoxExtent.Y,Bounds.BoxExtent.Z);
        if (Radius<=0.) continue;
        const double Size=Unit*(I==1 ? 84. : 70.)/Radius;
        const FQuat Orientation=FRotator(0,-9,I==1 ? 16 : 0).Quaternion();
        const FVector Center(Depth,(I-1.5f)*225.f*Unit,-28.f*Unit);
        const FVector Base=Center-Orientation.RotateVector(Bounds.Origin)*Size;
        Part->SetRelativeTransform(FTransform(Orientation,Base,FVector(Size)));
        Part->SetVisibility(true);
    }
}

void AHFCharacter::StartKnife()
{
    if (bHelp || Session.Status || Session.Exploring || Session.Stage==3) return;
    if (!(Session.Kit & 2))
    {
        Feedback=TEXT("Equipe a faca no arsenal.");
        CaptionTime=1.4f;
        return;
    }
    if (!Session.Knife()) return;
    bWantsAim=bTrigger=false;
    FlashLeft=0.f;
    StopHandlingSound();
    HandlingSound=HFAudio::Play(this,HFAudio::ECue::KnifeSwing);
}

void AHFCharacter::StartHeal()
{
    if (bHelp || Session.Status || Session.Exploring || Busy()) return;
    if (!Session.StartHeal())
    {
        if (!(Session.Kit & 4)) Feedback=TEXT("Equipe o kit médico no arsenal.");
        else if (Session.Stage!=FHFTraining::Arena) Feedback=TEXT("O kit médico é usado na arena.");
        else if (!Session.Meds) Feedback=TEXT("Você já usou o kit nesta partida.");
        else if (Session.Health>=100) Feedback=TEXT("Sua vida está completa.");
        else return;
        CaptionTime=1.4f;
        return;
    }
    bWantsAim=bTrigger=false;
    FlashLeft=0.f;
    StopHandlingSound();
    HandlingSound=HFAudio::Play(this,HFAudio::ECue::Medkit);
}

void AHFCharacter::SetupGrenade()
{
    GrenadeHand->SetStaticMesh(LoadGun(TEXT("GrenadeHand")));
    ThrowHand->SetStaticMesh(LoadGun(TEXT("ThrowHand")));
    Projectile->SetStaticMesh(Gear[3]->GetStaticMesh());
    if (GetNetMode()==NM_DedicatedServer) return;
    GrenadeAudio=NewObject<USoundAttenuation>(this);
    GrenadeAudio->Attenuation.bSpatialize=true;
    GrenadeAudio->Attenuation.bAttenuate=true;
    GrenadeAudio->Attenuation.AttenuationShapeExtents=FVector(350,0,0);
    GrenadeAudio->Attenuation.FalloffDistance=6000.f;

    auto* Mist=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Serra/V03/M_HFMist.M_HFMist"));
    auto* Chip=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Serra/V03/M_HFChip.M_HFChip"));
    auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    const FLinearColor Colors[]={{1.f,.34f,.055f},{.49f,.42f,.36f},{1.f,.55f,.14f}};
    constexpr float Glow[]={18500,280,26000};
    // Fixed batches reuse the existing impact shaders and world-space meshes.
    for (int32 I=0;I<LayerCount;++I)
    {
        auto* Layer=NewObject<UInstancedStaticMeshComponent>(this);
        Layer->SetupAttachment(GetRootComponent());
        Layer->SetAbsolute(true,true,true);
        Layer->SetMobility(EComponentMobility::Movable);
        Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Layer->SetGenerateOverlapEvents(false);
        Layer->SetCanEverAffectNavigation(false);
        Layer->SetCastShadow(false);
        Layer->SetStaticMesh(I==Sparks ? GearBackdrop->GetStaticMesh() : Plane);
        if (auto* Material=I==Sparks ? Chip : Mist)
        {
            auto* Paint=UMaterialInstanceDynamic::Create(Material,this);
            Paint->SetVectorParameterValue(TEXT("ImpactTint"),Colors[I]);
            Paint->SetScalarParameterValue(TEXT("ImpactGlow"),Glow[I]);
            if (I!=Sparks) Paint->SetScalarParameterValue(TEXT("ImpactShape"),2.f);
            Layer->SetMaterial(0,Paint);
        }
        Layer->SetVisibility(false);
        Layer->RegisterComponent();
        BurstTransforms.Init(FTransform::Identity,LayerSizes[I]);
        Layer->AddInstances(BurstTransforms,false,false,false);
        BurstLayers.Add(Layer);
    }
}

void AHFCharacter::StartThrow()
{
    if (bHelp || Session.Status || Session.Exploring || Busy()) return;
    const FRotator Aim=GetControlRotation().GetNormalized();
    if (!Session.ThrowGrenade(FMath::DegreesToRadians(static_cast<float>(Aim.Yaw)),
                              FMath::DegreesToRadians(static_cast<float>(Aim.Pitch))))
    {
        if (!(Session.Kit & FHFTraining::Grenade)) Feedback=TEXT("Equipe a granada no arsenal.");
        else if (Session.Stage!=FHFTraining::Arena) Feedback=TEXT("Use a granada na arena.");
        else if (!Session.Grenades) Feedback=TEXT("Você já lançou a granada nesta partida.");
        else return;
        CaptionTime=1.4f;
        return;
    }
    bWantsAim=bTrigger=false;
    FlashLeft=0.f;
    StopHandlingSound();
    HandlingSound=HFAudio::Play(this,HFAudio::ECue::GrenadeThrow);
}

void AHFCharacter::ResetGrenade()
{
    GrenadeHand->SetVisibility(false);
    ThrowHand->SetVisibility(false);
    Projectile->SetVisibility(false);
    BurstLight->SetVisibility(false);
    for (auto& Layer:BurstLayers) Layer->SetVisibility(false);
    BurstAge=-1.f;
}

void AHFCharacter::UpdateGrenade(float DeltaSeconds,bool bDetonated)
{
    if (Session.Stage!=FHFTraining::Arena) return;
    const FVector Center=HFCampus::Point(Session.Stage,Session.GrenadeX,Session.GrenadeY,Session.GrenadeZ);
    Projectile->SetVisibility(Session.Fuse>0.f);
    if (Session.Fuse>0.f)
    {
        const float T=FHFTraining::FuseDuration-Session.Fuse;
        Projectile->SetWorldLocationAndRotation(Center,FRotator(630.f*T,87.f*T,290.f*T));
        if (Session.Bounce)
            HFAudio::Play(this,HFAudio::ECue::GrenadeBounce,.67f,FMath::FRandRange(.94f,1.06f),&Center,GrenadeAudio);
    }
    // End the particle lifetime even when the simulation has frozen on defeat.
    if (bDetonated)
    {
        BurstAge=0.f;
        HFAudio::Play(this,HFAudio::ECue::GrenadeBlast,.94f,1.f,&Center,GrenadeAudio);
    }
    else if (BurstAge<0.f) return;
    else BurstAge+=DeltaSeconds;
    if (BurstAge>=FHFTraining::BlastDuration) ResetGrenade();
    else DrawBurst(Center);
}

void AHFCharacter::DrawBurst(const FVector& Center)
{
    const float T=BurstAge;
    BurstLight->SetVisibility(T<.21f);
    if (T<.21f)
    {
        BurstLight->SetWorldLocation(Center+FVector(0,0,42));
        BurstLight->SetIntensity(84000.f*FMath::Square(1.f-T/.21f));
    }
    const FVector Eye=Camera->GetComponentLocation();
    const float Duration[]={.24f,FHFTraining::BlastDuration,.58f};
    for (int32 I=0;I<BurstLayers.Num();++I)
    {
        auto* Layer=BurstLayers[I].Get();
        Layer->SetVisibility(T<Duration[I]);
        if (T>=Duration[I]) continue;
        BurstTransforms.SetNum(LayerSizes[I]);
        const float Phase=T/Duration[I];
        const float Fade=1.f-FMath::SmoothStep(.44f,1.f,Phase);
        FRandomStream Scatter(691+I);
        for (auto& Pose:BurstTransforms)
        {
            const float Angle=Scatter.FRandRange(0.f,UE_PI*2.f);
            const FVector Radial(FMath::Cos(Angle),FMath::Sin(Angle),0);
            if (I==Sparks)
            {
                const FVector SparkVelocity=Radial*Scatter.FRandRange(150.f,630.f)
                    +FVector::UpVector*Scatter.FRandRange(85.f,540.f);
                const FVector Position=Center+SparkVelocity*T-FVector(0,0,490.f*T*T);
                const FVector Axis=(SparkVelocity-FVector(0,0,980.f*T)).GetSafeNormal();
                const FQuat Facing=FQuat::FindBetweenNormals(FVector::UpVector,Axis);
                Pose=FTransform(Facing,Position,FVector(.003,.003,.15)*(Position.Z>0 ? Fade : .0001f));
            }
            else
            {
                const float Expansion=1.f-FMath::Square(1.f-Phase);
                const float Radius=Scatter.FRandRange(.18f,1.f)*(I==HotGas ? 72.f : 157.f);
                const float Lift=Scatter.FRandRange(.25f,1.f)*(I==HotGas ? 101.f : 209.f);
                const FVector Position=Center+Radial*(Radius*Expansion)+FVector(0,0,16.f+Lift*Phase);
                const FVector Axis=(Eye-Position).GetSafeNormal();
                const FQuat Facing=FQuat::FindBetweenNormals(FVector::UpVector,Axis);
                const float Size=Scatter.FRandRange(.67f,1.25f)*Fade*
                    (I==HotGas ? 1.1f+Expansion : .15f+2.1f*Expansion);
                Pose=FTransform(Facing,Position,FVector(Size));
            }
        }
        Layer->BatchUpdateInstancesTransforms(0,BurstTransforms,true,true,true);
    }
}

void AHFCharacter::StrikeKnife()
{
    auto* Mode=GetWorld()->GetAuthGameMode<AHFGameMode>();
    if (!Mode) return;
    const FVector Eye=Camera->GetComponentLocation();
    const FVector End=Eye+GetControlRotation().Vector()*(100.f*FHFTraining::KnifeReach);
    FHitResult Trace;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(HFKnife),true,this);
    // A wall or a crate can stop a swing. Never search behind the first hit.
    if (!GetWorld()->LineTraceSingleByChannel(Trace,Eye,End,ECC_Visibility,Query)) return;
    const int32 Index=Mode->TargetIndex(Trace.GetActor());
    if (Index==INDEX_NONE || !Session.Stab(Index,Trace.Distance*.01f)) return;
    if (auto* Effects=Mode->GetImpacts()) Effects->Strike(Trace,true,false);
    HFAudio::Play(this,HFAudio::ECue::Hit);
    Mode->Sync(Session);
}

void AHFCharacter::AnimateGear(FVector& Offset)
{
    const bool bCut=Session.Slash>0.f && !Session.Status;
    const bool bTreat=Session.Heal>0.f && !Session.Status;
    const bool bThrow=Session.Toss>0.f && !Session.Status;
    Blade->SetVisibility(bCut);
    Gear[2]->SetVisibility(bTreat);
    MedicalGrip->SetVisibility(bTreat);
    GrenadeHand->SetVisibility(bThrow && Session.Fuse<=0.f);
    ThrowHand->SetVisibility(bThrow && Session.Fuse>0.f);
    if (bThrow)
    {
        const float Time=FHFTraining::TossDuration-Session.Toss;
        const float Draw=FMath::SmoothStep(0.f,.14f,Time);
        const float Swing=FMath::SmoothStep(.19f,FHFTraining::ReleaseTime+.045f,Time);
        const float Recover=FMath::SmoothStep(.40f,.60f,Time);
        Offset.Z-=68.f*(Draw-FMath::SmoothStep(.47f,FHFTraining::TossDuration,Time));
        // Both posed hands share the wrist pivot. Switch meshes at release,
        // when the simulation takes ownership of the projectile.
        const FVector Wrist(29.03,17.26,-11.768);
        const FVector Position=Wrist+FVector(16*Swing-8*Recover,5-11*Swing+14*Recover,
                                             -41*(1-Draw)+9*Swing-42*Recover);
        const FQuat Pose=FRotator(8-22*Swing,19-32*Swing,21-39*Swing).Quaternion();
        PivotPart(Session.Fuse>0.f ? ThrowHand.Get() : GrenadeHand.Get(),Wrist,Position,Pose);
        return;
    }
    if (!bCut && !bTreat) return;
    const float T=1.f-(bCut ? Session.Slash/FHFTraining::KnifeDuration :
                                Session.Heal/FHFTraining::HealDuration);
    const float Raise=FMath::SmoothStep(0.f,.21f,T)-FMath::SmoothStep(.73f,1.f,T);
    Offset.Z-=68.f*Raise;
    if (bCut)
    {
        // Cross the reticle at the contact frame, then recover below it.
        const float Arc=FMath::SmoothStep(.18f,.55f,T);
        const FVector Rest(39.7,15.5,-12.6);
        const FVector Wrist=Rest+FVector(13.f*FMath::Sin(UE_PI*Arc),18.f-31.f*Arc,
                                        8.f-11.f*Arc-48.f*(1.f-Raise));
        PivotPart(Blade,Rest,Wrist,FRotator(0,32.f-64.f*Arc,16.f-32.f*Arc).Quaternion());
    }
    else
    {
        const float Turn=FMath::SmoothStep(.28f,.52f,T)-FMath::SmoothStep(.55f,.73f,T);
        const FVector Palm(37,-4,-9-39.f*(1.f-Raise)+2.f*Turn);
        const FQuat Pose=FRotator(8+11.f*Turn,12,-13.f+8.f*Turn).Quaternion();
        Gear[2]->SetRelativeLocationAndRotation(Palm,Pose);
        PivotPart(MedicalGrip,MagCenters[0],Palm+Pose.RotateVector(FVector(0,-7,-4)),Pose);
    }
}

void AHFCharacter::NextWeapon()
{
    SelectWeapon((Session.Weapon+1)%3);
}

void AHFCharacter::SelectWeapon(int32 Index)
{
    if (bMap || Busy() || Session.Status || Session.AttachmentLeft) return;
    if (Session.Weapon!=Index) StopHandlingSound();
    Session.Equip(Index,Session.Optic,Session.Suppressed);
    Feedback=GunLabel[Session.Weapon];
    CaptionTime=1.6f;
    SyncLoadout();
    SaveProgress();
}

void AHFCharacter::NextOptic()
{
    if (Busy() || Session.Status || Session.AttachmentLeft) return;
    Session.Equip(Session.Weapon,1-Session.Optic,Session.Suppressed);
    if (!Session.ReloadLeft) StopHandlingSound();
    Feedback=Session.Optic ? TEXT("Mira avançada") : TEXT("Mira padrão");
    CaptionTime=1.6f;
    SaveProgress();
}

void AHFCharacter::ToggleSuppressor()
{
    if (Busy() || Session.Status || Session.ReloadLeft || Session.AttachmentLeft) return;
    if (bHelp)
    {
        Session.Equip(Session.Weapon,Session.Optic,!Session.Suppressed);
        SyncLoadout();
        SaveProgress();
        return;
    }
    Session.ToggleSuppressor();
    if (!Session.AttachmentLeft) return;
    bTrigger=false;
    StopHandlingSound();
    HandlingSound=HFAudio::Play(this,Session.Suppressed ?
        HFAudio::ECue::ThreadOff : HFAudio::ECue::ThreadOn,.5f);
}

void AHFCharacter::SyncLoadout()
{
    const bool bArmed=!bGear && !Session.Exploring && Session.Stage!=3;
    Carbine->SetStaticMesh(LoadGun(GunModel[Session.Weapon]));
    Magazine->SetStaticMesh(LoadGun(MagModel[Session.Weapon]));
    Carbine->SetVisibility(bArmed);
    Magazine->SetVisibility(bArmed);
    Support->SetVisibility(bArmed);
    Grip->SetVisibility(false);
    Magazine->SetRelativeTransform(FTransform::Identity);
    Support->SetRelativeTransform(FTransform::Identity);
    CurrentZoom=Session.Zoom();
    const float Muzzle=Muzzles[Session.Weapon];
    Suppressor->SetRelativeLocationAndRotation(FVector(Muzzle,0,-9.7),FRotator::ZeroRotator);
    Suppressor->SetVisibility(bArmed && Session.Suppressed);
    Flash->SetRelativeLocation(FVector(Muzzle+(Session.Suppressed ? 17.f : 1.f),0,-9.7));
    Flash->SetIntensity(Session.Suppressed ? 340.f : 3600.f);
    Flash->SetVisibility(false);
    FlashLeft=0.f;
    bTrigger=false;
}

void AHFCharacter::SyncPosition()
{
    SetActorLocation(HFCampus::Point(Session.Stage,Session.X,Session.Y,Session.Z+.88f),
                     false,nullptr,ETeleportType::TeleportPhysics);
    BaseEyeHeight=100.f*Session.Eye-88.f;
    Camera->SetRelativeLocation(FVector(0,0,BaseEyeHeight));
    if (auto* Mode=GetWorld()->GetAuthGameMode<AHFGameMode>()) Mode->Sync(Session);
}

void AHFCharacter::Turn(float Value)
{
    if (!bHelp && !Session.Status) AddControllerYawInput(Value/FMath::Lerp(1.f,CurrentZoom,AimAlpha));
}

void AHFCharacter::Look(float Value)
{
    if (!bHelp && !Session.Status) AddControllerPitchInput(Value/FMath::Lerp(1.f,CurrentZoom,AimAlpha));
}

void AHFCharacter::ChangeZoom(int32 Delta)
{
    if (!bWantsAim || Busy() || bHelp || Session.Exploring || Session.Stage==3 || Session.Status ||
        Session.ReloadLeft || Session.AttachmentLeft) return;
    Session.AdjustZoom(Delta);
    Feedback=Session.Weapon==1 ? TEXT("Mira fixa na HF-09") :
        FString::Printf(TEXT("Ampliação   %.1fx"),Session.Zoom());
    CaptionTime=.85f;
}

void AHFCharacter::StartFire()
{
    if (bHelp || Busy() || Session.Exploring || Session.Stage==3 || Session.Status || Session.AttachmentLeft) return;
    bTrigger=true;
    FireShot();
}

void AHFCharacter::BeginReload()
{
    if (bHelp || Busy() || Session.ReloadLeft>0.f) return;
    Session.Reload();
    if (Session.ReloadLeft>0.f)
    {
        bTrigger=false;
        StopHandlingSound();
        HandlingSound=HFAudio::Play(this,ReloadCues[Session.Weapon],.5f);
    }
}

void AHFCharacter::StopHandlingSound()
{
    if (HandlingSound.IsValid()) HandlingSound->Stop();
    HandlingSound.Reset();
}

void AHFCharacter::FireShot()
{
    AHFGameMode* Mode=GetWorld()->GetAuthGameMode<AHFGameMode>();
    if (!Mode || !Session.Fire()) return;
    const float Pitch=(Session.Suppressed ? .84f : 1.f)*FMath::FRandRange(.978f,1.022f);
    constexpr float Gains[]={.53f,.44f,.62f};
    const float Gain=Gains[Session.Weapon]*(Session.Suppressed ? .25f : 1.f);
    HFAudio::Play(this,Reports[Session.Weapon],Gain,Pitch);
    FlashLeft=.052f;
    Flash->SetVisibility(true);

    const FVector Origin=Camera->GetComponentLocation();
    const FRotator Aim=GetControlRotation();
    const FVector Direction=Aim.Vector();
    const FVector Side=FRotator(0,Aim.Yaw,0).RotateVector(FVector::RightVector);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(HFShot),true,this);
    Query.bReturnFaceIndex=true;
    FVector Previous=Origin;
    // Follow the curved trajectory in precision mode, stopping at first contact.
    const int32 Span=Session.Stage==4 ? 3 : 150;
    for (int32 D=Span; D<=150; D+=Span)
    {
        const FVector Point=Origin+100.*(Direction*D+Side*Session.Drift(D)-FVector::UpVector*Session.Drop(D));
        FHitResult Trace;
        if (GetWorld()->LineTraceSingleByChannel(Trace,Previous,Point,ECC_Visibility,Query))
        {
            const int32 Index=Mode->TargetIndex(Trace.GetActor());
            if (auto* Effects=Mode->GetImpacts())
            {
                const auto* Weather=Mode->GetWeather();
                Effects->Strike(Trace,Index!=INDEX_NONE,Weather && Weather->IsRaining());
            }
            if (Index!=INDEX_NONE && Session.Target(Index).Alive)
            {
                Session.Hit(Index);
                Mode->Sync(Session);
                HFAudio::Play(this,HFAudio::ECue::Hit);
                FinishStage();
            }
            break;
        }
        Previous=Point;
    }
}

HFAudio::ECue AHFCharacter::FootstepCue() const
{
    using HFAudio::ECue;
    if (Session.Stage==2 && Session.Y>6.f)
        return bRightFoot ? ECue::StepWood2 : ECue::StepWood1;

    // The two ranges share a roof and a sandy lip along the firing line.
    const bool bGallery=Session.Stage==1 || Session.Stage==4;
    if (bGallery && Session.Y>1.f)
        return bRightFoot ? ECue::StepDirt2 : ECue::StepDirt1;
    if (!bGallery && Session.Stage!=6)
    {
        const auto* Mode=GetWorld()->GetAuthGameMode<AHFGameMode>();
        const auto* Weather=Mode ? Mode->GetWeather() : nullptr;
        if (Weather && Weather->IsRaining())
            return bRightFoot ? ECue::StepWet2 : ECue::StepWet1;
    }
    return bRightFoot ? ECue::StepStone2 : ECue::StepStone1;
}

void AHFCharacter::EndSlideSound()
{
    if (SlideSound.IsValid()) SlideSound->FadeOut(.055f,0.f);
    SlideSound.Reset();
    bSliding=false;
}

void AHFCharacter::UpdateFootsteps(float Distance, bool bLanded)
{
    // Only accepted displacement counts. Pushing into a wall, jumping and
    // climbing cannot advance the gait. Landing also works on a standing jump.
    const bool bGrounded=Session.Z<=0.f && !Session.Status;
    const bool bTravel=bGrounded && Distance>.00001f;
    bStepping=bTravel && Session.Slide<=0.f;
    if (bTravel && Session.Slide>0.f)
    {
        if (!bSliding)
        {
            bSliding=true;
            SlideSound=HFAudio::Play(this,HFAudio::ECue::Slide,.48f,FMath::FRandRange(.96f,1.04f));
        }
        StepProgress=0.f;
        return;
    }
    if (bSliding) EndSlideSound();
    if (!bGrounded || (!bStepping && !bLanded)) return;

    const bool bSprinting=bWantsSprint && !bWantsAim;
    if (bLanded) StepProgress=0.f;
    else
    {
        const float Stride=bSprinting ? 1.44f : bWantsAim ? .93f : 1.22f;
        StepProgress+=Distance/Stride;
        if (StepProgress<1.f) return;
        // Keep the remainder but avoid a burst of simultaneous steps after a hitch.
        StepProgress=FMath::Fmod(StepProgress,1.f);
    }
    const float Gain=bLanded ? .66f : bSprinting ? .46f : bWantsAim ? .23f : .33f;
    const float Pitch=bLanded ? .89f : bSprinting ? 1.06f : .98f;
    HFAudio::Play(this,FootstepCue(),Gain*FMath::FRandRange(.92f,1.08f),
                  Pitch*FMath::FRandRange(.955f,1.045f));
    bRightFoot=!bRightFoot;
}

void AHFCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bGear) { PresentGear();return; }
    if (!Career || bHelp) return;
    const float Yaw=FMath::DegreesToRadians(static_cast<float>(GetControlRotation().Yaw));
    const float Walk=bWantsAim ? .54f : 1.f;
    const bool bThreading=Session.AttachmentLeft>0.f;
    const bool bUsingGear=Session.Heal>0.f || Session.Toss>0.f;
    const bool bBlasting=Session.Blast>0.f;
    const int32 PreviousArmor=Session.Armor;
    const int32 OldSector=Session.Stage;
    const bool bTour=Session.Exploring;
    const FVector Previous=HFCampus::Eye(Session);
    const float OldZ=Session.Z;
    Session.Move(DeltaSeconds,StrafeAxis*Walk,ForwardAxis*Walk,Yaw,bWantsSprint && !bWantsAim);
    if (Session.Stage!=OldSector)
    {
        if (bUsingGear) StopHandlingSound();
        ResetGrenade();
        // Walking between sectors must not reset damage, orientation,
        // ammunition, a magazine change or an attachment in progress.
        bImproved=bFinalized=false;
        if (OldSector==3 || Session.Stage==3 || bTour)
        {
            bWantsAim=false;
            SyncLoadout();
        }
        CaptionTime=0.f;
        AnnounceStage();
    }
    if (bThreading && !Session.AttachmentLeft)
    {
        SyncLoadout();
        SaveProgress();
        Feedback=Session.Suppressed ? TEXT("Silenciador instalado") : TEXT("Silenciador removido");
        CaptionTime=1.3f;
    }
    SyncPosition();
    const float Distance=static_cast<float>((HFCampus::Eye(Session)-Previous).Size2D()*.01);
    UpdateFootsteps(Distance,OldZ>0.f && Session.Z<=0.f);
    if (Session.Strike) StrikeKnife();
    if (Session.EnemyCount)
        if (auto* Mode=GetWorld()->GetAuthGameMode<AHFGameMode>()) Mode->ResolveEnemyShots(Session);
    if (Session.Stage==OldSector && Session.Armor<PreviousArmor) HFAudio::Play(this,HFAudio::ECue::ArmorHit);
    UpdateGrenade(DeltaSeconds,!bBlasting && Session.Blast>0.f);
    FinishStage();
    FlashLeft-=DeltaSeconds;
    CaptionTime-=DeltaSeconds;
    if (bTrigger) FireShot();
    AnimateWeapon(DeltaSeconds);
}

void AHFCharacter::AnimateMagazine(float T, const FRotator& BodyRotation)
{
    const auto Ease=[T](float A,float B) { return FMath::SmoothStep(A,B,T); };
    const FVector Center=MagCenters[Session.Weapon];
    const float Angle=MagTilts[Session.Weapon];
    const FVector ExitAxis(FMath::Sin(Angle),0,-FMath::Cos(Angle));
    const float Pull=Ease(.23f,.37f)-Ease(.62f,.739f);
    const float Away=Ease(.325f,.45f)-Ease(.54f,.675f);
    const float Seat=Ease(.75f,.79f)-Ease(.79f,.825f);
    // Clear the well along its own axis, then take the spent magazine below
    // the frame. Exchange out of sight and bring the fresh one up by the heel.
    const bool bFresh=T>=.5f;
    const FVector Drop=BodyRotation.UnrotateVector(FVector(bFresh ? 2 : -7,-7,-48));
    const FVector Destination=Center+ExitAxis*(14.f*Pull-.48f*Seat)+Drop*Away;
    const FQuat Twist=FRotator(Away*(bFresh ? -15.f : 11.f),Away*9.f,0).Quaternion();
    PivotPart(Magazine,Center,Destination,Twist);

    const bool bHolding=T>=.19f && T<.83f;
    Grip->SetVisibility(bHolding);
    Support->SetVisibility(!bHolding);
    if (bHolding)
    {
        const FQuat Mount=FRotator(FMath::RadiansToDegrees(Angle-MagTilts[0]),0,0).Quaternion();
        PivotPart(Grip,MagCenters[0],Destination,Twist*Mount);
    }
    else
    {
        const float Reach=Ease(.025f,.19f)-Ease(.83f,.975f);
        const FVector Palm=FMath::Lerp(Handguard,Center,Reach)+
            FVector(0,-3,-3)*FMath::Sin(UE_PI*Reach);
        PivotPart(Support,Handguard,Palm,FRotator(-36.f*Reach,0,0).Quaternion());
    }
}

void AHFCharacter::AnimateSuppressor(float T)
{
    // Installation and removal traverse the same physical path in reverse.
    if (Session.Suppressed) T=1.f-T;
    const auto Ease=[T](float A,float B) { return FMath::SmoothStep(A,B,T); };
    const float Approach=Ease(.11f,.29f);
    const float First=Ease(.29f,.477f);
    const float Second=Ease(.562f,.75f);
    const float Turn=(First+Second)*.5f;
    const FVector Muzzle(Muzzles[Session.Weapon],0,-9.7);
    const FVector Socket=Muzzle+FVector(1.6f*(1.f-Turn),0,0)+FVector(14,-27,-61)*(1.f-Approach);
    Suppressor->SetVisibility(T>.105f);
    Suppressor->SetRelativeLocationAndRotation(Socket,FRotator(0,0,96.f*(Turn-1.f)));
    // The wrist resets between turns without backing out the accessory.
    const float Hold=Ease(0.f,.105f)-Ease(.75f,.985f);
    const float Wrist=First-Ease(.477f,.56f)+Second;
    const FVector Palm=FMath::Lerp(Handguard,Socket+FVector(8,0,0),Hold)
        +FVector(0,-5,-7)*FMath::Sin(UE_PI*Hold);
    PivotPart(Support,Handguard,Palm,FRotator(0,0,(48.f*Wrist-62.f)*Hold).Quaternion());
}

void AHFCharacter::AnimateWeapon(float DeltaSeconds)
{
    const bool bArmed=Session.Stage!=3 && !Session.Exploring;
    const bool bReload=bArmed && Session.ReloadLeft>0.f && !Session.Status;
    const bool bThread=bArmed && Session.AttachmentLeft>0.f && !Session.Status;
    const bool bScoped=bWantsAim && !Busy() && !Session.Status && !bReload && !bThread && Session.Stage!=3;
    AimAlpha=FMath::FInterpTo(AimAlpha,bScoped ? 1.f : 0.f,DeltaSeconds,17.f);
    CurrentZoom=FMath::FInterpTo(CurrentZoom,Session.Zoom(),DeltaSeconds,20.f);
    const float Hip=1.f-AimAlpha;
    const float Bob=bStepping ? (bWantsSprint ? 1.f : .67f)*Hip : 0.f;
    const float StepPhase=UE_PI*(StepProgress+(bRightFoot ? 1.f : 0.f));
    FVector Offset=HipPosition*Hip;
    Offset.X-=Session.Recoil*2.2f;
    Offset.Y+=Bob*FMath::Sin(StepPhase)*.85f;
    Offset.Z+=Bob*FMath::Cos(StepPhase*2.f)*.45f;
    FRotator Rotation(Session.Recoil*(.65f+Hip*1.4f),HipRotation.Yaw*Hip,Session.Slide*21.f);
    // Frame the active part at a common distance regardless of barrel length.
    // On ultrawide screens, move it forward to keep the hand in the frame.
    const auto FramePart=[this,&Offset,&Rotation,bThread](const FVector& Center,FVector Focus,
        const FRotator& Pose,float Blend)
    {
        if (const auto* Player=Cast<APlayerController>(GetController()))
        {
            int32 Width=0,Height=0;
            Player->GetViewportSize(Width,Height);
            if (Height>0) Focus.X*=FMath::Clamp(Width/(2.f*Height),1.f,bThread ? 1.2f : 2.f);
        }
        Offset=FMath::Lerp(Offset,Focus-Pose.RotateVector(Center),Blend);
        Rotation=FQuat::Slerp(Rotation.Quaternion(),Pose.Quaternion(),Blend).Rotator();
    };
    if (bReload)
    {
        const float T=1.f-Session.ReloadLeft/FHFTraining::ReloadDuration;
        const float Cant=FMath::SmoothStep(0.f,.21f,T)-FMath::SmoothStep(.81f,1.f,T);
        const float Tap=FMath::SmoothStep(.76f,.80f,T)-FMath::SmoothStep(.80f,.86f,T);
        const float Sway=FMath::SmoothStep(.24f,.5f,T)-FMath::SmoothStep(.5f,.739f,T);
        FramePart(MagCenters[Session.Weapon],FVector(50,-1.8f+Sway,.3f+Sway+Tap),
                  FRotator(11.f+2.f*Sway-2.5f*Tap,-52.f+3.f*Sway,28.f+3.f*Sway-2.f*Tap),Cant);
        AnimateMagazine(T,Rotation);
    }
    else if (bThread)
    {
        const float T=1.f-Session.AttachmentLeft/FHFTraining::AttachmentDuration;
        const float Reach=FMath::SmoothStep(0.f,.27f,T)-FMath::SmoothStep(.76f,1.f,T);
        FramePart(FVector(Muzzles[Session.Weapon],0,-9.7),FVector(48.6,-7.4,2.6),
                  FRotator(8.9,-56.7,14),Reach);
        AnimateSuppressor(T);
    }
    else
    {
        Magazine->SetRelativeTransform(FTransform::Identity);
        Support->SetRelativeTransform(FTransform::Identity);
        Support->SetVisibility(!Session.Exploring && Session.Stage!=3);
        Grip->SetVisibility(false);
        Suppressor->SetRelativeLocationAndRotation(FVector(Muzzles[Session.Weapon],0,-9.7),FRotator::ZeroRotator);
        Suppressor->SetVisibility(!Session.Exploring && Session.Stage!=3 && Session.Suppressed);
    }
    AnimateGear(Offset);
    Carbine->SetRelativeLocationAndRotation(Offset,Rotation);
    const float Magnification=FMath::Lerp(1.f,CurrentZoom,AimAlpha);
    Camera->SetFieldOfView(FMath::RadiansToDegrees(2.f*FMath::Atan(
        FMath::Tan(FMath::DegreesToRadians(44.f))/Magnification))+Session.Recoil*.65f);
    Flash->SetVisibility(FlashLeft>0.f);
}
