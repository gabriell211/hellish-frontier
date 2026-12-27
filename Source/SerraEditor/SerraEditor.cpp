// Import the Blender source bake once, on first opening in the editor.
// Cooked games only reference the resulting native Unreal assets.
#include "CoreMinimal.h"
#include "HFVehicle.h"
#include "HAL/FileManager.h"
#include "Engine/Texture.h"
#include "Materials/MaterialExpression.h"
#include "Modules/ModuleManager.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "MeshDescription.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodySetup.h"
#include "Serialization/JsonSerializer.h"
#include "StaticMeshAttributes.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

DEFINE_LOG_CATEGORY_STATIC(LogSerra, Log, All);

namespace Serra
{
using FObject = TSharedPtr<FJsonObject>;

static FString Root() { return FPaths::ProjectDir() / TEXT("Field"); }

template <class T> T* GetAsset(const FString& Name, bool& bExists)
{
    const FString Path = TEXT("/Game/Serra/V03/") + Name;
    bExists = FPackageName::DoesPackageExist(Path);
    if (bExists) return LoadObject<T>(nullptr, *(Path + TEXT(".") + Name));
    return NewObject<T>(CreatePackage(*Path), FName(*Name), RF_Public | RF_Standalone);
}

static bool Save(UObject* Asset)
{
    UPackage* Package = Asset->GetOutermost();
    FAssetRegistryModule::AssetCreated(Asset);
    Asset->MarkPackageDirty();
    const FString File = FPackageName::LongPackageNameToFilename(
        Package->GetName(), FPackageName::GetAssetPackageExtension());
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    Args.SaveFlags = SAVE_NoError;
    return UPackage::SavePackage(Package, Asset, *File, Args);
}

static UTexture2D* LoadMap(const FString& Key, const bool bNormal)
{
    bool bExists;
    UTexture2D* Tex = GetAsset<UTexture2D>(TEXT("T_") + Key, bExists);
    if (!Tex || bExists) return Tex;
    FImage Image;
    if (!FImageUtils::LoadImage(*(Root() / TEXT("Textures") / (Key + TEXT(".png"))), Image))
        return nullptr;
    // DirectX normal maps are already linear. Do not gamma-correct the data.
    Image.GammaSpace = bNormal ? EGammaSpace::Linear : EGammaSpace::sRGB;
    Image.ChangeFormat(ERawImageFormat::BGRA8, Image.GammaSpace);
    Tex->Source.Init(Image.SizeX, Image.SizeY, 1, 1, TSF_BGRA8, Image.RawData.GetData());
    Tex->SRGB = !bNormal;
    if (Key == TEXT("Cal"))
    {
        Tex->AddressX = TA_Mirror;
        Tex->AddressY = TA_Mirror;
    }
    if (Key == TEXT("Nuvem") || Key == TEXT("Mantiqueira"))
    {
        Tex->AddressX = TA_Clamp;
        Tex->AddressY = TA_Clamp;
    }
    Tex->CompressionSettings = bNormal ? TC_Normalmap : TC_Default;
    Tex->PostEditChange();
    return Save(Tex) ? Tex : nullptr;
}

template <class T> T* Node(UMaterial* Material, int32 X, int32 Y)
{
    T* Out = NewObject<T>(Material);
    Material->GetExpressionCollection().AddExpression(Out);
    Out->MaterialExpressionEditorX = X;
    Out->MaterialExpressionEditorY = Y;
    return Out;
}

static UMaterialExpressionScalarParameter* RainParameter(UMaterial* Mat)
{
    auto* Amount = Node<UMaterialExpressionScalarParameter>(Mat,-820,660);
    Amount->ParameterName = TEXT("RainStrength");
    Amount->DefaultValue = 0.f;
    return Amount;
}

static bool MakeRainMaterial()
{
    bool bExists;
    UMaterial* Mat = GetAsset<UMaterial>(TEXT("M_Rain"),bExists);
    if (!Mat || bExists) return Mat != nullptr;
    Mat->SetShadingModel(MSM_Unlit);
    Mat->BlendMode = BLEND_Translucent;
    Mat->bUsedWithInstancedStaticMeshes = true;
    auto* Streak = Node<UMaterialExpressionConstant3Vector>(Mat,-400,100);
    Streak->Constant = FLinearColor(1150.f,1410.f,1550.f);
    auto* Fade = Node<UMaterialExpressionMultiply>(Mat,-350,390);
    Fade->A.Connect(0,RainParameter(Mat));
    Fade->ConstB = .245f;
    Mat->GetEditorOnlyData()->EmissiveColor.Connect(0,Streak);
    Mat->GetEditorOnlyData()->Opacity.Connect(0,Fade);
    Mat->PostEditChange();
    return Save(Mat);
}

// Project only a few millimetres into the hit plane. Unlike a floating quad
// the gouge then stops at a corner, a window opening or the end of a wall.
static bool MakeCraterMaterial()
{
    bool bExists;
    UMaterial* Mat=GetAsset<UMaterial>(TEXT("M_HFCrater"),bExists);
    if (!Mat || bExists) return Mat!=nullptr;
    Mat->MaterialDomain=MD_DeferredDecal;
    Mat->BlendMode=BLEND_Translucent;
    auto* Data=Mat->GetEditorOnlyData();
    auto* UV=Node<UMaterialExpressionTextureCoordinate>(Mat,-880,0);
    auto* Stamp=Node<UMaterialExpressionCustom>(Mat,-600,80);
    Stamp->OutputType=CMOT_Float4;
    Stamp->Inputs.SetNum(1);
    Stamp->Inputs[0].InputName=TEXT("StampUV");
    Stamp->Inputs[0].Input.Connect(0,UV);
    Stamp->Code=TEXT(R"(
        float2 p=2.0*StampUV-1.0;
        float r=length(p);
        float a=atan2(p.y,p.x+0.00001);
        float chips=0.11*sin(a*7.0)+0.08*cos(a*11.0)+0.055*sin(a*27.0);
        float grit=frac(52.982*frac(dot(floor(p*56.0),float2(0.0671,0.00584))));
        float rim=r*(1.0+chips)+0.033*(grit-0.5);
        float core=smoothstep(0.15,0.31,rim);
        float lip=smoothstep(0.29,0.50,rim);
        float3 base=lerp(float3(0.009,0.006,0.004),float3(0.23,0.16,0.10),core);
        base=lerp(base,float3(0.57,0.49,0.37),lip);
        base*=0.60+0.46*grit+0.21*sin(a*3.0);
        float split=abs(sin(4.5*a+1.8*r+0.38*cos(23.0*r+3.0*a)));
        float hairline=1.0-smoothstep(0.008,0.036,split*r);
        float crack=hairline*smoothstep(0.39,0.52,rim)*(1.0-smoothstep(0.69,0.98,r));
        float alpha=max(crack,1.0-smoothstep(0.55,0.67,rim));
        return float4(base*(1.0-0.91*crack),alpha);
    )");
    auto* RGB=Node<UMaterialExpressionComponentMask>(Mat,-280,-50);
    RGB->R=RGB->G=RGB->B=true;
    RGB->A=false;
    RGB->Input.Connect(0,Stamp);
    auto* Alpha=Node<UMaterialExpressionComponentMask>(Mat,-280,140);
    Alpha->R=Alpha->G=Alpha->B=false;
    Alpha->A=true;
    Alpha->Input.Connect(0,Stamp);
    Data->BaseColor.Connect(0,RGB);
    Data->Opacity.Connect(0,Alpha);
    Mat->PostEditChange();
    return Save(Mat);
}

// Shared instanced effects. Shape is evaluated on a small plane in local UVs,
// so marks on rotating doors stay anchored and no decal texture is required.
static bool MakeImpactMaterial(const FString& Key, EBlendMode Blend)
{
    bool bExists;
    UMaterial* Mat=GetAsset<UMaterial>(Key,bExists);
    if (!Mat || bExists) return Mat!=nullptr;
    Mat->bUsedWithInstancedStaticMeshes=true;
    Mat->BlendMode=Blend;
    Mat->TwoSided=Blend!=BLEND_Opaque;
    auto* Data=Mat->GetEditorOnlyData();
    auto* Tint=Node<UMaterialExpressionVectorParameter>(Mat,-780,-180);
    Tint->ParameterName=TEXT("ImpactTint");
    Tint->DefaultValue=FLinearColor::White;
    auto* Gain=Node<UMaterialExpressionScalarParameter>(Mat,-780,20);
    Gain->ParameterName=TEXT("ImpactGlow");
    auto* Light=Node<UMaterialExpressionMultiply>(Mat,-380,-80);
    Light->A.Connect(0,Tint);
    Light->B.Connect(0,Gain);
    Data->EmissiveColor.Connect(0,Light);
    if (Blend==BLEND_Translucent) Mat->SetShadingModel(MSM_Unlit);
    else Data->BaseColor.Connect(0,Tint);
    if (Blend!=BLEND_Opaque)
    {
        auto* UV=Node<UMaterialExpressionTextureCoordinate>(Mat,-790,280);
        auto* Style=Node<UMaterialExpressionScalarParameter>(Mat,-790,490);
        Style->ParameterName=TEXT("ImpactShape");
        auto* Mask=Node<UMaterialExpressionCustom>(Mat,-390,310);
        Mask->OutputType=CMOT_Float1;
        Mask->Inputs.SetNum(2);
        Mask->Inputs[0].InputName=TEXT("StampUV");
        Mask->Inputs[0].Input.Connect(0,UV);
        Mask->Inputs[1].InputName=TEXT("Style");
        Mask->Inputs[1].Input.Connect(0,Style);
        Mask->Code=TEXT(R"(
            float2 p=StampUV*2.0-1.0;
            float r=length(p);
            float a=atan2(p.y,p.x+0.00001);
            float ragged=r+0.07*sin(a*7)+0.052*cos(a*13)+0.04*sin(a*23);
            if (Style<0.5) return 1.0-smoothstep(0.69,0.81,ragged);
            if (Style<1.5) {
                float line=abs(sin(a*5.0+r*1.9+0.38*sin(a*7+r*8)));
                float branch=1.0-smoothstep(0.015,0.046,line*r);
                return max(1.0-smoothstep(0.10,0.23,ragged),branch*(1.0-smoothstep(0.43,0.84,ragged)));
            }
            if (Style<2.5) return 0.32*pow(saturate(1.0-r*r),2.5)*(0.9+0.1*sin(35*p.x)*cos(28*p.y));
            return 0.55*(1.0-smoothstep(0.013,0.082,abs(r-0.81)));
        )");
        if (Blend==BLEND_Masked) Data->OpacityMask.Connect(0,Mask);
        else Data->Opacity.Connect(0,Mask);
    }
    Mat->PostEditChange();
    return Save(Mat);
}

// Keep the authored variation in each map. A fully soaked surface still has
// different response on the stone, grout and puddle portions of the same UV.
static UMaterialExpression* InRain(UMaterial* Mat, UMaterialExpression* Source,
    UMaterialExpression* Amount, float WetScale, int32 Y)
{
    auto* Blend = Node<UMaterialExpressionLinearInterpolate>(Mat,-135,Y);
    Blend->ConstA = 1.f;
    Blend->ConstB = WetScale;
    Blend->Alpha.Connect(0,Amount);
    auto* Product = Node<UMaterialExpressionMultiply>(Mat,60,Y-105);
    Product->A.Connect(0,Source);
    Product->B.Connect(0,Blend);
    return Product;
}

static UMaterial* MakeMaterial(const FString& Name, const FObject& Spec,
                               TMap<FString,UTexture2D*>& Maps)
{
    bool bExists;
    const FString AssetName=Name==TEXT("Vista") ? TEXT("M_Vista_Panorama") : TEXT("M_")+Name;
    UMaterial* Mat = GetAsset<UMaterial>(AssetName,bExists);
    if (!Mat || bExists) return Mat;
    const auto& RGB = Spec->GetArrayField(TEXT("tint"));
    auto* Color = Node<UMaterialExpressionConstant3Vector>(Mat, -850, -240);
    Color->Constant = FLinearColor(RGB[0]->AsNumber(), RGB[1]->AsNumber(), RGB[2]->AsNumber());
    auto* Metal = Node<UMaterialExpressionConstant>(Mat, -230, 90);
    Metal->R = Spec->GetNumberField(TEXT("metal"));
    auto* Data = Mat->GetEditorOnlyData();
    Data->Metallic.Connect(0, Metal);
    Mat->TwoSided = Spec->GetBoolField(TEXT("two"));
    const FString Tile = Spec->GetStringField(TEXT("surface"));
    if (Name == TEXT("Vista"))
    {
        UTexture2D* Sky = LoadMap(TEXT("Nuvem"), false);
        UTexture2D* Clear = LoadMap(TEXT("Mantiqueira"), false);
        if (!Sky || !Clear) return nullptr;
        Mat->SetShadingModel(MSM_Unlit);
        Mat->TwoSided = true;
        // The overhead projection has no longitude seam or pole. Reuse its
        // clouds as the zenith of the clear-sky panorama, tinted blue.
        auto* Image = Node<UMaterialExpressionTextureSample>(Mat,-1720,20);
        Image->Texture = Sky;
        Image->SamplerType = SAMPLERTYPE_Color;
        Image->ConstCoordinate = 1;
        auto* Sunny = Node<UMaterialExpressionTextureSample>(Mat,-1340,390);
        Sunny->Texture = Clear;
        Sunny->SamplerType = SAMPLERTYPE_Color;
        Sunny->ConstCoordinate = 0;
        auto* Blue = Node<UMaterialExpressionConstant3Vector>(Mat,-1720,365);
        Blue->Constant = FLinearColor(.074f,.221f,.52f);
        auto* Zenith = Node<UMaterialExpressionMultiply>(Mat,-1340,120);
        Zenith->A.Connect(0,Image);
        Zenith->B.Connect(0,Blue);
        auto* Horizon = Node<UMaterialExpressionVertexColor>(Mat,-1330,790);
        auto* Panorama = Node<UMaterialExpressionLinearInterpolate>(Mat,-975,320);
        Panorama->A.Connect(0,Zenith);
        Panorama->B.Connect(0,Sunny);
        Panorama->Alpha.Connect(4,Horizon);
        auto* CloudGap = Node<UMaterialExpressionScalarParameter>(Mat,-780,570);
        CloudGap->ParameterName = TEXT("ClearSky");
        CloudGap->DefaultValue = 0.f;
        auto* SkyBlend = Node<UMaterialExpressionLinearInterpolate>(Mat,-510,215);
        SkyBlend->A.Connect(0,Image);
        SkyBlend->B.Connect(0,Panorama);
        SkyBlend->Alpha.Connect(0,CloudGap);
        auto* SkyTint = Node<UMaterialExpressionVectorParameter>(Mat,-475,-310);
        SkyTint->ParameterName = TEXT("SkyTint");
        SkyTint->DefaultValue = FLinearColor::White;
        auto* TintSky = Node<UMaterialExpressionMultiply>(Mat,-250,-100);
        TintSky->A.Connect(0,SkyBlend);
        TintSky->B.Connect(0,SkyTint);
        auto* Sunlight = Node<UMaterialExpressionMultiply>(Mat,-130,10);
        Sunlight->A.Connect(0,TintSky);
        Sunlight->ConstB = 4800.f;
        Data->EmissiveColor.Connect(0,InRain(Mat,Sunlight,RainParameter(Mat),.39f,200));
    }
    else if (Tile.IsEmpty())
    {
        auto* Rough = Node<UMaterialExpressionConstant>(Mat,-300,230);
        Rough->R = Spec->GetNumberField(TEXT("rough"));
        Data->Roughness.Connect(0,Rough);
        Data->BaseColor.Connect(0,Color);
        if (Name == TEXT("Parabrisa"))
        {
            Mat->BlendMode = BLEND_Translucent;
            auto* Glass = Node<UMaterialExpressionConstant>(Mat,-230,390);
            Glass->R = .4f;
            Data->Opacity.Connect(0,Glass);
        }
    }
    else
    {
        const FString D = Tile + TEXT("_D"), N = Tile + TEXT("_N");
        if (!Maps.Contains(D)) Maps.Add(D, LoadMap(D, false));
        if (!Maps.Contains(N)) Maps.Add(N, LoadMap(N, true));
        if (!Maps[D] || !Maps[N]) return nullptr;
        auto* Diffuse = Node<UMaterialExpressionTextureSample>(Mat,-850,40);
        Diffuse->Texture = Maps[D];
        Diffuse->SamplerType = SAMPLERTYPE_Color;
        auto* Normal = Node<UMaterialExpressionTextureSample>(Mat,-500,410);
        Normal->Texture = Maps[N];
        Normal->SamplerType = SAMPLERTYPE_Normal;
        auto* Tint = Node<UMaterialExpressionMultiply>(Mat,-350,-110);
        if (Tile == TEXT("Reboco"))
        {
            const FString LimeKey = TEXT("Cal");
            if (!Maps.Contains(LimeKey)) Maps.Add(LimeKey,LoadMap(LimeKey,false));
            if (!Maps[LimeKey]) return nullptr;
            auto* Paint = Node<UMaterialExpressionTextureSample>(Mat,-1160,-200);
            Paint->Texture = Maps[LimeKey];
            Paint->SamplerType = SAMPLERTYPE_Color;
            Tint->A.Connect(0,Paint);
        }
        else
        {
            Tint->A.Connect(0,Diffuse);
        }
        Tint->B.Connect(0,Color);
        auto* AO = Node<UMaterialExpressionVertexColor>(Mat,-400,-520);
        auto* Weather = Node<UMaterialExpressionMultiply>(Mat,-140,-230);
        Weather->A.Connect(0,Tint);
        Weather->B.Connect(0,AO);
        Data->Normal.Connect(0,Normal);
        auto* Rough = Node<UMaterialExpressionMultiply>(Mat,-340,225);
        Rough->A.Connect(4,Diffuse);
        Rough->ConstB = Tile == TEXT("Liga") ? Spec->GetNumberField(TEXT("rough"))/.42f : 1.f;
        // The first-person mesh and the target paint stay legible in all light.
        if (Name.StartsWith(TEXT("Car_")) || Name == TEXT("Alvo") || Name == TEXT("Giz"))
        {
            Data->BaseColor.Connect(0,Weather);
            Data->Roughness.Connect(0,Rough);
        }
        else
        {
            const bool bRoad = Tile == TEXT("Laje");
            const bool bPlant = Tile == TEXT("Folha") || Tile == TEXT("Coqueiro");
            const bool bTimber = Tile == TEXT("Tabua") || Tile == TEXT("Cedro") ||
                Tile == TEXT("Portal") || Tile == TEXT("OlivaCaixa") || Tile == TEXT("Casca");
            const bool bFabric = Tile == TEXT("Juta");
            auto* Amount = RainParameter(Mat);
            const float Brightness = bRoad ? .67f : (bTimber || bFabric ? .71f : .86f);
            const float Finish = bRoad ? .53f : (bPlant ? .48f : (bTimber ? .63f : .79f));
            Data->BaseColor.Connect(0,InRain(Mat,Weather,Amount,Brightness,-60));
            Data->Roughness.Connect(0,InRain(Mat,Rough,Amount,Finish,430));
        }
    }
    const float Glow = Spec->GetNumberField(TEXT("glow"));
    if (Glow > 0)
    {
        auto* Emission = Node<UMaterialExpressionMultiply>(Mat,-410,-300);
        Emission->A.Connect(0,Color);
        Emission->ConstB = Glow;
        Data->EmissiveColor.Connect(0,Emission);
    }
    Mat->PostEditChange();
    return Save(Mat) ? Mat : nullptr;
}

// The source is a single material-sorted triangle soup. Split it in the
// editor so a packaged build can actually remove individual collision bodies.
// Each triangle is assigned as a unit; a panel cannot leak into the next part.
struct FTruckFace
{
    HFVehicle::FPoint Cab[3]{};
    int32 Part=HFVehicle::Body;
    int32 Copies=1;

    void Read(const FString& Material,const float* Data)
    {
        for (int32 I=0; I<3; ++I)
        {
            const float* V=Data+I*8;
            Cab[I]=HFVehicle::ToCab(V[0],V[1],V[2]);
        }
        const bool Right=Cab[0].X>0;
        if (Material==TEXT("Parabrisa"))
            Part=FMath::Abs(Cab[0].X)<.85 ? HFVehicle::Windshield :
                 (Right ? HFVehicle::MirrorR : HFVehicle::MirrorL);
        else if (Material==TEXT("Vidro")) Part=HFVehicle::RearWindow;
        else if (Material==TEXT("Lanterna")) Part=Right ? HFVehicle::TailR : HFVehicle::TailL;
        else if (Material==TEXT("Lente") || (Material==TEXT("Cromo") && IsLampRib()))
            Part=Right ? HFVehicle::LampR : HFVehicle::LampL;
        else if (Material==TEXT("Lata"))
        {
            if (HFVehicle::RearPanel(Cab[0]) && HFVehicle::RearPanel(Cab[1]) &&
                HFVehicle::RearPanel(Cab[2])) Copies=4;
        }
        else
        {
            const int32 Index=HFVehicle::AtWheel(Cab[0]);
            if (Index>=0 && HFVehicle::AtWheel(Cab[1])==Index && HFVehicle::AtWheel(Cab[2])==Index)
            {
                // Mirror the same canonical wheel with a half-turn in game.
                Part=Index==2 ? HFVehicle::Wheel : INDEX_NONE;
            }
        }
    }

    bool IsLampRib() const
    {
        for (const auto& P : Cab)
            if (FMath::Abs(FMath::Abs(P.X)-.706)>.096 || P.Y>=-2.155 ||
                FMath::Abs(P.Z-.792)>.096) return false;
        return true;
    }

    FVector3f Position(const float* V,int32 Corner,int32 Copy,int32 Step) const
    {
        if (Copies==1 && Part!=HFVehicle::Wheel) return FVector3f(V[1],V[0],V[2])*100.f;
        const auto P=Part==HFVehicle::Wheel ? HFVehicle::WheelVertex(Cab[Corner],Step) :
            HFVehicle::RearRail(Cab[Corner],Copy);
        return FVector3f(float(P.Y),float(P.X),float(P.Z))*100.f;
    }
};

static bool MakeMesh(const FString& Folder, const FString& Name, const FObject& Spec,
                     const TMap<FString,UMaterial*>& Mats,int32 Part=INDEX_NONE,int32 Step=0,bool bMounted=false)
{
    if (Name==TEXT("Pickup") && Part==INDEX_NONE)
    {
        for (int32 I=0; I<HFVehicle::Count; ++I)
            for (int32 J=0; J<=(I==HFVehicle::Wheel ? HFVehicle::Steps : 0); ++J)
                if (!MakeMesh(Folder,Name,Spec,Mats,I,J)) return false;
        return true;
    }
    // The player bodies carry a gloved firing hand. Export only weapon
    // geometry for a machine-mounted copy; magazines are shared unchanged.
    if (!bMounted && (Name==TEXT("Body07") || Name==TEXT("Body09") || Name==TEXT("Body12")) &&
        !MakeMesh(Folder,Name,Spec,Mats,INDEX_NONE,0,true)) return false;
    const bool bVehicle=Part!=INDEX_NONE;
    const bool bLinked=Name==TEXT("Range") || Name==TEXT("Course") || Name==TEXT("Outpost") ||
        Name==TEXT("Urban") || Name==TEXT("Workshop") || Name==TEXT("Bot");
    bool bExists;
    // Keep previous V03 packages intact. The panoramic dome and the silencer
    // with rotation marks have changed since the initial import.
    const bool bHills=Name==TEXT("Hills");
    const FString AssetName = bVehicle ? FString::Printf(TEXT("SM_%s_%02d"),
        ANSI_TO_TCHAR(HFVehicle::Names[Part]),Step) : bHills ? TEXT("SM_Hills_Panorama") :
        Name==TEXT("Silencer") ? TEXT("SM_Silencer_Threaded") :
        bMounted ? TEXT("SM_Mounted")+Name : bLinked ? TEXT("SM_")+Name+TEXT("_Linked") : TEXT("SM_")+Name;
    UStaticMesh* Mesh = GetAsset<UStaticMesh>(AssetName,bExists);
    if (!Mesh || bExists) return Mesh != nullptr;
    const int32 Bytes = Spec->GetIntegerField(TEXT("bytes"));
    TArray<uint8> Packed;
    if (Bytes <= 0 || Bytes > 128*1024*1024 || Bytes%96 != 0 ||
        !FFileHelper::LoadFileToArray(Packed,*(Folder/(Name+TEXT(".hfm"))))) return false;
    TArray<float> Raw;
    Raw.SetNumUninitialized(Bytes/sizeof(float));
    if (!FCompression::UncompressMemory(NAME_Zlib,Raw.GetData(),Bytes,Packed.GetData(),Packed.Num()))
        return false;

    TArray<uint8> Tones;
    if (Name != TEXT("Plate") && !bHills)
    {
        const FString File = Folder/(Name+TEXT("_AO.hfm"));
        if (!FFileHelper::LoadFileToArray(Tones,*File) || Tones.Num() != Bytes/32*3) return false;
    }
    FStaticMeshSourceModel& Source = Mesh->AddSourceModel();
    Source.BuildSettings.bRecomputeNormals = Part==HFVehicle::Wheel;
    Source.BuildSettings.bRecomputeTangents = true;
    Source.BuildSettings.bGenerateLightmapUVs = false;
    Source.BuildSettings.bUseFullPrecisionUVs = true;
    FMeshDescription& Desc = *Mesh->CreateMeshDescription(0);
    FStaticMeshAttributes Attr(Desc);
    Attr.Register();
    auto Points = Attr.GetVertexPositions();
    auto Normals = Attr.GetVertexInstanceNormals();
    auto Colors = Attr.GetVertexInstanceColors();
    auto UV = Attr.GetVertexInstanceUVs();
    UV.SetNumChannels(bHills ? 2 : 1);
    auto Slots = Attr.GetPolygonGroupMaterialSlotNames();
    int32 Offset = 0;
    TArray<FVertexInstanceID> Corners;
    Corners.Reserve(3);
    for (const auto& Value : Spec->GetArrayField(TEXT("sections")))
    {
        const auto Section = Value->AsObject();
        const FString Key = Section->GetStringField(TEXT("material"));
        const int32 Count = Section->GetIntegerField(TEXT("vertices"));
        if (Count < 3 || Count%3 || Count > (Raw.Num()-Offset)/8 || !Mats.Contains(Key)) return false;
        if (bMounted && (Key==TEXT("Car_Glove") || Key==TEXT("Car_Sleeve") || Key==TEXT("Car_Webbing")))
        {
            Offset+=Count*8;
            continue;
        }
        const FName Slot(*Key);
        FPolygonGroupID Group;
        bool bHasFaces=false;
        for (int32 i=0; i<Count; i+=3, Offset+=24)
        {
            FTruckFace Face;
            if (bVehicle)
            {
                Face.Read(Key,&Raw[Offset]);
                if (Face.Part!=Part) continue;
            }
            if (!bHasFaces)
            {
                Mesh->GetStaticMaterials().Add(FStaticMaterial(Mats[Key],Slot,Slot));
                Group=Desc.CreatePolygonGroup();
                Slots[Group]=Slot;
                bHasFaces=true;
            }
            for (int32 Copy=0; Copy<Face.Copies; ++Copy)
            {
                Corners.Reset();
                for (int32 c=0; c<3; ++c)
                {
                    const float* V = &Raw[Offset+c*8];
                    const FVertexID Id = Desc.CreateVertex();
                    // Blender Y-forward to Unreal X-forward also flips handedness.
                    Points[Id] = Face.Position(V,c,Copy,Step);
                    const FVertexInstanceID Corner = Desc.CreateVertexInstance(Id);
                    Normals[Corner] = FVector3f(V[4],V[3],V[5]);
                    const int32 C = (Offset/8+c)*3;
                    UV.Set(Corner,0,FVector2f(V[6],V[7]));
                    if (bHills)
                    {
                        // V is still in Blender metres, before the Unreal axis swap.
                        UV.Set(Corner,1,FVector2f(.5f+.23f*V[0]/175.f,.5f-.43f*V[1]/175.f));
                        const float Radius=FMath::Max(1.f,FMath::Sqrt(V[0]*V[0]+V[1]*V[1]));
                        const float Front=(.2024f*V[0]+.9793f*V[1])/Radius;
                        const float Weight=FMath::SmoothStep(.01f,.145f,V[7])*FMath::SmoothStep(.39f,.64f,Front);
                        Colors[Corner]=FVector4f(1,1,1,Weight);
                    }
                    else
                    {
                        Colors[Corner] = Tones.IsEmpty() ? FVector4f(1,1,1,1) :
                            FVector4f(Tones[C]/255.f,Tones[C+1]/255.f,Tones[C+2]/255.f,1.f);
                    }
                    Corners.Add(Corner);
                }
                Desc.CreateTriangle(Group,Corners);
            }
        }
    }
    if (Offset!=Raw.Num() || Mesh->GetStaticMaterials().IsEmpty()) return false;
    Mesh->CommitMeshDescription(0);
    Mesh->CreateBodySetup();
    Mesh->GetBodySetup()->CollisionTraceFlag = CTF_UseComplexAsSimple;
    if (bVehicle) Mesh->GetBodySetup()->bDoubleSidedGeometry=true;
    TArray<FText> Errors;
    Mesh->Build(true, &Errors);
    for (const FText& Error : Errors)
    {
        UE_LOG(LogSerra, Warning, TEXT("%s"), *Error.ToString());
    }
    return Save(Mesh);
}

static bool Import()
{
    IFileManager::Get().MakeDirectory(*(FPaths::ProjectContentDir() / TEXT("Serra/V03")), true);
    FString Text;
    FObject Scene;
    if (!FFileHelper::LoadFileToString(Text,*(Root()/TEXT("scene.json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Scene) ||
        !Scene.IsValid() || Scene->GetIntegerField(TEXT("version")) != 1) return false;
    TMap<FString,UTexture2D*> Maps;
    TMap<FString,UMaterial*> Materials;
    if (!MakeRainMaterial() || !MakeCraterMaterial()) return false;
    if (!MakeImpactMaterial(TEXT("M_HFChip"),BLEND_Opaque) ||
        !MakeImpactMaterial(TEXT("M_HFMark"),BLEND_Masked) ||
        !MakeImpactMaterial(TEXT("M_HFMist"),BLEND_Translucent)) return false;
    for (const auto& Pair : Scene->GetObjectField(TEXT("materials"))->Values)
    {
        UMaterial* Mat = MakeMaterial(Pair.Key,Pair.Value->AsObject(),Maps);
        if (!Mat) return false;
        Materials.Add(Pair.Key,Mat);
    }
    const auto ReadMeshes = [&Materials](const FObject& Manifest,const FString& Folder)
    {
        if (!Manifest.IsValid() || !Manifest->HasTypedField<EJson::Object>(TEXT("meshes"))) return false;
        for (const auto& Pair : Manifest->GetObjectField(TEXT("meshes"))->Values)
        {
            UE_LOG(LogSerra, Display, TEXT("Serra: %s / %s"), *Folder,*Pair.Key);
            if (!MakeMesh(Folder,Pair.Key,Pair.Value->AsObject(),Materials)) return false;
        }
        return true;
    };
    if (!ReadMeshes(Scene,Root()/TEXT("Meshes"))) return false;
    for (const TCHAR* Extra : {TEXT("Campus/areas.json"),TEXT("Armory/arms.json")})
    {
        const FString Path = Root()/Extra;
        FObject Additions;
        if (!FFileHelper::LoadFileToString(Text,*Path) ||
            !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Additions) ||
            !ReadMeshes(Additions,FPaths::GetPath(Path)))
        {
            UE_LOG(LogSerra,Error,TEXT("Falha ao ler %s"),*Path);
            return false;
        }
    }
    return true;
}
}

class FSerraEditorModule final : public IModuleInterface
{
public:
    virtual void StartupModule() override
    {
        if (!GIsEditor || IsRunningCommandlet()) return;
        if (Serra::Import())
        {
            UE_LOG(LogSerra, Display, TEXT("Serra assets ready"));
        }
        else
        {
            UE_LOG(LogSerra, Error, TEXT("Serra import failed. Check Field/ and Content/Serra/V03/"));
        }
    }
};
IMPLEMENT_MODULE(FSerraEditorModule, SerraEditor)
