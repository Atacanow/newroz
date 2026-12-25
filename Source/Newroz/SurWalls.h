#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurKit.h"
#include "SurPlan.h"
#include "SurWalls.generated.h"

/**
 * The basalt city walls: the outer wall with its towers and four gates, and the citadel's
 * inner wall. Uses the surfaces Basalt, DarkBasalt, Limestone and Wood.
 */
UCLASS()
class NEWROZ_API ASurWalls : public AActor
{
	GENERATED_BODY()

public:
	ASurWalls();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	FSurPlan Plan;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	FSurKitSettings Kit;

	/** Lays the walls out again from the plan, replacing what the last call built. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Sur")
	void Rebuild();
};
