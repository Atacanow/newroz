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

	/** The lowest scalability group as this last saw or set it; anything else means the player chose. */
	UPROPERTY(config)
	int32 Level = Unset;

	static constexpr int32 Unset = -2;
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
	/** Seconds still to wait before measuring, and seconds spent under the limit in a row. */
	float Settling = 0.f;
	float Slow = 0.f;

	/** Frame time smoothed over about a second, so one hitch is not a slow game. */
	float Smoothed = 0.f;
};
