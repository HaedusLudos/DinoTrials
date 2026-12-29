#include "DinoGame.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InputComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/App.h"
#include "EngineUtils.h"

AFieldObject::AFieldObject()
{
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FieldMesh"));
    SetRootComponent(Mesh);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
}
void AFieldObject::Configure(EFieldKind InKind, const FString& InName, FVector Scale, FLinearColor Color, bool bRound)
{
    Kind = InKind;
    Label = InName;
    UStaticMesh* Shape = LoadObject<UStaticMesh>(nullptr, bRound ? TEXT("/Engine/BasicShapes/Sphere.Sphere") : TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Shape) Mesh->SetStaticMesh(Shape);
    SetActorScale3D(Scale);
    if (UMaterialInstanceDynamic* Mat = Mesh->CreateAndSetMaterialInstanceDynamic(0))
        Mat->SetVectorParameterValue(TEXT("Color"), Color);
}

ADinoSurvivor::ADinoSurvivor()
{
    PrimaryActorTick.bCanEverTick = true;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPerson"));
    Camera->SetupAttachment(GetCapsuleComponent());
    Camera->SetRelativeLocation(FVector(0,0,64));
    Camera->bUsePawnControlRotation = true;
    bUseControllerRotationYaw = true;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
    GetCharacterMovement()->MaxWalkSpeed = 420;
}
void ADinoSurvivor::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("Forward"), this, &ADinoSurvivor::MoveForward);
    Input->BindAxis(TEXT("Right"), this, &ADinoSurvivor::MoveRight);
    Input->BindAxis(TEXT("Turn"), this, &ADinoSurvivor::TurnLook);
    Input->BindAxis(TEXT("Look"), this, &ADinoSurvivor::PitchLook);
    Input->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ADinoSurvivor::JumpOrFish);
    Input->BindKey(EKeys::SpaceBar, IE_Released, this, &ACharacter::StopJumping);
    Input->BindKey(EKeys::LeftShift, IE_Pressed, this, &ADinoSurvivor::SprintStart);
    Input->BindKey(EKeys::LeftShift, IE_Released, this, &ADinoSurvivor::SprintStop);
    Input->BindKey(EKeys::E, IE_Pressed, this, &ADinoSurvivor::Interact);
    Input->BindKey(EKeys::C, IE_Pressed, this, &ADinoSurvivor::ToggleCraftMenu);
    Input->BindKey(EKeys::Up, IE_Pressed, this, &ADinoSurvivor::PreviousRecipe);
    Input->BindKey(EKeys::Down, IE_Pressed, this, &ADinoSurvivor::NextRecipe);
    Input->BindKey(EKeys::Enter, IE_Pressed, this, &ADinoSurvivor::ConfirmRecipe);
    Input->BindKey(EKeys::LeftControl, IE_Pressed, this, &ADinoSurvivor::CrouchStart);
    Input->BindKey(EKeys::LeftControl, IE_Released, this, &ADinoSurvivor::CrouchStop);
    Input->BindKey(EKeys::G, IE_Pressed, this, &ADinoSurvivor::PlaceFurniture);
    Input->BindKey(EKeys::Z, IE_Pressed, this, &ADinoSurvivor::Sleep);
    Input->BindKey(EKeys::B, IE_Pressed, this, &ADinoSurvivor::Shelter);
    Input->BindKey(EKeys::F, IE_Pressed, this, &ADinoSurvivor::Eat);
    Input->BindKey(EKeys::R, IE_Pressed, this, &ADinoSurvivor::Drink);
    Input->BindKey(EKeys::H, IE_Pressed, this, &ADinoSurvivor::ToggleMode);
    Input->BindKey(EKeys::T, IE_Pressed, this, &ADinoSurvivor::NextTarget);
    Input->BindKey(EKeys::L, IE_Pressed, this, &ADinoSurvivor::NextLocation);
    Input->BindKey(EKeys::K, IE_Pressed, this, &ADinoSurvivor::NextKit);
    Input->BindKey(EKeys::P, IE_Pressed, this, &ADinoSurvivor::ToggleSettings);
    Input->BindKey(EKeys::N, IE_Pressed, this, &ADinoSurvivor::AdvanceTime);
    Input->BindKey(EKeys::One, IE_Pressed, this, &ADinoSurvivor::SettingVideo);
    Input->BindKey(EKeys::Two, IE_Pressed, this, &ADinoSurvivor::SettingAudio);
    Input->BindKey(EKeys::Three, IE_Pressed, this, &ADinoSurvivor::SettingGameplay);
}
void ADinoSurvivor::MoveForward(float V)
{
    if (bCraftMenu || bSettings || bFishing || Health <= 0.f) return;
    if (Controller) AddMovementInput(FRotationMatrix(FRotator(0,Controller->GetControlRotation().Yaw,0)).GetUnitAxis(EAxis::X), V);
}
void ADinoSurvivor::MoveRight(float V)
{
    if (bCraftMenu || bSettings || bFishing || Health <= 0.f) return;
    if (Controller) AddMovementInput(FRotationMatrix(FRotator(0,Controller->GetControlRotation().Yaw,0)).GetUnitAxis(EAxis::Y), V);
}
void ADinoSurvivor::TurnLook(float V) { AddControllerYawInput(V * (0.4f + 0.3f * SensitivityLevel)); }
void ADinoSurvivor::PitchLook(float V) { AddControllerPitchInput(V * (0.4f + 0.3f * SensitivityLevel)); }
void ADinoSurvivor::ToggleSettings() { if (bFishing) return; bSettings = !bSettings; if (bSettings) bCraftMenu = false; }
void ADinoSurvivor::AdvanceTime()
{
    if (!bSettings)
        if (ADinoGameMode* Mode = Cast<ADinoGameMode>(GetWorld()->GetAuthGameMode()))
        {
            Mode->AdvanceClock();
            Notify(TEXT("Time advanced by six hours."));
        }
}
void ADinoSurvivor::SettingVideo()
{
    if (!bSettings) return;
    VideoLevel = (VideoLevel + 1) % 4;
    if (UGameUserSettings* S = GEngine->GetGameUserSettings())
    {
        S->SetOverallScalabilityLevel(VideoLevel);
        S->ApplySettings(false);
    }
}
void ADinoSurvivor::SettingAudio()
{
    if (!bSettings) return;
    AudioLevel = (AudioLevel + 1) % 5;
    FApp::SetVolumeMultiplier(AudioLevel * 0.25f);
}
void ADinoSurvivor::SettingGameplay() { if (bSettings) SensitivityLevel = (SensitivityLevel + 1) % 5; }
void ADinoSurvivor::SprintStart() { bSprint = true; }
void ADinoSurvivor::SprintStop() { bSprint = false; }
void ADinoSurvivor::Tick(float D)
{
    Super::Tick(D);
    if (MessageTime > 0) MessageTime -= D;
    const bool MovingFast = bSprint && !bIsCrouched && Energy > 5 && GetVelocity().Size2D() > 10;
    GetCharacterMovement()->MaxWalkSpeed = MovingFast ? 680 : (Energy < 15 ? 260 : 420);
    GetCharacterMovement()->MaxWalkSpeedCrouched = 200;
    if (!bHunter)
    {
        AdvanceNeeds(D, MovingFast);
        if (bFishing) FishingTime += D;
        AwarenessTimer += D;
        if (AwarenessTimer >= 0.25f)
        {
            UpdateAwareness(AwarenessTimer);
            AwarenessTimer = 0.f;
        }
        bSheltered = false;
        for (const FVector& S : Shelters)
            if (FVector::DistSquared2D(GetActorLocation(), S) < FMath::Square(220.f) && FMath::Abs(GetActorLocation().Z-S.Z) < 300)
                { bSheltered = true; break; }
        const float Ambient = ADinoGameMode::AmbientTemperature(ADinoGameMode::CycleTime(GetWorld()));
        float Target = 37.f + (Ambient - 22.f) * 0.13f;
        if (bSheltered) Target = FMath::Lerp(Target, 37.f, 0.7f);
        if (Crafted[static_cast<int32>(ERecipeItem::LeafPoncho)] > 0 && Target < 37.f)
            Target = FMath::Lerp(Target, 37.f, 0.45f);
        Temperature = FMath::FInterpTo(Temperature, Target, D, 0.05f);
    }
}
void ADinoSurvivor::Notify(const FString& S) { Message = S; MessageTime = 4; }
AFieldObject* ADinoSurvivor::Focus() const
{
    if (!Controller) return nullptr;
    FVector Start; FRotator Rot;
    Controller->GetPlayerViewPoint(Start, Rot);
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(FieldInteraction), false, this);
    const float Reach = bHunter ? 400.f + 100.f * KitIndex : 400.f;
    if (GetWorld()->LineTraceSingleByChannel(Hit, Start, Start + Rot.Vector() * Reach, ECC_Visibility, Params))
        return Cast<AFieldObject>(Hit.GetActor());
    return nullptr;
}
FString ADinoSurvivor::TargetName() const
{
    static const TCHAR* Names[] = {TEXT("Coelophysis"), TEXT("Plateosaurus"), TEXT("Stegosaurus")};
    return Names[TargetIndex];
}
FString ADinoSurvivor::LocationName() const { return LocationIndex == 0 ? TEXT("Triassic floodplain") : TEXT("Jurassic ridge"); }
FString ADinoSurvivor::KitName() const
{
    static const TCHAR* Names[] = {TEXT("Survey kit"), TEXT("Tracking kit"), TEXT("Expedition kit")};
    return Names[KitIndex];
}
void ADinoSurvivor::Interact()
{
    if (bSettings || bCraftMenu || Health <= 0.f) return;
    if (bFishing) { FishingAttempt(); return; }
    AFieldObject* Obj = Focus();
    if (!Obj) { Notify(TEXT("Move closer and aim at an object.")); return; }
    if (bHunter)
    {
        if (Obj->Kind == EFieldKind::Creature && Obj->Label == TargetName() &&
            Obj->LocationId == (LocationIndex == 0 ? TEXT("Triassic") : TEXT("Jurassic")))
        {
            Credits += 10;
            Notify(TEXT("Survey recorded. +10 credits."));
            Obj->Destroy();
        }
        else Notify(TEXT("Select the matching target and location."));
        return;
    }
    switch (Obj->Kind)
    {
    case EFieldKind::Leaves: ++Leaves; break;
    case EFieldKind::Sticks: ++Sticks; break;
    case EFieldKind::Stone: ++Stone; break;
    case EFieldKind::PlantFood: ++Food; break;
    case EFieldKind::Water: ++Water; break;
    case EFieldKind::Fish:
        if (Crafted[static_cast<int32>(ERecipeItem::Spear)] < 1) { Notify(TEXT("A spear is required to start fishing.")); return; }
        bFishing = true; FishingTime = 0.f; FishingHits = 0; FishingSpot = Obj;
        Notify(TEXT("Press E or Space when the marker enters the green zone."));
        return;
    case EFieldKind::Bed: Sleep(); return;
    case EFieldKind::Tanner: Notify(TEXT("Tanner workstation placed.")); return;
    default: Notify(TEXT("Nothing to gather here.")); return;
    }
    Notify(TEXT("Collected ") + Obj->Label);
    Obj->Harvest();
}
void ADinoSurvivor::Eat()
{
    if (!bHunter && Food > 0) { --Food; Hunger = FMath::Min(100.f,Hunger+30); Notify(TEXT("Ate food.")); }
    else Notify(TEXT("No food available."));
}
void ADinoSurvivor::Drink()
{
    if (!bHunter && Water > 0) { --Water; Thirst = FMath::Min(100.f,Thirst+35); Notify(TEXT("Drank stored water.")); }
    else Notify(TEXT("No stored water available."));
}
void ADinoSurvivor::ToggleMode()
{
    if (bSettings || bCraftMenu || bFishing || Health <= 0.f) return;
    bHunter = !bHunter;
    if (bHunter)
    {
        SurvivalPosition = GetActorLocation();
        SurvivalRotation = Controller ? Controller->GetControlRotation() : GetActorRotation();
        const FVector Arrival = LocationIndex == 0 ? FVector(1300,1200,120) : FVector(-1050,1200,120);
        SetActorLocation(Arrival, false, nullptr, ETeleportType::TeleportPhysics);
        if (Controller) Controller->SetControlRotation(FRotator(0, LocationIndex == 0 ? 0 : 180, 0));
        Notify(TEXT("Hunter survey mode."));
    }
    else
    {
        SetActorLocation(SurvivalPosition, false, nullptr, ETeleportType::TeleportPhysics);
        if (Controller) Controller->SetControlRotation(SurvivalRotation);
        Notify(TEXT("Survival mode."));
    }
}

void ADinoSurvivor::NextLocation()
{
    if (bHunter)
    {
        LocationIndex = 1-LocationIndex;
        TargetIndex = LocationIndex == 0 ? 0 : 2;
        const FVector Arrival = LocationIndex == 0 ? FVector(1300,1200,120) : FVector(-1050,1200,120);
        SetActorLocation(Arrival, false, nullptr, ETeleportType::TeleportPhysics);
        if (Controller) Controller->SetControlRotation(FRotator(0, LocationIndex == 0 ? 0 : 180, 0));
        Notify(TEXT("Expedition location changed."));
    }
}
void ADinoSurvivor::NextKit()
{
    if (!bHunter) return;
    int32 Next = (KitIndex+1)%3;
    if (Next == 0 || Credits >= Next*20) KitIndex = Next;
    else Notify(TEXT("Earn more survey credits to unlock this kit."));
}

void ADinoSurvivor::NextTarget()
{
    if (bHunter && LocationIndex == 0) TargetIndex = (TargetIndex+1)%2;
}
