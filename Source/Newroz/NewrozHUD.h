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
	virtual void NotifyHitBoxClick(FName BoxName) override;

	/** Harita açıkken ekranda bir yere tıklandı/dokunuldu: altında bir kapı ya da düğme varsa çalıştırır. */
	bool Tikla(const FVector2D& Konum);

private:
	/** Bu karede çizilen tıklanabilir alanlar (harita satırları, kapılar, düğmeler). */
	TArray<TPair<FBox2D, FName>> Tiklanabilir;
	void Alan(const FVector2D& Yer, const FVector2D& Boyut, FName Ad);
	/** Hızlı seyahat haritası (M): sur, İçkale, Dicle, Kawa ve kapılar; yanda kapı listesi. */
	void HaritayiCiz(class UHizliSeyahat& Seyahat, float Olcek);
	void Yaz(const FString& Metin, float X, float Y, const FLinearColor& Renk, UFont* Yazi, float Olcek, bool bOrtala);
};
