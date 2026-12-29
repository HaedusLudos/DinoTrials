#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Actor.h"
#include "DinoGame.generated.h"

class UStaticMeshComponent;
class UCameraComponent;
class ADirectionalLight;
class AExponentialHeightFog;

UENUM()
enum class EFieldKind : uint8 { Leaves, Sticks, Stone, PlantFood, Fish, Water, Shelter, Creature, Scenery };

UCLASS()
class DINOTRIALS_API AFieldObject : public AActor
{
    GENERATED_BODY()
public:
    AFieldObject();
    void Configure(EFieldKind InKind, const FString& InName, FVector Scale, FLinearColor Color, bool bRound);
    EFieldKind Kind = EFieldKind::Scenery;
    FString Label;
    FString LocationId;
    UPROPERTY() UStaticMeshComponent* Mesh;
};

UCLASS()
class DINOTRIALS_API ADinoSurvivor : public ACharacter
{
    GENERATED_BODY()
public:
    ADinoSurvivor();
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    UPROPERTY() UCameraComponent* Camera;
    float Hunger = 100, Thirst = 100, Energy = 100, Temperature = 37;
    int32 Leaves = 0, Sticks = 0, Stone = 0, Food = 0, Water = 2, Tools = 0;
    int32 Credits = 0, TargetIndex = 0, LocationIndex = 0, KitIndex = 0;
    bool bSettings = false;
    int32 VideoLevel = 2, AudioLevel = 2, SensitivityLevel = 2;
    bool bHunter = false, bSheltered = false, bSprint = false;
    TArray<FVector> Shelters;
    FVector SurvivalPosition = FVector::ZeroVector;
    FRotator SurvivalRotation = FRotator::ZeroRotator;
    FString Message;
    float MessageTime = 0;
    void Notify(const FString& Text);
    AFieldObject* Focus() const;
    void Interact();
    void Craft();
    void Shelter();
    void Eat();
    void Drink();
    void ToggleMode();
    void NextTarget();
    void NextLocation();
    void NextKit();
    void ToggleSettings();
    void SettingVideo();
    void SettingAudio();
    void SettingGameplay();
    void TurnLook(float Value);
    void PitchLook(float Value);
    void SprintStart();
    void SprintStop();
    void MoveForward(float Value);
    void MoveRight(float Value);
    FString TargetName() const;
    FString LocationName() const;
    FString KitName() const;
};

UCLASS()
class DINOTRIALS_API ADinoGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ADinoGameMode();
    virtual void BeginPlay() override;
    virtual void RestartPlayer(AController* NewPlayer) override;
    virtual void Tick(float DeltaSeconds) override;
    UPROPERTY() ADirectionalLight* Sun = nullptr;
    UPROPERTY() AExponentialHeightFog* Fog = nullptr;
    static float DayFraction(float Seconds);
    static int32 DayNumber(float Seconds);
    static bool IsWet(float Seconds);
    static float AmbientTemperature(float Seconds);
};

UCLASS()
class DINOTRIALS_API ADinoHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
