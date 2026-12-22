#include "NewrozHUD.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Etkilesimli.h"
#include "GunDongusu.h"
#include "KawaCharacter.h"

void ANewrozHUD::Yaz(const FString& Metin, float X, float Y, const FLinearColor& Renk, UFont* Yazi, float Olcek, bool bOrtala)
{
	FCanvasTextItem Oge(FVector2D(X, Y), FText::FromString(Metin), Yazi, Renk);
	Oge.Scale = FVector2D(Olcek);
	Oge.bCentreX = bOrtala;
	Oge.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.8f));
	Canvas->DrawItem(Oge);
}

void ANewrozHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;

	const AKawaCharacter* Kawa = Cast<AKawaCharacter>(GetOwningPawn());
	if (!Kawa) return;

	const float G = Canvas->ClipX;
	const float Y = Canvas->ClipY;
	const float Olcek = FMath::Clamp(Y / 1080.f, 0.6f, 2.f);
	UFont* Kucuk = GEngine->GetSmallFont();
	UFont* Buyuk = GEngine->GetLargeFont();

	// Tuşlar (sol üst)
	Yaz(TEXT("WASD yürü · Shift koş · Boşluk zıpla · Q yuvarlan · Sol tık çekiç · H halay · E etkileşim"),
		20.f * Olcek, 16.f * Olcek, FLinearColor(1.f, 1.f, 1.f, 0.75f), Kucuk, 1.2f * Olcek, false);

	// Saat (tuşların altında)
	const UGunDongusu* Gun = GetWorld()->GetSubsystem<UGunDongusu>();
	if (Gun && Gun->Etkin())
	{
		const float S = Gun->Saat();
		const int32 Saat = FMath::FloorToInt(S);
		const int32 Dakika = FMath::FloorToInt((S - Saat) * 60.f);
		Yaz(FString::Printf(TEXT("%02d:%02d  ·  %s"), Saat, Dakika, *Gun->VaktinAdi().ToString()),
			20.f * Olcek, 40.f * Olcek, FLinearColor(1.f, 0.85f, 0.55f, 0.9f), Kucuk, 1.4f * Olcek, false);
	}

	// Etkileşim (alt orta)
	if (const IEtkilesimli* Hedef = Cast<IEtkilesimli>(Kawa->GetOdak()))
	{
		Yaz(FString::Printf(TEXT("[E]  %s"), *Hedef->EtkilesimYazisi().ToString()),
			G * 0.5f, Y * 0.78f, FLinearColor(1.f, 0.82f, 0.3f), Buyuk, 1.1f * Olcek, true);
	}

	// Konuşma satırı (alt)
	if (Kawa->KonusmaVar())
	{
		Yaz(Kawa->GetKonusan().ToString(), G * 0.5f, Y * 0.84f, FLinearColor(1.f, 0.6f, 0.2f), Buyuk, 1.f * Olcek, true);
		Yaz(Kawa->GetKonusma().ToString(), G * 0.5f, Y * 0.88f, FLinearColor::White, Buyuk, 1.1f * Olcek, true);
	}
}
