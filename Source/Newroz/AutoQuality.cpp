#include "AutoQuality.h"

#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"

DEFINE_LOG_CATEGORY_STATIC(LogAutoQuality, Log, All);

namespace
{
	constexpr float SlowFrame = 1.f / 30.f;
	constexpr float SlowFor = 3.f;
	// Loading, shader compiling and the first camera move make the start of every session slow
	constexpr float SettleAtStart = 10.f;
	// A new level needs a moment to show what it costs
	constexpr float SettleAfterStep = 5.f;
	// A frame this long is a hitch or a debugger, not the speed of the game
	constexpr float Hitch = 0.5f;
	constexpr float SmoothingSeconds = 1.f;
}

bool UAutoQuality::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UAutoQuality::OnWorldBeginPlay(UWorld& World)
{
	Super::OnWorldBeginPlay(World);
	Settling = SettleAtStart;
	Slow = 0.f;
	Smoothed = 0.f;
}

void UAutoQuality::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UAutoQualitySettings* Auto = GetMutableDefault<UAutoQualitySettings>();
	UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Auto->bAuto || !Settings)
	{
		return;
	}
	// Real time: slow motion or a paused menu must not read as a slow machine
	const float Frame = FApp::GetDeltaTime();
	if (Frame > Hitch)
	{
		return;
	}
	Settling -= Frame;
	if (Settling > 0.f)
	{
		return;
	}
	// The lowest group stands for the whole: the engine's own overall level reads as "custom" whenever
	// the resolution scale is not the one its table gives that level, which is the usual case
	const int32 Level = Settings->ScalabilityQuality.GetMinQualityLevel();
	if (Auto->Level == UAutoQualitySettings::Unset)
	{
		Auto->Level = Level;
	}
	if (Level != Auto->Level)
	{
		// Someone else set the level, and the only someone is the player
		Auto->bAuto = false;
		Auto->SaveConfig();
		UE_LOG(LogAutoQuality, Log, TEXT("Quality was set by hand to %d, automatic quality stands down"), Level);
		return;
	}
	Smoothed = Smoothed <= 0.f ? Frame : FMath::Lerp(Smoothed, Frame, FMath::Min(1.f, Frame / SmoothingSeconds));
	Slow = Smoothed > SlowFrame ? Slow + Frame : 0.f;
	if (Slow < SlowFor || Level <= 0)
	{
		return;
	}
	Settings->SetOverallScalabilityLevel(Level - 1);
	Settings->ApplyNonResolutionSettings();
	Settings->SaveSettings();
	Auto->Level = Level - 1;
	Auto->SaveConfig();
	UE_LOG(LogAutoQuality, Log, TEXT("%.0f FPS for %.0f s: quality lowered from %d to %d"), 1.f / Smoothed, SlowFor, Level, Level - 1);
	Settling = SettleAfterStep;
	Slow = 0.f;
	Smoothed = 0.f;
}
