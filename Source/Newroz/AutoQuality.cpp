#include "AutoQuality.h"

#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "Scalability.h"

DEFINE_LOG_CATEGORY_STATIC(LogAutoQuality, Log, All);

namespace
{
	constexpr float SlowBelow = 30.f;
	constexpr float Window = 3.f;
	// Loading, shader compiling and the first camera move make the start of every session slow
	constexpr float SettleAtStart = 10.f;
	// A new level needs a moment to show what it costs
	constexpr double SettleAfterStep = 5.0;
	// One or two frames this long are a hitch or a debugger; more in a row are the speed of the game
	constexpr float Hitch = 0.5f;
	constexpr int32 HitchesInARow = 2;
	// What the engine gives a player who never chose
	constexpr int32 DefaultLevel = 3;

	// Every world's subsystem lowers the same settings, so they share one clock for the pause after a step
	double LastStep = 0.0;

	/** Every scalability group but the resolution, which the engine moves on its own. */
	FString Signature(const Scalability::FQualityLevels& Q)
	{
		return FString::Printf(TEXT("%d %d %d %d %d %d %d %d %d %d %d"), Q.ViewDistanceQuality, Q.AntiAliasingQuality, Q.ShadowQuality,
			Q.GlobalIlluminationQuality, Q.ReflectionQuality, Q.PostProcessQuality, Q.TextureQuality, Q.EffectsQuality, Q.FoliageQuality,
			Q.ShadingQuality, Q.LandscapeQuality);
	}

	FString Signature(int32 Level)
	{
		Scalability::FQualityLevels Q;
		Q.SetFromSingleQualityLevel(Level);
		return Signature(Q);
	}
}

bool UAutoQuality::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UAutoQuality::OnWorldBeginPlay(UWorld& World)
{
	Super::OnWorldBeginPlay(World);
	Settling = SettleAtStart;
	Measured = 0.f;
	Frames = 0;
	LongFrames = 0;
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
	// Whose levels these are comes first, before any waiting: a choice made in the first seconds counts too
	const FString Now = Signature(Settings->ScalabilityQuality);
	if (Auto->Seen.IsEmpty() ? Now != Signature(DefaultLevel) : Now != Auto->Seen)
	{
		// Someone else set the levels, and the only someone is the player
		Auto->bAuto = false;
		Auto->SaveConfig();
		UE_LOG(LogAutoQuality, Log, TEXT("Quality was set by hand, automatic quality stands down"));
		return;
	}
	// Real time: slow motion or a paused menu must not read as a slow machine
	const float Frame = FApp::GetDeltaTime();
	LongFrames = Frame > Hitch ? LongFrames + 1 : 0;
	if (LongFrames > 0 && LongFrames <= HitchesInARow)
	{
		return;
	}
	Settling -= Frame;
	if (Settling > 0.f || FPlatformTime::Seconds() - LastStep < SettleAfterStep)
	{
		return;
	}
	// Frames over a fixed window, not a running average: one long frame cannot make three seconds look slow
	Measured += Frame;
	++Frames;
	if (Measured < Window)
	{
		return;
	}
	const float Rate = Frames / Measured;
	Measured = 0.f;
	Frames = 0;
	const int32 Level = Settings->ScalabilityQuality.GetMinQualityLevel();
	if (Rate >= SlowBelow || Level <= 0)
	{
		return;
	}
	Settings->SetOverallScalabilityLevel(Level - 1);
	Settings->ApplyNonResolutionSettings();
	Settings->SaveSettings();
	Auto->Seen = Signature(Settings->ScalabilityQuality);
	Auto->SaveConfig();
	LastStep = FPlatformTime::Seconds();
	UE_LOG(LogAutoQuality, Log, TEXT("%.0f FPS over %.0f s: quality lowered from %d to %d"), Rate, Window, Level, Level - 1);
}
