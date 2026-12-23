#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "AutoQuality.generated.h"

/**
 * What the player's machine has been told so far, kept with the other user settings so a slow
 * machine does not stutter through the same steps on every launch.
 */
UCLASS(config = GameUserSettings)
class NEWROZ_API UAutoQualitySettings : public UObject
{
	GENERATED_BODY()

public:
	/** Off once the player picks a quality level by hand; a settings screen can turn it back on. */
	UPROPERTY(config)
	bool bAuto = true;

	/**
	 * The scalability levels as this last set them, group by group; anything else means the player
	 * chose. Empty until the first step down: until then the engine's defaults are the only levels
	 * that are nobody's choice.
	 */
	UPROPERTY(config)
	FString Seen;
};

/**
 * Steps the overall scalability level down when the game stays slow, so a weak computer or phone
 * ends up playable without the player finding the settings. It only ever lowers: raising again
 * would bounce between two levels on a machine that sits at the limit.
 */
UCLASS()
class NEWROZ_API UAutoQuality : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& World) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool IsTickableWhenPaused() const override { return false; }
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UAutoQuality, STATGROUP_Tickables); }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Seconds still to wait before measuring. */
	float Settling = 0.f;

	/** The window being measured: its seconds and its frames. */
	float Measured = 0.f;
	int32 Frames = 0;

	/** Frames in a row that took longer than a hitch. */
	int32 LongFrames = 0;
};
