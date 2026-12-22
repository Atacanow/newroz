#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NewrozHUD.generated.h"

/**
 * Ekran yazıları: sol üstte tuşlar, altta etkileşim ("E: Rojîn ile konuş") ve konuşma satırı.
 * Şimdilik Canvas ile çiziliyor; ana menü ve ayarlar gelince UMG'ye taşınabilir (#140).
 */
UCLASS()
class NEWROZ_API ANewrozHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
	/** Telefonda görev kutusuna dokununca görev listesi açılır. */
	virtual void NotifyHitBoxClick(FName BoxName) override;

private:
	void Yaz(const FString& Metin, float X, float Y, const FLinearColor& Renk, UFont* Yazi, float Olcek, bool bOrtala);
	void Kutu(float X, float Y, float G, float Y2, const FLinearColor& Renk);
	/** Metni verilen genişliğe sığacak satırlara böler. */
	TArray<FString> Sar(const FString& Metin, UFont* Yazi, float Olcek, float Genislik) const;
	float SatirYuksekligi(UFont* Yazi, float Olcek) const;

	void GoreviCiz(float Olcek);
	void HedefIsareti(const FVector& Yer, const FString& Ad, float Olcek);
	void GorevListesi(float Olcek);
};
