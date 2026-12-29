#include "DinoGame.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/App.h"

ADinoGameMode::ADinoGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 1.f;
    DefaultPawnClass = ADinoSurvivor::StaticClass();
    HUDClass = ADinoHUD::StaticClass();
}
void ADinoGameMode::RestartPlayer(AController* C)
{
    if (!C) return;
    APawn* Pawn = SpawnDefaultPawnAtTransform(C, FTransform(FRotator(0,0,0), FVector(0,0,120)));
    if (Pawn) { C->Possess(Pawn); SetPlayerDefaults(Pawn); }
}
void ADinoGameMode::BeginPlay()
{
    Super::BeginPlay();
    auto Place = [this](EFieldKind Kind, const TCHAR* Name, FVector Pos, FVector Size, FLinearColor Color, bool Round)
    {
        FActorSpawnParameters P;
        P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        AFieldObject* Obj = GetWorld()->SpawnActor<AFieldObject>(Pos, FRotator::ZeroRotator, P);
        if (Obj) Obj->Configure(Kind, Name, Size, Color, Round);
        return Obj;
    };
    const FLinearColor Ground(0.22,0.32,0.12), Rock(0.32,0.30,0.26), Green(0.12,0.42,0.12);
    Place(EFieldKind::Scenery,TEXT("Ground"),FVector(0,0,-50),FVector(100,100,1),Ground,false);
    for (int32 I=0; I<8; ++I)
    {
        float Y = (I-4)*130.f;
        Place(EFieldKind::Leaves,TEXT("Leaves"),FVector(250,Y,35),FVector(.65,.65,.7),Green,true);
        Place(EFieldKind::Sticks,TEXT("Sticks"),FVector(500,Y,15),FVector(.8,.18,.3),FLinearColor(.38,.22,.08),false);
        Place(EFieldKind::Stone,TEXT("Stone"),FVector(750,Y,20),FVector(.45,.45,.4),Rock,true);
        Place(EFieldKind::PlantFood,TEXT("Edible plant"),FVector(1000,Y,30),FVector(.5,.5,.6),FLinearColor(.65,.22,.12),true);
        Place(EFieldKind::Water,TEXT("Fresh water"),FVector(1200,Y,12),FVector(.55,.55,.24),FLinearColor(.05,.35,.65),true);
        Place(EFieldKind::Fish,TEXT("Fishing spot"),FVector(1400,Y,8),FVector(.7,.7,.16),FLinearColor(.05,.35,.65),true);
    }
    // A simple cave entrance made from solid blocks.
    Place(EFieldKind::Scenery,TEXT("Cave wall"),FVector(2300,-230,180),FVector(9,2,3.6),Rock,false);
    Place(EFieldKind::Scenery,TEXT("Cave wall"),FVector(2300,230,180),FVector(9,2,3.6),Rock,false);
    Place(EFieldKind::Scenery,TEXT("Cave roof"),FVector(2300,0,390),FVector(9,6.6,1),Rock,false);
    Place(EFieldKind::Scenery,TEXT("Cave back"),FVector(2780,0,170),FVector(1,6,3.4),Rock,false);
    for (int32 I=0; I<5; ++I)
    {
        float Y = 1200 + I*600.f;
        AFieldObject* A = Place(EFieldKind::Creature,TEXT("Coelophysis"),FVector(1800,Y,50),FVector(2,.65,1),FLinearColor(.6,.4,.16),true);
        AFieldObject* B = Place(EFieldKind::Creature,TEXT("Plateosaurus"),FVector(2400,Y,150),FVector(5,2,3),FLinearColor(.38,.48,.18),true);
        AFieldObject* C = Place(EFieldKind::Creature,TEXT("Stegosaurus"),FVector(-1800,Y,120),FVector(5,2,2.4),FLinearColor(.45,.28,.15),true);
        if (A) A->LocationId = TEXT("Triassic");
        if (B) B->LocationId = TEXT("Triassic");
        if (C) C->LocationId = TEXT("Jurassic");
    }
    Sun = GetWorld()->SpawnActor<ADirectionalLight>(FVector(0,0,3000),FRotator(-50,-35,0));
    if (Sun) { Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable); Sun->GetLightComponent()->SetIntensity(6); }
    Fog = GetWorld()->SpawnActor<AExponentialHeightFog>();
    ASkyLight* Sky = GetWorld()->SpawnActor<ASkyLight>();
    if (Sky) { Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable); Sky->GetLightComponent()->SetIntensity(1.2f); }
}

float ADinoGameMode::DayFraction(float S) { return FMath::Fmod(S / 1200.f + 0.25f, 1.f); }
int32 ADinoGameMode::DayNumber(float S) { return FMath::FloorToInt(S / 1200.f); }
bool ADinoGameMode::IsWet(float S) { return (DayNumber(S) % 4) == 2; }
float ADinoGameMode::AmbientTemperature(float S)
{
    const float Season = FMath::Sin((DayNumber(S) % 28) * (2.f * PI / 28.f));
    return 37.f + 0.6f * Season + 0.5f * FMath::Sin(DayFraction(S) * 2.f * PI) - (IsWet(S) ? 0.4f : 0.f);
}
void ADinoGameMode::Tick(float D)
{
    Super::Tick(D);
    float S = GetWorld()->GetTimeSeconds();
    float Phase = DayFraction(S);
    if (Sun)
    {
        Sun->SetActorRotation(FRotator(Phase*360.f-90.f,-35,0));
        Sun->GetLightComponent()->SetIntensity(FMath::Max(0.05f, 6.f * FMath::Sin(Phase*2.f*PI)));
    }
    if (Fog) Fog->GetComponent()->SetFogDensity(IsWet(S) ? 0.035f : 0.008f);
}

void ADinoHUD::DrawHUD()
{
    Super::DrawHUD();
    ADinoSurvivor* P = Cast<ADinoSurvivor>(GetOwningPawn());
    if (!P || !Canvas) return;
    if (P->bSettings)
    {
        DrawRect(FLinearColor(.01,.02,.01,.9),12,12,540,170);
        DrawText(TEXT("SETTINGS | P close"),FLinearColor::White,24,25,GEngine->GetSmallFont(),1.2f,false);
        DrawText(FString::Printf(TEXT("1 Video quality: %d / 3"),P->VideoLevel),FLinearColor::White,24,55,GEngine->GetSmallFont(),1.1f,false);
        DrawText(FString::Printf(TEXT("2 Audio volume: %d%%"),P->AudioLevel*25),FLinearColor::White,24,80,GEngine->GetSmallFont(),1.1f,false);
        DrawText(FString::Printf(TEXT("3 Look sensitivity: %d / 4"),P->SensitivityLevel),FLinearColor::White,24,105,GEngine->GetSmallFont(),1.1f,false);
        return;
    }
    DrawRect(FLinearColor(0.015,0.025,0.02,0.78), 12, 12, 590, P->bHunter ? 250 : 315);
    float Line = 30;
    auto Row = [this,&Line](const FString& S, FLinearColor C)
    {
        DrawText(S,C,24,Line, GEngine->GetSmallFont(),1.1f,false);
        Line += 25;
    };
    Row(P->bHunter ? TEXT("DINOTRIALS | HUNTER SURVEY") : TEXT("DINOTRIALS | SURVIVAL"),FLinearColor(.65,.9,.42));
    if (P->bHunter)
    {
        Row(TEXT("Target: ") + P->TargetName() + TEXT("   [T]"),FLinearColor::White);
        Row(TEXT("Location: ") + P->LocationName() + TEXT("   [L]"),FLinearColor::White);
        Row(TEXT("Field kit: ") + P->KitName() + TEXT("   [K]"),FLinearColor::White);
        Row(FString::Printf(TEXT("Survey credits: %d | Kit unlocks: 20 / 40"),P->Credits),FLinearColor::White);
        Row(TEXT("Aim at a matching creature and press E to survey."),FLinearColor::White);
    }
    else
    {
        Row(FString::Printf(TEXT("Hunger %.0f   Thirst %.0f   Energy %.0f"),P->Hunger,P->Thirst,P->Energy),FLinearColor::White);
        Row(FString::Printf(TEXT("Body temperature %.1f C"),P->Temperature),FLinearColor::White);
        Row(FString::Printf(TEXT("Leaves %d  Sticks %d  Stone %d"),P->Leaves,P->Sticks,P->Stone),FLinearColor::White);
        Row(FString::Printf(TEXT("Food %d  Water %d  Tools %d"),P->Food,P->Water,P->Tools),FLinearColor::White);
        Row(TEXT("C craft | B shelter | F eat | R drink"),FLinearColor::White);
        Row(TEXT("E gather / collect water / fish with tool"),FLinearColor::White);
    }
    Row(TEXT("WASD move | Mouse look | Shift sprint | Space jump"),FLinearColor(.7,.8,.7));
    Row(FString::Printf(TEXT("Day %d | Moon %d/28 | %s"), ADinoGameMode::DayNumber(GetWorld()->GetTimeSeconds())+1, ADinoGameMode::DayNumber(GetWorld()->GetTimeSeconds())%28+1, ADinoGameMode::IsWet(GetWorld()->GetTimeSeconds()) ? TEXT("Wet haze") : TEXT("Clear")),FLinearColor(.7,.8,.7));
    Row(TEXT("H switch mode | P settings"),FLinearColor(.7,.8,.7));
    DrawText(TEXT("+"),FLinearColor::White,Canvas->ClipX*.5f-4,Canvas->ClipY*.5f-8,GEngine->GetSmallFont(),1,false);
    if (AFieldObject* Obj = P->Focus())
        DrawText(Obj->Label,FLinearColor::White,Canvas->ClipX*.5f+15,Canvas->ClipY*.5f,GEngine->GetSmallFont(),1,false);
    if (P->MessageTime > 0)
        DrawText(P->Message,FLinearColor::White,24,320,GEngine->GetSmallFont(),1.2f,false);
}
