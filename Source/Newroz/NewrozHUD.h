#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NewrozHUD.generated.h"

/**
 * Ekran yazıları: sol üstte tuşlar, altta etkileşim ("E: Rojîn ile konuş") ve konuşma satırı.
 * Canvas ile çiziliyor; ana menü ve ayarlar UMG ile (AnaMenu). Menü açıkken bu yazılar gizlenir.
 */
UCLASS()
class NEWROZ_API ANewrozHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
	virtual void NotifyHitBoxClick(FName BoxName) override;

private:
	void Yaz(const FString& Metin, float X, float Y, const FLinearColor& Renk, UFont* Yazi, float Olcek, bool bOrtala);
};
