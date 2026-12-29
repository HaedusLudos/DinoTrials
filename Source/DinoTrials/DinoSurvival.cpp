#include "DinoGame.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"

const FDinoRecipe& DinoRecipe(ERecipeItem Item)
{
    static const FDinoRecipe Recipes[] = {
        {TEXT("Spear"), 3, 4, 2},
        {TEXT("Sharpstone"), 0, 0, 3},
        {TEXT("Bed"), 12, 6, 1},
        {TEXT("Leaf poncho"), 16, 3, 0},
        {TEXT("Tanner"), 8, 10, 6},
        {TEXT("Hatchet"), 2, 5, 4}
    };
    return Recipes[static_cast<int32>(Item)];
}

void ADinoSurvivor::AdvanceNeeds(float D, bool bRunning)
{
    Hunger = FMath::Max(0.f, Hunger - D * 0.10f);
    Thirst = FMath::Max(0.f, Thirst - D * 0.16f);
    Energy = FMath::Max(0.f, Energy - D * (0.09f + (bRunning ? 0.65f : 0.f)));
    float DamageRate = 0.f;
    if (Thirst <= 0.f) DamageRate += 0.65f;
    if (Hunger <= 0.f) DamageRate += 0.35f;
    if (Temperature < 35.f) DamageRate += 0.5f;
    if (Temperature > 39.f) DamageRate += 0.5f;
    const float PreviousHealth = Health;
    Health = FMath::Max(0.f, Health - DamageRate * D);
    if (PreviousHealth > 0.f && Health <= 0.f)
    {
        bFishing = false;
        bCraftMenu = false;
        bSettings = false;
        Notify(TEXT("You collapsed. Press Z to respawn."));
    }
}

void ADinoSurvivor::ToggleCraftMenu()
{
    if (bHunter || bFishing || bSettings) return;
    bCraftMenu = !bCraftMenu;
}
void ADinoSurvivor::PreviousRecipe()
{
    if (bCraftMenu) RecipeIndex = (RecipeIndex + static_cast<int32>(ERecipeItem::Count) - 1) % static_cast<int32>(ERecipeItem::Count);
}
void ADinoSurvivor::NextRecipe()
{
    if (bCraftMenu) RecipeIndex = (RecipeIndex + 1) % static_cast<int32>(ERecipeItem::Count);
}
void ADinoSurvivor::ConfirmRecipe() { if (bCraftMenu) Craft(); }
void ADinoSurvivor::Craft()
{
    if (bHunter || !bCraftMenu) return;
    const ERecipeItem Item = static_cast<ERecipeItem>(RecipeIndex);
    const FDinoRecipe& R = DinoRecipe(Item);
    if (Leaves < R.Leaves || Sticks < R.Sticks || Stone < R.Stone)
    {
        Notify(TEXT("Insufficient resources."));
        return;
    }
    if (Energy < 4.f) { Notify(TEXT("Too tired to craft. Sleep first.")); return; }
    if (Item == ERecipeItem::LeafPoncho)
    {
        bool bNearTanner = false;
        for (TActorIterator<AFieldObject> It(GetWorld()); It; ++It)
            if (It->Kind == EFieldKind::Tanner && FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) < FMath::Square(600.f))
                { bNearTanner = true; break; }
        if (!bNearTanner) { Notify(TEXT("Place a tanner nearby to craft a leaf poncho.")); return; }
    }
    Leaves -= R.Leaves; Sticks -= R.Sticks; Stone -= R.Stone;
    Energy = FMath::Max(0.f, Energy - 4.f);
    ++Crafted[RecipeIndex];
    Notify(FString(TEXT("Crafted ")) + R.Name);
}

void ADinoSurvivor::CrouchStart()
{
    if (!bCraftMenu && !bSettings && !bFishing) Crouch();
}
void ADinoSurvivor::CrouchStop() { UnCrouch(); }
void ADinoSurvivor::JumpOrFish()
{
    if (bFishing) { FishingAttempt(); return; }
    if (!bCraftMenu && !bSettings && Health > 0.f && Energy >= 2.f)
    {
        Jump();
        Energy = FMath::Max(0.f, Energy - 2.f);
    }
}
void ADinoSurvivor::FishingAttempt()
{
    if (!bFishing) return;
    Energy = FMath::Max(0.f, Energy - 1.f);
    const float Marker = 0.5f + 0.5f * FMath::Sin(FishingTime * 3.5f);
    const float Center = 0.35f + FishingHits * 0.15f;
    if (FMath::Abs(Marker - Center) > 0.15f)
    {
        bFishing = false;
        Notify(TEXT("The fish escaped."));
        return;
    }
    ++FishingHits;
    if (FishingHits >= 3)
    {
        bFishing = false;
        ++Food;
        Energy = FMath::Max(0.f, Energy - 3.f);
        if (FishingSpot.IsValid()) FishingSpot->Harvest();
        Notify(TEXT("Fish caught. +1 food."));
    }
    else Notify(TEXT("Good timing. Keep the line steady."));
}

void ADinoSurvivor::Shelter()
{
    if (bHunter || bSettings || bCraftMenu || bFishing) return;
    FBuildSite* Site = nullptr;
    float Best = FMath::Square(550.f);
    for (FBuildSite& S : BuildSites)
    {
        const float Dist = FVector::DistSquared2D(S.Center, GetActorLocation());
        if (!S.bRoof && Dist < Best) { Site = &S; Best = Dist; }
    }
    const bool bFloor = !Site;
    const bool bWall = Site && Site->Walls < 4;
    const int32 CostL = bFloor ? 8 : (bWall ? 6 : 10);
    const int32 CostS = bFloor ? 6 : (bWall ? 4 : 6);
    const int32 CostR = bFloor ? 4 : (bWall ? 2 : 3);
    if (Leaves < CostL || Sticks < CostS || Stone < CostR || Energy < 3.f)
    {
        Notify(FString::Printf(TEXT("%s needs %d leaves, %d sticks, %d stone and 3 energy."),
            bFloor ? TEXT("Floor") : bWall ? TEXT("Wall") : TEXT("Ceiling"), CostL, CostS, CostR));
        return;
    }
    FVector Pos;
    FVector Size;
    EFieldKind Kind;
    FString Label;
    if (bFloor)
    {
        const FVector Ahead = GetActorLocation() + GetActorForwardVector() * 350.f;
        FHitResult Hit;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(BuildGround), false, this);
        if (!GetWorld()->LineTraceSingleByChannel(Hit, Ahead + FVector(0,0,100), Ahead - FVector(0,0,500), ECC_Visibility, Params)
            || Hit.Normal.Z < 0.8f || !Cast<AFieldObject>(Hit.GetActor())
            || Cast<AFieldObject>(Hit.GetActor())->Label != TEXT("Ground"))
        { Notify(TEXT("Place the floor on open ground.")); return; }
        Pos = Hit.ImpactPoint + FVector(0,0,8);
        for (const FBuildSite& S : BuildSites)
            if (FVector::DistSquared2D(S.Center, Pos) < FMath::Square(330.f))
                { Notify(TEXT("Too close to another shelter.")); return; }
        Size = FVector(3,3,0.16f); Kind = EFieldKind::Floor; Label = TEXT("Shelter floor");
    }
    else if (bWall)
    {
        static const FVector Offsets[] = {FVector(145,0,0), FVector(-145,0,0), FVector(0,145,0), FVector(0,-145,0)};
        Pos = Site->Center + Offsets[Site->Walls] + FVector(0,0,120);
        Size = Site->Walls < 2 ? FVector(0.15f,3,2.4f) : FVector(3,0.15f,2.4f);
        Kind = EFieldKind::Wall; Label = TEXT("Shelter wall");
        if (Site->Walls == 0)
        {
            Pos.Y += 105.f;
            Size.Y = 0.9f;
        }
    }
    else
    {
        Pos = Site->Center + FVector(0,0,245);
        Size = FVector(3,3,0.16f); Kind = EFieldKind::Ceiling; Label = TEXT("Shelter ceiling");
    }
    FActorSpawnParameters P;
    P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AFieldObject* Piece = GetWorld()->SpawnActor<AFieldObject>(Pos, FRotator::ZeroRotator, P);
    if (!Piece) return;
    Piece->Configure(Kind, Label, Size, FLinearColor(0.32f,0.22f,0.08f), false);
    if (bWall && Site->Walls == 0)
    {
        auto DoorPart = [this,&P](FVector At, FVector Scale)
        {
            if (AFieldObject* Part = GetWorld()->SpawnActor<AFieldObject>(At, FRotator::ZeroRotator, P))
                Part->Configure(EFieldKind::Wall, TEXT("Door frame"), Scale, FLinearColor(0.32f,0.22f,0.08f), false);
        };
        DoorPart(Site->Center + FVector(145,-105,120), FVector(0.15f,0.9f,2.4f));
        DoorPart(Site->Center + FVector(145,0,225), FVector(0.15f,1.2f,0.3f));
    }
    Leaves -= CostL; Sticks -= CostS; Stone -= CostR; Energy -= 3.f;
    if (bFloor) { FBuildSite NewSite; NewSite.Center = Pos; BuildSites.Add(NewSite); }
    else if (bWall) ++Site->Walls;
    else { Site->bRoof = true; Shelters.Add(Site->Center); }
    Notify(Label + TEXT(" built."));
}

void ADinoSurvivor::PlaceFurniture()
{
    if (bHunter || bSettings || bCraftMenu || bFishing) return;
    const ERecipeItem Item = static_cast<ERecipeItem>(RecipeIndex);
    if ((Item != ERecipeItem::Bed && Item != ERecipeItem::Tanner) || Crafted[RecipeIndex] < 1)
    { Notify(TEXT("Select a crafted bed or tanner in the craft menu first.")); return; }
    FVector At = GetActorLocation() + GetActorForwardVector() * 250.f;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(FurnitureGround), false, this);
    if (!GetWorld()->LineTraceSingleByChannel(Hit, At + FVector(0,0,100), At - FVector(0,0,500), ECC_Visibility, Params)
        || Hit.Normal.Z < 0.8f) return;
    const bool bBed = Item == ERecipeItem::Bed;
    AFieldObject* Obj = GetWorld()->SpawnActor<AFieldObject>(Hit.ImpactPoint + FVector(0,0,bBed ? 16 : 30), FRotator::ZeroRotator);
    if (!Obj) return;
    Obj->Configure(bBed ? EFieldKind::Bed : EFieldKind::Tanner, bBed ? TEXT("Bed") : TEXT("Tanner"),
        bBed ? FVector(2,1,0.15f) : FVector(1.4f,1,0.3f), FLinearColor(0.3f,0.19f,0.08f), false);
    Obj->AddFurnitureModel();
    --Crafted[RecipeIndex];
    Notify(bBed ? TEXT("Bed placed. Press Z nearby to sleep.") : TEXT("Tanner placed."));
}

void ADinoSurvivor::Sleep()
{
    if (bHunter || bSettings || bCraftMenu || bFishing) return;
    if (Health <= 0.f)
    {
        Health = Hunger = Thirst = Energy = 100.f; Temperature = 37.f;
        SetActorLocation(FVector(0,0,120), false, nullptr, ETeleportType::TeleportPhysics);
        Notify(TEXT("Respawned at the starting point."));
        return;
    }
    bool bNearBed = false;
    for (TActorIterator<AFieldObject> It(GetWorld()); It; ++It)
        if (It->Kind == EFieldKind::Bed && FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) < FMath::Square(250.f))
            { bNearBed = true; break; }
    if (!bNearBed) { Notify(TEXT("Place a bed and stand nearby to sleep.")); return; }
    ADinoGameMode* Mode = Cast<ADinoGameMode>(GetWorld()->GetAuthGameMode());
    if (!Mode) return;
    const float Hours = 1.f - ADinoGameMode::DayFraction(ADinoGameMode::CycleTime(GetWorld()));
    const float Seconds = FMath::Max(60.f, Hours * 1200.f);
    AdvanceNeeds(Seconds, false);
    Mode->TimeOffset += Seconds;
    Energy = 100.f;
    Health = FMath::Min(100.f, Health + 10.f);
    Mode->UpdateLighting();
    Notify(TEXT("Slept until dawn. Energy restored."));
}
