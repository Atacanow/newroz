#include "NewrozHUD.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Etkilesimli.h"
#include "KawaCharacter.h"
#include "NewrozAyarlar.h"
#include "NewrozOyuncuKontrol.h"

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
	// Menü açıkken oyun yazıları menünün altında kalmasın
	if (const ANewrozOyuncuKontrol* Oyuncu = Cast<ANewrozOyuncuKontrol>(PlayerOwner); Oyuncu && Oyuncu->MenuAcik()) return;

	const float G = Canvas->ClipX;
	const float Y = Canvas->ClipY;
	const float Olcek = FMath::Clamp(Y / 1080.f, 0.6f, 2.f);
	UFont* Kucuk = GEngine->GetSmallFont();
	UFont* Buyuk = GEngine->GetLargeFont();

	// Tuşlar (sol üst): ayarlardaki atamalara göre
	const UNewrozAyarlar* Ayarlar = UNewrozAyarlar::Get();
	auto Ad = [Ayarlar](ETusEylemi E)
	{
		return UNewrozAyarlar::TusAdi(Ayarlar ? Ayarlar->Tus(E) : UNewrozAyarlar::VarsayilanTus(E)).ToString();
	};
	Yaz(FString::Printf(TEXT("%s%s%s%s yürü · %s koş · %s zıpla · %s yuvarlan · %s çekiç · %s halay · %s etkileşim · Esc menü"),
			*Ad(ETusEylemi::Ileri), *Ad(ETusEylemi::Sol), *Ad(ETusEylemi::Geri), *Ad(ETusEylemi::Sag),
			*Ad(ETusEylemi::Kos), *Ad(ETusEylemi::Zipla), *Ad(ETusEylemi::Yuvarlan), *Ad(ETusEylemi::Vur),
			*Ad(ETusEylemi::Halay), *Ad(ETusEylemi::Etkilesim)),
		20.f * Olcek, 16.f * Olcek, FLinearColor(1.f, 1.f, 1.f, 0.75f), Kucuk, 1.2f * Olcek, false);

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
