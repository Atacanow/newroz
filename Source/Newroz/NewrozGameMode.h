#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NewrozGameMode.generated.h"

/** Oyunun kuralları: şimdilik oyuncuya Kawa'yı verir. */
UCLASS()
class NEWROZ_API ANewrozGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ANewrozGameMode();
};
