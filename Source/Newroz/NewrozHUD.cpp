#include "NewrozHUD.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Etkilesimli.h"
#include "FotografModu.h"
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

void ANewrozHUD::BeginPlay()
{
	Super::BeginPlay();
	if (PlayerOwner && PlayerOwner->IsLocalController())
	{
		FActorSpawnParameters Ayar;
		Ayar.Owner = PlayerOwner;
		Ayar.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Foto = GetWorld()->SpawnActor<AFotografModu>(AFotografModu::StaticClass(), FTransform::Identity, Ayar);
	}
}

void ANewrozHUD::Kutu(float X, float Y, float G, float Y2, const FLinearColor& Renk)
{
	FCanvasTileItem Oge(FVector2D(X, Y), FVector2D(G, Y2), Renk);
	Oge.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Oge);
}

void ANewrozHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;

	// Fotoğraf modunda oyunun yazıları gizlenir, yalnızca fotoğraf paneli çizilir
	if (Foto && Foto->Acik())
	{
		FotoPaneli(FMath::Clamp(Canvas->ClipY / 1080.f, 0.6f, 2.f));
		return;
	}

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
#if PLATFORM_ANDROID || PLATFORM_IOS
		// Telefonda sol üstte dokunulacak düğmeler var (menü, harita); saat onların altında
		const float SaatY = 100.f * Olcek;
#else
		const float SaatY = 40.f * Olcek;
#endif
		Yaz(FString::Printf(TEXT("%02d:%02d  ·  %s"), Saat, Dakika, *Gun->VaktinAdi().ToString()),
			20.f * Olcek, SaatY, FLinearColor(1.f, 0.85f, 0.55f, 0.9f), Kucuk, 1.4f * Olcek, false);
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

	// Fotoğraf modu ipucu (sağ alt)
	if (Foto)
	{
		Yaz(TEXT("P: fotoğraf modu"), G - 190.f * Olcek, Y - 40.f * Olcek, FLinearColor(1.f, 1.f, 1.f, 0.6f), Kucuk, 1.2f * Olcek, false);
	}
}

void ANewrozHUD::FotoPaneli(float Olcek)
{
	const float G = Canvas->ClipX;
	const float Y = Canvas->ClipY;
	UFont* Kucuk = GEngine->GetSmallFont();
	const FLinearColor Kehribar(1.f, 0.7f, 0.3f);
	const FLinearColor Soluk(1.f, 1.f, 1.f, 0.85f);

	// Çekim karesinde hiçbir şey çizilmez; yoksa panel ve yazılar da fotoğrafa girer
	if (Foto->Cekiliyor()) return;

	// Çekimden hemen sonra kısa bir beyaz parlama
	if (Foto->Flas() > 0.f)
	{
		Kutu(0.f, 0.f, G, Y, FLinearColor(1.f, 1.f, 1.f, 0.6f * Foto->Flas()));
	}

	if (Foto->PanelGorunur())
	{
		auto AcikKapali = [](bool b) { return b ? TEXT("Açık") : TEXT("Kapalı"); };
		const FString Odak = Foto->OdakAcik()
			? FString::Printf(TEXT("Açık · %.1f m"), Foto->OdakUzakligi() / 100.f).Replace(TEXT("."), TEXT(","))
			: FString(TEXT("Kapalı"));
		const FString Pozlama = FString::Printf(TEXT("%+.2f"), Foto->Pozlama()).Replace(TEXT("."), TEXT(","));

		// Ayar, değer, tuş
		const TArray<TTuple<FString, FString, FString>> Satirlar = {
			{ TEXT("Görüş açısı"), FString::Printf(TEXT("%d°"), FMath::RoundToInt(Foto->GorusAcisi())), TEXT("Tekerlek") },
			{ TEXT("Pozlama"), Pozlama, TEXT("1 / 2") },
			{ TEXT("Yatırma"), FString::Printf(TEXT("%d°"), FMath::RoundToInt(Foto->Yatirma())), TEXT("Z / C") },
			{ TEXT("Filtre"), AFotografModu::FiltreAdi(Foto->Filtre()).ToString(), TEXT("F") },
			{ TEXT("Alan derinliği"), Odak, TEXT("O") },
			{ TEXT("Vinyet"), AcikKapali(Foto->VinyetAcik()), TEXT("V") },
			{ TEXT("Kawa"), Foto->KawaGizli() ? TEXT("Gizli") : TEXT("Görünür"), TEXT("K") },
			{ TEXT("Zaman"), Foto->ZamanAkiyor() ? TEXT("Akıyor") : TEXT("Durdu"), TEXT("T") },
		};

		const float Satir = 30.f * Olcek;
		const float Gen = 430.f * Olcek;
		const float X = G - Gen - 24.f * Olcek;
		float Ust = 24.f * Olcek;
		Kutu(X, Ust, Gen, Satir * (Satirlar.Num() + 4.6f), FLinearColor(0.f, 0.f, 0.f, 0.55f));

		const float Ic = X + 18.f * Olcek;
		Ust += 12.f * Olcek;
		Yaz(TEXT("FOTOĞRAF MODU"), Ic, Ust, Kehribar, Kucuk, 1.6f * Olcek, false);
		Ust += Satir * 1.4f;
		for (const TTuple<FString, FString, FString>& S : Satirlar)
		{
			Yaz(S.Get<0>(), Ic, Ust, Soluk, Kucuk, 1.25f * Olcek, false);
			Yaz(S.Get<1>(), Ic + 190.f * Olcek, Ust, FLinearColor::White, Kucuk, 1.25f * Olcek, false);
			Yaz(S.Get<2>(), Ic + 330.f * Olcek, Ust, Kehribar, Kucuk, 1.25f * Olcek, false);
			Ust += Satir;
		}
		Ust += Satir * 0.3f;
		Yaz(TEXT("WASD + fare: gez · E/Q: yukarı/aşağı · Shift: hızlı"), Ic, Ust, Soluk, Kucuk, 1.05f * Olcek, false);
		Ust += Satir * 0.8f;
		Yaz(TEXT("R: sıfırla · H: paneli gizle"), Ic, Ust, Soluk, Kucuk, 1.05f * Olcek, false);

		Yaz(TEXT("Boşluk: fotoğraf çek   ·   P / Esc: çık"), G * 0.5f, Y - 60.f * Olcek, FLinearColor::White, Kucuk, 1.6f * Olcek, true);
	}

	// Kayıt bildirimi (panel gizliyken de görünür; çekime girmez)
	if (!Foto->Mesaj().IsEmpty() && Foto->MesajYasi() < 5.f)
	{
		const float Saydam = FMath::Clamp(5.f - Foto->MesajYasi(), 0.f, 1.f);
		Yaz(Foto->Mesaj().ToString(), G * 0.5f, 28.f * Olcek, FLinearColor(1.f, 0.85f, 0.4f, Saydam), Kucuk, 1.3f * Olcek, true);
	}
}

