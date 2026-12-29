#include "DinoGame.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDinoClimateTest, "DinoTrials.Climate.Cycles",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDinoClimateTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("First day"), ADinoGameMode::DayNumber(0), 0);
    TestEqual(TEXT("Next day"), ADinoGameMode::DayNumber(1200), 1);
    TestTrue(TEXT("Day phase wraps"), FMath::IsNearlyEqual(ADinoGameMode::DayFraction(1200), ADinoGameMode::DayFraction(0)));
    TestFalse(TEXT("First day is dry"), ADinoGameMode::IsWet(0));
    TestTrue(TEXT("Third day is wet"), ADinoGameMode::IsWet(2400));
    TestFalse(TEXT("Fourth day is dry"), ADinoGameMode::IsWet(3600));
    TestTrue(TEXT("Season repeats"), FMath::IsNearlyEqual(ADinoGameMode::AmbientTemperature(0), ADinoGameMode::AmbientTemperature(28 * 1200.f), 0.01f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDinoRecipeTest, "DinoTrials.Survival.Recipes",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDinoRecipeTest::RunTest(const FString& Parameters)
{
    for (int32 I=0; I<static_cast<int32>(ERecipeItem::Count); ++I)
    {
        const FDinoRecipe& R = DinoRecipe(static_cast<ERecipeItem>(I));
        TestTrue(FString::Printf(TEXT("Recipe %d has valid costs"), I),
            R.Leaves >= 0 && R.Sticks >= 0 && R.Stone >= 0 && R.Leaves + R.Sticks + R.Stone > 0);
    }
    TestEqual(TEXT("Bed leaf cost"), DinoRecipe(ERecipeItem::Bed).Leaves, 12);
    return true;
}
#endif
