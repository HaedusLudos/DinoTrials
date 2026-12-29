#include "DinoGame.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "EngineUtils.h"

void AFieldObject::AddModelPart(const TCHAR* Shape, FVector Offset, FVector Size, FRotator Rotation, FLinearColor Color)
{
    UStaticMesh* Asset = LoadObject<UStaticMesh>(nullptr, Shape);
    if (!Asset) return;
    UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
    AddInstanceComponent(Part);
    Part->SetStaticMesh(Asset);
    Part->SetupAttachment(Mesh);
    Part->SetRelativeLocation(Offset);
    Part->SetRelativeRotation(Rotation);
    Part->SetRelativeScale3D(Size);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->RegisterComponent();
    if (UMaterialInstanceDynamic* Mat = Part->CreateAndSetMaterialInstanceDynamic(0))
        Mat->SetVectorParameterValue(TEXT("Color"), Color);
}

void AFieldObject::AddCreatureModel()
{
    const TCHAR* Sphere = TEXT("/Engine/BasicShapes/Sphere.Sphere");
    const TCHAR* Cube = TEXT("/Engine/BasicShapes/Cube.Cube");
    const TCHAR* Cone = TEXT("/Engine/BasicShapes/Cone.Cone");
    const FLinearColor Skin(0.32f,0.42f,0.18f), Dark(0.12f,0.17f,0.07f);
    // Raise the body so the feet meet the ground.
    AddActorWorldOffset(FVector(0,0,40.f * GetActorScale3D().Z));
    AddModelPart(Sphere, FVector(48,0,18), FVector(0.5f,0.65f,0.65f), FRotator::ZeroRotator, Skin);
    AddModelPart(Sphere, FVector(67,0,23), FVector(0.42f,0.55f,0.38f), FRotator::ZeroRotator, Skin);
    AddModelPart(Cone, FVector(-66,0,8), FVector(0.5f,0.55f,0.85f), FRotator(-90,0,0), Skin);
    const bool bStego = Label == TEXT("Stegosaurus");
    for (float X : (bStego ? TArray<float>{-25.f,22.f} : TArray<float>{-20.f}))
        for (float Y : {-23.f, 23.f})
            AddModelPart(Cube, FVector(X,Y,-55), FVector(0.16f,0.2f,0.7f), FRotator::ZeroRotator, Dark);
    if (!bStego)
    {
        AddModelPart(Sphere, FVector(38,0,25), FVector(0.4f,0.45f,0.7f), FRotator(30,0,0), Skin);
        for (float Y : {-30.f, 30.f})
            AddModelPart(Cube, FVector(35,Y,-20), FVector(0.1f,0.12f,0.4f), FRotator(20,0,0), Dark);
    }
    for (float Y : {-28.f, 28.f})
        AddModelPart(Sphere, FVector(65,Y,30), FVector(0.09f,0.1f,0.12f), FRotator::ZeroRotator, FLinearColor(0.03f,0.025f,0.01f));
    if (Label == TEXT("Stegosaurus"))
        for (int32 I=0; I<5; ++I)
            AddModelPart(Cone, FVector(-32+I*16,0,48), FVector(0.25f,0.35f,0.55f), FRotator::ZeroRotator, FLinearColor(0.55f,0.27f,0.1f));
}

void AFieldObject::AddFurnitureModel()
{
    const TCHAR* Cube = TEXT("/Engine/BasicShapes/Cube.Cube");
    const TCHAR* Cylinder = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
    if (Kind == EFieldKind::Bed)
    {
        AddModelPart(Cube, FVector(0,0,60), FVector(0.9f,0.9f,2.f), FRotator::ZeroRotator, FLinearColor(0.3f,0.42f,0.12f));
        AddModelPart(Cube, FVector(32,0,135), FVector(0.25f,0.75f,1.3f), FRotator::ZeroRotator, FLinearColor(0.5f,0.55f,0.24f));
    }
    else if (Kind == EFieldKind::Tanner)
    {
        AddModelPart(Cube, FVector(0,0,65), FVector(1.f,1.f,0.3f), FRotator::ZeroRotator, FLinearColor(0.55f,0.34f,0.15f));
        for (float X : {-34.f, 34.f})
            AddModelPart(Cylinder, FVector(X,0,-35), FVector(0.15f,0.2f,1.5f), FRotator::ZeroRotator, FLinearColor(0.24f,0.14f,0.06f));
    }
}

void AFieldObject::AddItemPreview()
{
    if (Label == TEXT("Sharpstone model"))
    {
        AddModelPart(TEXT("/Engine/BasicShapes/Cone.Cone"), FVector(0,0,20), FVector(0.7f,0.5f,0.9f),
            FRotator(20,0,0), FLinearColor(0.35f,0.38f,0.4f));
    }
    else if (Label == TEXT("Leaf poncho model"))
    {
        AddModelPart(TEXT("/Engine/BasicShapes/Cone.Cone"), FVector(0,0,10), FVector(1.5f,1.5f,1.f),
            FRotator::ZeroRotator, FLinearColor(0.23f,0.43f,0.1f));
        AddModelPart(TEXT("/Engine/BasicShapes/Sphere.Sphere"), FVector(0,0,65), FVector(0.35f,0.35f,0.4f),
            FRotator::ZeroRotator, FLinearColor(0.42f,0.3f,0.16f));
    }
}

void AFieldObject::Harvest()
{
    SetActorHiddenInGame(true);
    SetActorEnableCollision(false);
    GetWorldTimerManager().SetTimer(RestoreTimer, this, &AFieldObject::Restore, 45.f, false);
}
void AFieldObject::Restore()
{
    SetActorHiddenInGame(false);
    SetActorEnableCollision(true);
}

void ADinoSurvivor::UpdateAwareness(float D)
{
    Detection = 0.f;
    const bool bMoving = GetVelocity().Size2D() > 20.f;
    for (TActorIterator<AFieldObject> It(GetWorld()); It; ++It)
    {
        AFieldObject* Creature = *It;
        if (Creature->Kind != EFieldKind::Creature) continue;
        const FVector ToPlayer = GetActorLocation() - Creature->GetActorLocation();
        const float Distance = ToPlayer.Size();
        const float SightRange = bIsCrouched ? 550.f : 1100.f;
        const float SoundRange = !bMoving ? 0.f : bIsCrouched ? 180.f : bSprint ? 1000.f : 450.f;
        bool bSeen = Distance < SightRange && FVector::DotProduct(Creature->GetActorForwardVector(), ToPlayer.GetSafeNormal()) > 0.25f;
        if (bSeen)
        {
            FHitResult Hit;
            FCollisionQueryParams Params(SCENE_QUERY_STAT(WildlifeSight), false, Creature);
            if (GetWorld()->LineTraceSingleByChannel(Hit, Creature->GetActorLocation(), GetActorLocation(), ECC_Visibility, Params))
                bSeen = Hit.GetActor() == this;
        }
        const bool bHeard = Distance < SoundRange;
        const float Previous = Creature->Awareness;
        Creature->Awareness = FMath::Clamp(Previous + D * ((bSeen || bHeard) ? (bSprint ? 0.9f : 0.5f) : -0.25f), 0.f, 1.f);
        if (Previous < 1.f && Creature->Awareness >= 1.f) Notify(TEXT("Wildlife detected you."));
        Detection = FMath::Max(Detection, Creature->Awareness);
    }
}
