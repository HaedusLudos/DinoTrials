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
enum class EFieldKind : uint8 { Leaves, Sticks, Stone, PlantFood, Fish, Water, Shelter, Creature, Scenery, Floor, Wall, Ceiling, Bed, Tanner };

enum class ERecipeItem : uint8 { Spear, Sharpstone, Bed, LeafPoncho, Tanner, Hatchet, Count };
struct FDinoRecipe
{
    const TCHAR* Name;
    int32 Leaves, Sticks, Stone;
};
const FDinoRecipe& DinoRecipe(ERecipeItem Item);

UCLASS()
class DINOTRIALS_API AFieldObject : public AActor
{
    GENERATED_BODY()
public:
    AFieldObject();
    void Configure(EFieldKind InKind, const FString& InName, FVector Scale, FLinearColor Color, bool bRound);
    void AddModelPart(const TCHAR* Shape, FVector Offset, FVector Size, FRotator Rotation, FLinearColor Color);
    void AddCreatureModel();
    void AddFurnitureModel();
    void AddItemPreview();
    void Harvest();
    void Restore();
    float Awareness = 0.f;
    FTimerHandle RestoreTimer;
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
    float Hunger = 100, Thirst = 100, Energy = 100, Temperature = 37, Health = 100;
    int32 Leaves = 0, Sticks = 0, Stone = 0, Food = 0, Water = 2, Tools = 0;
    int32 Credits = 0, TargetIndex = 0, LocationIndex = 0, KitIndex = 0;
    bool bSettings = false;
    bool bCraftMenu = false, bCrouching = false, bFishing = false;
    int32 RecipeIndex = 0, BuildStep = 0, FishingHits = 0;
    int32 Crafted[static_cast<int32>(ERecipeItem::Count)] = {};
    float FishingTime = 0.f, Detection = 0.f, AwarenessTimer = 0.f;
    TWeakObjectPtr<AFieldObject> FishingSpot;
    struct FBuildSite { FVector Center; int32 Walls = 0; bool bRoof = false; };
    TArray<FBuildSite> BuildSites;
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
    void ToggleCraftMenu();
    void PreviousRecipe();
    void NextRecipe();
    void ConfirmRecipe();
    void CrouchStart();
    void CrouchStop();
    void JumpOrFish();
    void FishingAttempt();
    void PlaceFurniture();
    void Sleep();
    void UpdateAwareness(float DeltaSeconds);
    void AdvanceNeeds(float DeltaSeconds, bool bRunning);
    void Shelter();
    void Eat();
    void Drink();
    void ToggleMode();
    void NextTarget();
    void NextLocation();
    void NextKit();
    void ToggleSettings();
    void AdvanceTime();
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
    UPROPERTY() ADirectionalLight* Moon = nullptr;
    UPROPERTY() ADirectionalLight* NightFill = nullptr;
    float TimeOffset = 0.f;
    void InitializeLighting();
    void UpdateLighting();
    void AdvanceClock();
    static float CycleTime(const UWorld* World);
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
