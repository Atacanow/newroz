#include "NewrozHUD.h"

#include "Basarimlar.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "DeriUstasi.h"
#include "Etkilesimli.h"
#include "FotografModu.h"
#include "GorevHedefi.h"
#include "GorevYoneticisi.h"
#include "HaritaKesfi.h"
#include "HizliSeyahat.h"
#include "GunDongusu.h"
#include "KawaCharacter.h"
#include "NewrozAyarlar.h"
#include "NewrozOyuncuKontrol.h"
#include "PadHints.h"
#include "SonSavas.h"

void ANewrozHUD::Yaz(const FString& Metin, float X, float Y, const FLinearColor& Renk, UFont* Yazi, float Olcek, bool bOrtala)
{
	FCanvasTextItem Oge(FVector2D(X, Y), FText::FromString(Metin), Yazi, Renk);
	Oge.Scale = FVector2D(Olcek);
	Oge.bCentreX = bOrtala;
	Oge.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.8f * Renk.A));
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
	Tiklanabilir.Reset();
	if (!Canvas) return;

	// Fotoğraf modunda oyunun yazıları gizlenir, yalnızca fotoğraf paneli çizilir
	if (Foto && Foto->Acik())
	{
		FotoPaneli(FMath::Clamp(Canvas->ClipY / 1080.f, 0.6f, 2.f));
		return;
	}

	const AKawaCharacter* Kawa = Cast<AKawaCharacter>(GetOwningPawn());
	if (!Kawa) return;
	// Menü açıkken oyun yazıları menünün altında kalmasın
	if (const ANewrozOyuncuKontrol* Oyuncu = Cast<ANewrozOyuncuKontrol>(PlayerOwner); Oyuncu && Oyuncu->MenuAcik()) return;

	const float G = Canvas->ClipX;
	const float Y = Canvas->ClipY;
	const float Olcek = FMath::Clamp(Y / 1080.f, 0.6f, 2.f);
	UFont* Kucuk = GEngine->GetSmallFont();
	UFont* Buyuk = GEngine->GetLargeFont();

	// Harita bütün ekranı kaplar: oyunun yazıları ve dokunma düğmeleri (görev kutusu, Etkileşim)
	// altında kalıp haritaya dokunuşları almasın diye o sırada çizilmez.
	UHizliSeyahat* Seyahat = GetWorld()->GetSubsystem<UHizliSeyahat>();
	if (Seyahat && Seyahat->HaritaAcik())
	{
		HaritayiCiz(*Seyahat, Olcek);
		SeyahatBildirimi(*Seyahat, 0.93f, Olcek);
		return;
	}

#if PLATFORM_ANDROID || PLATFORM_IOS
	// Telefonda Esc yok: sol üstte dokunulacak bir menü düğmesi (Android'de geri tuşu da açar)
	{
		const FVector2D Boyut(150.f * Olcek, 64.f * Olcek);
		const FVector2D Yer(24.f * Olcek, 24.f * Olcek);
		FCanvasTileItem Zemin(Yer, Boyut, FLinearColor(0.f, 0.f, 0.f, 0.45f));
		Zemin.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Zemin);
		Yaz(TEXT("Menü"), Yer.X + Boyut.X * 0.5f, Yer.Y + 14.f * Olcek, FLinearColor(1.f, 0.82f, 0.3f), Kucuk, 1.6f * Olcek, true);
		AddHitBox(Yer, Boyut, TEXT("MenuDugmesi"), true);
	}
#else
	// Tuşlar (sol üst): ayarlardaki atamalara göre
	const UNewrozAyarlar* Ayarlar = UNewrozAyarlar::Get();
	auto Ad = [Ayarlar](ETusEylemi E)
	{
		return UNewrozAyarlar::TusAdi(Ayarlar ? Ayarlar->Tus(E) : UNewrozAyarlar::VarsayilanTus(E)).ToString();
	};
	const FString Tuslar = FString::Printf(TEXT("%s%s%s%s yürü · %s koş · %s zıpla · %s yuvarlan · %s çekiç (basılı tut: ağır) · %s savunma · %s halay · %s etkileşim · J görevler · M harita · Esc menü"),
		*Ad(ETusEylemi::Ileri), *Ad(ETusEylemi::Sol), *Ad(ETusEylemi::Geri), *Ad(ETusEylemi::Sag),
		*Ad(ETusEylemi::Kos), *Ad(ETusEylemi::Zipla), *Ad(ETusEylemi::Yuvarlan), *Ad(ETusEylemi::Vur),
		*Ad(ETusEylemi::Savun), *Ad(ETusEylemi::Halay), *Ad(ETusEylemi::Etkilesim));
	// With a pad in the hands the hints name its buttons (#54)
	Yaz(UPadHints::Pick(this, *Tuslar,
			TEXT("Sol çubuk yürü · L3 koş · A zıpla · B yuvarlan · X çekiç (basılı tut: ağır) · LT savunma · D-pad ↑ halay · Y etkileşim · D-pad ↓ görevler · D-pad → harita · Start menü")),
		20.f * Olcek, 16.f * Olcek, FLinearColor(1.f, 1.f, 1.f, 0.75f), Kucuk, 1.2f * Olcek, false);
#endif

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
#if PLATFORM_ANDROID || PLATFORM_IOS
		// A phone has no E key: the on-screen Interact button does it, and this only says what it will do
		Yaz(Hedef->EtkilesimYazisi().ToString(), G * 0.5f, Y * 0.78f, FLinearColor(1.f, 0.82f, 0.3f), Buyuk, 1.1f * Olcek, true);
#else
		Yaz(FString::Printf(TEXT("[%s]  %s"), *EtkilesimTusAdi(), *Hedef->EtkilesimYazisi().ToString()),
			G * 0.5f, Y * 0.78f, FLinearColor(1.f, 0.82f, 0.3f), Buyuk, 1.1f * Olcek, true);
#endif
	}

	// Konuşma satırı (alt)
	if (Kawa->KonusmaVar())
	{
		// Boyu ayarlardan gelir; uzun söz büyük yazıda ekrandan taşmasın diye satırlara bölünür
		const float SozOlcek = 1.1f * Olcek * UNewrozAyarlar::AltyaziOlcegi();
		const float SozSatiri = SatirYuksekligi(Buyuk, SozOlcek);
		const TArray<FString> Sozler = Sar(Kawa->GetKonusma().ToString(), Buyuk, SozOlcek, G * 0.62f);
		float SozY = FMath::Min(Y * 0.88f, Y * 0.98f - Sozler.Num() * SozSatiri);
		Yaz(Kawa->GetKonusan().ToString(), G * 0.5f, SozY - SozSatiri - 4.f * Olcek, FLinearColor(1.f, 0.6f, 0.2f), Buyuk, SozOlcek * 0.91f, true);
		for (const FString& S : Sozler)
		{
			Yaz(S, G * 0.5f, SozY, FLinearColor::White, Buyuk, SozOlcek, true);
			SozY += SozSatiri;
		}
	}

#if !(PLATFORM_ANDROID || PLATFORM_IOS)
	// Fotoğraf modu ipucu (sağ alt); telefonda P tuşu olmadığından gösterilmez
	if (Foto)
	{
		Yaz(UPadHints::Pick(this, TEXT("P: fotoğraf modu"), TEXT("View: fotoğraf modu")), G - 190.f * Olcek, Y - 40.f * Olcek, FLinearColor(1.f, 1.f, 1.f, 0.6f), Kucuk, 1.2f * Olcek, false);
	}
#endif

	GoreviCiz(Olcek);
	BasarimiCiz(Olcek);

	if (!Seyahat || Seyahat->Duraklar().IsEmpty()) return;

#if PLATFORM_ANDROID || PLATFORM_IOS
	// Telefonda M tuşu yok: sol üstte dokunulacak bir harita düğmesi. Sağ üst görev kutusunun (#154),
	// en sol menü düğmesinin (#152) yeri; harita düğmesi menü düğmesinin sağında durur.
	{
		const FVector2D Boyut(150.f * Olcek, 64.f * Olcek);
		const FVector2D Yer(190.f * Olcek, 24.f * Olcek);
		FCanvasTileItem Zemin(Yer, Boyut, FLinearColor(0.f, 0.f, 0.f, 0.45f));
		Zemin.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Zemin);
		Yaz(TEXT("Harita"), Yer.X + Boyut.X * 0.5f, Yer.Y + 14.f * Olcek, FLinearColor(1.f, 0.82f, 0.3f), Kucuk, 1.6f * Olcek, true);
		Alan(Yer, Boyut, TEXT("HaritaDugmesi"));
	}
#endif

	// Kapı açıldı, yolda... (üst ortada yer adı, görev, şenlik ve çanta yazıları var; onların altında)
	SeyahatBildirimi(*Seyahat, 0.3f, Olcek);
}

bool ANewrozHUD::EkraniKapliyor() const
{
	const UHizliSeyahat* Seyahat = GetWorld()->GetSubsystem<UHizliSeyahat>();
	return (Foto && Foto->Acik()) || (Seyahat && Seyahat->HaritaAcik());
}

float ANewrozHUD::SatirYuksekligi(UFont* Yazi, float Olcek) const
{
	float W = 0.f, H = 0.f;
	Canvas->TextSize(Yazi, TEXT("ĞÜgy"), W, H, Olcek, Olcek);
	return H + 2.f;
}

TArray<FString> ANewrozHUD::Sar(const FString& Metin, UFont* Yazi, float Olcek, float Genislik) const
{
	TArray<FString> Satirlar;
	TArray<FString> Kelimeler;
	Metin.ParseIntoArrayWS(Kelimeler);
	FString Satir;
	for (const FString& K : Kelimeler)
	{
		const FString Aday = Satir.IsEmpty() ? K : Satir + TEXT(" ") + K;
		float W = 0.f, H = 0.f;
		Canvas->TextSize(Yazi, Aday, W, H, Olcek, Olcek);
		if (W > Genislik && !Satir.IsEmpty())
		{
			Satirlar.Add(Satir);
			Satir = K;
		}
		else
		{
			Satir = Aday;
		}
	}
	if (!Satir.IsEmpty()) Satirlar.Add(Satir);
	return Satirlar;
}

void ANewrozHUD::GoreviCiz(float Olcek)
{
	const UGorevYoneticisi* Gorevler = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGorevYoneticisi>() : nullptr;
	// Başarım listesi uzun: görev kutusu ve mesajıyla üst üste binmesin
	if (!Gorevler || Gorevler->Sayi() == 0 || Gorevler->BasarimListesiAcik()) return;

	const float G = Canvas->ClipX;
	const float Y = Canvas->ClipY;
	UFont* Kucuk = GEngine->GetSmallFont();
	const FLinearColor Altin(1.f, 0.78f, 0.3f);

	// Görev kutusu (sağ üst)
	const float Kenar = 20.f * Olcek;
	const float Ic = 14.f * Olcek;
	const float Genislik = 430.f * Olcek;
	const float X = G - Kenar - Genislik;
	const float Ust = Kenar;
	// Motorun büyük yazı tipi küçük görünüyor; hepsi küçük yazı tipinin büyütülmüşüyle
	const float BaslikOlcek = 1.6f * Olcek;
	const float YaziOlcek = 1.3f * Olcek;
	const float BaslikSatiri = SatirYuksekligi(Kucuk, BaslikOlcek);
	const float YaziSatiri = SatirYuksekligi(Kucuk, YaziOlcek);

	const FGorevSatiri* Gorev = Gorevler->Guncel();
	FString Ust1, Baslik, Aciklama, Alt;
	if (Gorev)
	{
		Ust1 = FString::Printf(TEXT("GÖREV %d/%d  ·  %s"), Gorevler->Sira() + 1, Gorevler->Sayi(), *Gorev->YerAdi.ToString());
		Baslik = Gorev->Baslik.ToString();
		Aciklama = Gorev->Aciklama.ToString();

		// Hedefin uzaklığı ve ne yapılacağı
		bool bIcinde = false;
		for (TActorIterator<AGorevHedefi> It(GetWorld()); It; ++It) bIcinde |= It->KawaIcinde();
		const APawn* Kawa = GetOwningPawn();
		const float Uzaklik = Kawa ? FMath::Max(0.f, FVector::Dist2D(Kawa->GetActorLocation(), Gorev->Hedef) - Gorev->Yaricap) / 100.f : 0.f;
		if (bIcinde)
		{
#if PLATFORM_ANDROID || PLATFORM_IOS
			// Telefonda tuş yok: ateş Etkileşim düğmesiyle yakılır
			Alt = Gorev->Kosul == EGorevKosulu::AtesiYak ? TEXT("Buradasın: Newroz ateşini yak (Etkileşim)") : TEXT("Buradasın");
#else
			Alt = Gorev->Kosul == EGorevKosulu::AtesiYak
				? FString::Printf(TEXT("Buradasın: Newroz ateşini yak (%s)"), *EtkilesimTusAdi())
				: FString(TEXT("Buradasın"));
#endif
		}
		else
		{
			Alt = FString::Printf(TEXT("Hedefe %.0f m"), Uzaklik);
			HedefIsareti(Gorev->Hedef, Gorev->YerAdi.ToString(), Olcek);
		}
	}
	else
	{
		Ust1 = FString::Printf(TEXT("GÖREVLER %d/%d"), Gorevler->Sayi(), Gorevler->Sayi());
		Baslik = TEXT("Bütün görevler bitti");
		Aciklama = TEXT("Newroz pîroz be! Sur İçi'nde dolaşmaya devam edebilirsin.");
		const USonSavas* Son = GetWorld()->GetSubsystem<USonSavas>();
		if (const TOptional<FSonHedef> Hedef = Son ? Son->Hedef() : TOptional<FSonHedef>())
		{
			Baslik = Hedef->Baslik;
			Aciklama = Hedef->Aciklama;
			if (Hedef->bIsaret && GetOwningPawn())
			{
				Alt = FString::Printf(TEXT("Hedefe %.0f m"), FVector::Dist2D(GetOwningPawn()->GetActorLocation(), Hedef->Yer) / 100.0);
				HedefIsareti(Hedef->Yer, Hedef->YerAdi, Olcek);
			}
		}
	}

	const TArray<FString> BaslikSatirlari = Sar(Baslik, Kucuk, BaslikOlcek, Genislik - 2.f * Ic);
	const TArray<FString> AciklamaSatirlari = Sar(Aciklama, Kucuk, YaziOlcek, Genislik - 2.f * Ic);
	const float Yukseklik = Ic * 2.f + YaziSatiri + 6.f * Olcek + BaslikSatirlari.Num() * BaslikSatiri
		+ 4.f * Olcek + AciklamaSatirlari.Num() * YaziSatiri + (Alt.IsEmpty() ? 0.f : 8.f * Olcek + YaziSatiri) + YaziSatiri;
	Kutu(X, Ust, Genislik, Yukseklik, FLinearColor(0.f, 0.f, 0.f, 0.45f));
	Kutu(X, Ust, 4.f * Olcek, Yukseklik, Altin);
	AddHitBox(FVector2D(X, Ust), FVector2D(Genislik, Yukseklik), TEXT("Gorevler"), true);

	float Satir = Ust + Ic;
	Yaz(Ust1, X + Ic, Satir, Altin, Kucuk, YaziOlcek, false);
	Satir += YaziSatiri + 6.f * Olcek;
	for (const FString& S : BaslikSatirlari)
	{
		Yaz(S, X + Ic, Satir, FLinearColor::White, Kucuk, BaslikOlcek, false);
		Satir += BaslikSatiri;
	}
	Satir += 4.f * Olcek;
	for (const FString& S : AciklamaSatirlari)
	{
		Yaz(S, X + Ic, Satir, FLinearColor(0.85f, 0.85f, 0.85f), Kucuk, YaziOlcek, false);
		Satir += YaziSatiri;
	}
	if (!Alt.IsEmpty())
	{
		Satir += 8.f * Olcek;
		Yaz(Alt, X + Ic, Satir, Altin, Kucuk, YaziOlcek, false);
		Satir += YaziSatiri;
	}
#if PLATFORM_ANDROID || PLATFORM_IOS
	const TCHAR* ListeIpucu = TEXT("Dokun: görevler ve başarımlar");
#else
	const TCHAR* ListeIpucu = UPadHints::Pick(this, TEXT("J: görevler ve başarımlar"), TEXT("D-pad ↓: görevler ve başarımlar"));
#endif
	Yaz(ListeIpucu, X + Ic, Satir, FLinearColor(1.f, 1.f, 1.f, 0.5f), Kucuk, YaziOlcek * 0.9f, false);

	// Görev bitince ortada mesaj (6 sn, sonra 1 sn'de söner)
	const double Yas = Gorevler->BildirimYasi();
	if (Yas < 7.0 && !Gorevler->Bildirim().IsEmpty())
	{
		const float Saydamlik = Yas < 6.0 ? 1.f : static_cast<float>(7.0 - Yas);
		const float UstOlcek = 1.4f * Olcek;
		const float MesajOlcek = 1.8f * Olcek;
		const float MesajSatiri = SatirYuksekligi(Kucuk, MesajOlcek);
		// Ortada, sağ üstteki görev kutusuna değmeyecek genişlikte
		const float MesajGenisligi = FMath::Min(G * 0.56f, G - 2.f * (Genislik + 2.f * Kenar));
		const float MesajX = (G - MesajGenisligi) * 0.5f;
		const TArray<FString> Mesaj = Sar(Gorevler->Bildirim().ToString(), Kucuk, MesajOlcek, MesajGenisligi - 2.f * Ic);
		const float MesajY = Y * 0.16f;
		const float UstSatir = SatirYuksekligi(Kucuk, UstOlcek) + 8.f * Olcek;
		Kutu(MesajX, MesajY - Ic, MesajGenisligi, UstSatir + Mesaj.Num() * MesajSatiri + 2.f * Ic, FLinearColor(0.f, 0.f, 0.f, 0.5f * Saydamlik));
		Yaz(Gorevler->BildirimBasligi().ToString(), G * 0.5f, MesajY, Altin.CopyWithNewOpacity(Saydamlik), Kucuk, UstOlcek, true);
		float MY = MesajY + UstSatir;
		for (const FString& S : Mesaj)
		{
			Yaz(S, G * 0.5f, MY, FLinearColor(1.f, 1.f, 1.f, Saydamlik), Kucuk, MesajOlcek, true);
			MY += MesajSatiri;
		}
	}

	// Deri Ustası'nın yan görevi: görev kutusunun hemen altında, ana göreve karışmasın diye ayrı kutuda
	const USancakGorevi* Sancak = GetWorld()->GetSubsystem<USancakGorevi>();
	if (const FString Yan = Sancak ? Sancak->Durum(GetOwningPawn()).ToString() : FString(); !Yan.IsEmpty())
	{
		const TArray<FString> YanSatirlari = Sar(Yan, Kucuk, YaziOlcek, Genislik - 2.f * Ic);
		const float YanUst = Ust + Yukseklik + 10.f * Olcek;
		const float YanBoy = Ic * 2.f + (YanSatirlari.Num() + 1) * YaziSatiri;
		const FLinearColor DeriRengi(0.85f, 0.45f, 0.25f);
		Kutu(X, YanUst, Genislik, YanBoy, FLinearColor(0.f, 0.f, 0.f, 0.45f));
		Kutu(X, YanUst, 4.f * Olcek, YanBoy, DeriRengi);
		Yaz(TEXT("YAN GÖREV  ·  Sancağın hazırlanışı"), X + Ic, YanUst + Ic, DeriRengi, Kucuk, YaziOlcek, false);
		for (int32 i = 0; i < YanSatirlari.Num(); ++i)
		{
			Yaz(YanSatirlari[i], X + Ic, YanUst + Ic + (i + 1) * YaziSatiri, FLinearColor::White, Kucuk, YaziOlcek, false);
		}
	}

	if (Gorevler->ListeAcik())
	{
		GorevListesi(Olcek);
	}
}

void ANewrozHUD::HedefIsareti(const FVector& Yer, const FString& Ad, float Olcek)
{
	if (!PlayerOwner) return;
	FVector Goz;
	FRotator Bakis;
	PlayerOwner->GetPlayerViewPoint(Goz, Bakis);

	// İşaret hedefin biraz üstünde; Kawa'nın göz hizasına yakın tutulur ki yokuşta yere gömülmesin
	const FVector Nokta(Yer.X, Yer.Y, FMath::Max(Yer.Z, Goz.Z - 300.f) + 300.f);
	const FVector Yon = Nokta - Goz;
	const bool bOnde = FVector::DotProduct(Bakis.Vector(), Yon) > 0.f;

	const float G = Canvas->ClipX;
	const float Y = Canvas->ClipY;
	const float Kenar = 40.f * Olcek;
	FVector2D Ekran;
	if (bOnde)
	{
		const FVector P = Canvas->Project(Nokta);
		Ekran = FVector2D(P.X, P.Y);
	}
	else
	{
		// Arkadaysa ekranın alt kenarında, hedefin yanında olduğu tarafa
		const float Sag = FVector::DotProduct(FRotationMatrix(Bakis).GetUnitAxis(EAxis::Y), Yon);
		Ekran = FVector2D(Sag >= 0.f ? G - Kenar : Kenar, Y * 0.7f);
	}
	Ekran.X = FMath::Clamp(Ekran.X, Kenar, G - Kenar);
	Ekran.Y = FMath::Clamp(Ekran.Y, Kenar + 60.f * Olcek, Y - Kenar - 40.f * Olcek);

	const float Boy = 16.f * Olcek;
	// Renk düzeltmesi açıksa o renk körlüğünde çevreden ayrılan bir renk; koyu çerçeve her durumda parlaklıkla ayırır
	const UNewrozAyarlar* Ayarlar = UNewrozAyarlar::Get();
	const int32 Duzeltme = Ayarlar ? Ayarlar->RenkDuzeltmesi : 0;
	const FLinearColor IsaretRengi = Duzeltme == 0 ? FLinearColor(1.f, 0.78f, 0.3f, 0.9f)
		: Duzeltme == 3 ? FLinearColor(0.85f, 0.12f, 0.05f, 1.f) : FLinearColor(0.1f, 0.45f, 0.95f, 1.f);
	const auto Elmas = [&](float ElmasBoyu, const FLinearColor& Renk)
	{
		FCanvasTileItem Oge(Ekran - FVector2D(ElmasBoyu * 0.5f), FVector2D(ElmasBoyu), Renk);
		Oge.Rotation = FRotator(0.f, 45.f, 0.f);
		Oge.PivotPoint = FVector2D(0.5f, 0.5f);
		Oge.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Oge);
	};
	Elmas(Boy * 1.7f, FLinearColor(0.f, 0.f, 0.f, 0.85f));
	if (Duzeltme != 0) Elmas(Boy * 1.4f, FLinearColor::White);
	Elmas(Boy, IsaretRengi);

	// Yazı ekrandan taşmasın: ortası kenara yaklaşınca içeri kaydır
	const APawn* Kawa = GetOwningPawn();
	const float Metre = Kawa ? FVector::Dist2D(Kawa->GetActorLocation(), Yer) / 100.f : 0.f;
	const FString Yazi = FString::Printf(TEXT("%s · %.0f m"), *Ad, Metre);
	UFont* Kucuk = GEngine->GetSmallFont();
	const float YaziOlcek = 1.3f * Olcek;
	float YW = 0.f, YH = 0.f;
	Canvas->TextSize(Kucuk, Yazi, YW, YH, YaziOlcek, YaziOlcek);
	const float YaziX = FMath::Clamp(Ekran.X, 10.f + YW * 0.5f, G - 10.f - YW * 0.5f);
	Yaz(Yazi, YaziX, Ekran.Y + Boy, FLinearColor(1.f, 0.9f, 0.6f, 0.95f), Kucuk, YaziOlcek, true);
}

void ANewrozHUD::GorevListesi(float Olcek)
{
	const UGorevYoneticisi* Gorevler = GetGameInstance()->GetSubsystem<UGorevYoneticisi>();
	const float G = Canvas->ClipX;
	const float Y = Canvas->ClipY;
	UFont* Kucuk = GEngine->GetSmallFont();
	const FLinearColor Altin(1.f, 0.78f, 0.3f);

	const float Genislik = 760.f * Olcek;
	const float SatirOlcek = 1.45f * Olcek;
	const float Satir = SatirYuksekligi(Kucuk, SatirOlcek) + 10.f * Olcek;
	const float Yukseklik = 130.f * Olcek + Gorevler->Sayi() * Satir;
	const float X = (G - Genislik) * 0.5f;
	const float Ust = (Y - Yukseklik) * 0.5f;
	Kutu(X, Ust, Genislik, Yukseklik, FLinearColor(0.f, 0.f, 0.f, 0.75f));
	Kutu(X, Ust, Genislik, 4.f * Olcek, Altin);
	Yaz(TEXT("GÖREVLER"), G * 0.5f, Ust + 20.f * Olcek, Altin, Kucuk, 1.8f * Olcek, true);

	float SY = Ust + 70.f * Olcek;
	for (int32 i = 0; i < Gorevler->Sayi(); ++i)
	{
		const FGorevSatiri* S = Gorevler->Satir(i);
		if (!S) continue;
		const bool bBitti = i < Gorevler->Sira();
		const bool bSirada = i == Gorevler->Sira();
		const FLinearColor Renk = bBitti ? FLinearColor(0.55f, 0.75f, 0.5f) : bSirada ? Altin : FLinearColor(1.f, 1.f, 1.f, 0.55f);
		Yaz(FString::Printf(TEXT("%d."), i + 1), X + 24.f * Olcek, SY, Renk, Kucuk, SatirOlcek, false);
		Yaz(S->Baslik.ToString(), X + 60.f * Olcek, SY, Renk, Kucuk, SatirOlcek, false);
		if (bBitti) Yaz(TEXT("bitti"), X + Genislik - 70.f * Olcek, SY, Renk, Kucuk, SatirOlcek, false);
		SY += Satir;
	}
#if PLATFORM_ANDROID || PLATFORM_IOS
	const TCHAR* Ipucu = TEXT("Dokun: başarımlar");
#else
	const TCHAR* Ipucu = UPadHints::Pick(this, TEXT("J: başarımlar"), TEXT("D-pad ↓: başarımlar"));
#endif
	Yaz(Ipucu, G * 0.5f, Ust + Yukseklik - 40.f * Olcek, FLinearColor(1.f, 1.f, 1.f, 0.6f), Kucuk, 1.3f * Olcek, true);
	// Listenin kendisine dokununca da geçilir
	AddHitBox(FVector2D(X, Ust), FVector2D(Genislik, Yukseklik), TEXT("Gorevler"), true);
}

void ANewrozHUD::BasarimiCiz(float Olcek)
{
	UBasarimlar* Basarimlar = GetGameInstance() ? GetGameInstance()->GetSubsystem<UBasarimlar>() : nullptr;
	const UGorevYoneticisi* Gorevler = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGorevYoneticisi>() : nullptr;
	// Liste açıkken bildirim bekler; dar ekranda üst üste binmesinler
	if (Gorevler && Gorevler->BasarimListesiAcik())
	{
		BasarimListesi(Olcek);
		return;
	}
	if (Gorevler && Gorevler->ListeAcik()) return;
	const FBasarim* B = Basarimlar ? Basarimlar->Bildirim() : nullptr;
	if (!B) return;

	// Belirir, durur, son saniyede söner
	const float Yas = Basarimlar->BildirimYasi();
	const float Saydamlik = FMath::Clamp(FMath::Min(Yas / 0.3f, UBasarimlar::BildirimBoyu - Yas), 0.f, 1.f);
	UFont* Kucuk = GEngine->GetSmallFont();
	const FLinearColor Altin(1.f, 0.78f, 0.3f, Saydamlik);

	// Sol üstte; ortadaki görev mesajına ve sağdaki görev kutusuna değmez. Üstünde tuşlar, saat (#155)
	// ve telefonda düğmeler (Çanta, #152, #157), altında şenliğin ve son savaşın kutusu için yer kalır
	const float X = 20.f * Olcek;
	// (son savaşın kutusu küçük ekranda yukarı kayıyor, orada bildirim onun altına iner)
	const float Ust = (Olcek < 0.8f ? 330.f : 165.f) * Olcek;
	const float Ic = 14.f * Olcek;
	const float Genislik = 400.f * Olcek;
	const float AdOlcek = 1.6f * Olcek;
	const float YaziOlcek = 1.3f * Olcek;
	const float AdSatiri = SatirYuksekligi(Kucuk, AdOlcek);
	const float YaziSatiri = SatirYuksekligi(Kucuk, YaziOlcek);
	const TArray<FString> Aciklama = Sar(B->Aciklama.ToString(), Kucuk, YaziOlcek, Genislik - 2.f * Ic);
	const float Yukseklik = 2.f * Ic + YaziSatiri + AdSatiri + Aciklama.Num() * YaziSatiri;
	Kutu(X, Ust, Genislik, Yukseklik, FLinearColor(0.f, 0.f, 0.f, 0.55f * Saydamlik));
	Kutu(X, Ust, 4.f * Olcek, Yukseklik, Altin);

	float Satir = Ust + Ic;
	Yaz(FString::Printf(TEXT("BAŞARIM  ·  %d/%d"), Basarimlar->KazanilanSayisi(), Basarimlar->Hepsi().Num()), X + Ic, Satir, Altin, Kucuk, YaziOlcek, false);
	Satir += YaziSatiri;
	Yaz(B->Ad.ToString(), X + Ic, Satir, FLinearColor(1.f, 1.f, 1.f, Saydamlik), Kucuk, AdOlcek, false);
	Satir += AdSatiri;
	for (const FString& S : Aciklama)
	{
		Yaz(S, X + Ic, Satir, FLinearColor(0.85f, 0.85f, 0.85f, Saydamlik), Kucuk, YaziOlcek, false);
		Satir += YaziSatiri;
	}
	Basarimlar->BildirimCizildi(GetWorld()->GetDeltaSeconds());
}

void ANewrozHUD::BasarimListesi(float Olcek)
{
	const UBasarimlar* Basarimlar = GetGameInstance()->GetSubsystem<UBasarimlar>();
	if (!Basarimlar) return;
	const float G = Canvas->ClipX;
	const float Y = Canvas->ClipY;
	UFont* Kucuk = GEngine->GetSmallFont();
	const FLinearColor Altin(1.f, 0.78f, 0.3f);

	const float Genislik = 760.f * Olcek;
	const float AdOlcek = 1.45f * Olcek;
	const float YaziOlcek = 1.2f * Olcek;
	const float AdSatiri = SatirYuksekligi(Kucuk, AdOlcek);
	const float Satir = AdSatiri + SatirYuksekligi(Kucuk, YaziOlcek) + 14.f * Olcek;
	const float Yukseklik = 130.f * Olcek + Basarimlar->Hepsi().Num() * Satir;
	const float X = (G - Genislik) * 0.5f;
	const float Ust = (Y - Yukseklik) * 0.5f;
	Kutu(X, Ust, Genislik, Yukseklik, FLinearColor(0.f, 0.f, 0.f, 0.85f));
	Kutu(X, Ust, Genislik, 4.f * Olcek, Altin);
	Yaz(FString::Printf(TEXT("BAŞARIMLAR  %d/%d"), Basarimlar->KazanilanSayisi(), Basarimlar->Hepsi().Num()), G * 0.5f, Ust + 20.f * Olcek, Altin, Kucuk, 1.8f * Olcek, true);

	float SY = Ust + 70.f * Olcek;
	for (const FBasarim& B : Basarimlar->Hepsi())
	{
		const bool bKazanildi = Basarimlar->Kazanildi(B.Id);
		int32 Var = 0, Gereken = 0;
		Basarimlar->Ilerleme(B, Var, Gereken);
		const FLinearColor Renk = bKazanildi ? Altin : FLinearColor(1.f, 1.f, 1.f, 0.7f);
		const FString Durum = bKazanildi ? FString(TEXT("kazanıldı")) : FString::Printf(TEXT("%d/%d"), Var, Gereken);
		float W = 0.f, H = 0.f;
		Canvas->TextSize(Kucuk, Durum, W, H, AdOlcek, AdOlcek);
		Yaz(B.Ad.ToString(), X + 24.f * Olcek, SY, Renk, Kucuk, AdOlcek, false);
		Yaz(Durum, X + Genislik - 24.f * Olcek - W, SY, Renk, Kucuk, AdOlcek, false);
		Yaz(B.Aciklama.ToString(), X + 24.f * Olcek, SY + AdSatiri, FLinearColor(1.f, 1.f, 1.f, 0.55f), Kucuk, YaziOlcek, false);
		SY += Satir;
	}
#if PLATFORM_ANDROID || PLATFORM_IOS
	const TCHAR* Ipucu = TEXT("Dokun: kapat");
#else
	const TCHAR* Ipucu = UPadHints::Pick(this, TEXT("J: kapat"), TEXT("D-pad ↓: kapat"));
#endif
	Yaz(Ipucu, G * 0.5f, Ust + Yukseklik - 40.f * Olcek, FLinearColor(1.f, 1.f, 1.f, 0.6f), Kucuk, 1.3f * Olcek, true);
	AddHitBox(FVector2D(X, Ust), FVector2D(Genislik, Yukseklik), TEXT("Gorevler"), true);
}

FString ANewrozHUD::EtkilesimTusAdi() const
{
	const UNewrozAyarlar* Ayarlar = UNewrozAyarlar::Get();
	const FKey Tus = Ayarlar ? Ayarlar->Tus(ETusEylemi::Etkilesim) : UNewrozAyarlar::VarsayilanTus(ETusEylemi::Etkilesim);
	const FString Klavye = UNewrozAyarlar::TusAdi(Tus).ToString();
	return UPadHints::Pick(this, *Klavye, TEXT("Y"));
}

void ANewrozHUD::NotifyHitBoxClick(FName BoxName)
{
	Super::NotifyHitBoxClick(BoxName);
	// Arayüz gizliyken (açılış filmi) eski düğme alanları duruyor; görünmeyen düğme çalışmasın
	if (!bShowHUD) return;
	if (BoxName == TEXT("MenuDugmesi"))
	{
		if (ANewrozOyuncuKontrol* Oyuncu = Cast<ANewrozOyuncuKontrol>(PlayerOwner))
		{
			Oyuncu->MenuyuAc();
		}
	}
	else if (BoxName == TEXT("Gorevler"))
	{
		if (UGorevYoneticisi* Gorevler = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGorevYoneticisi>() : nullptr)
		{
			Gorevler->ListeyiAcKapat();
		}
		return;
	}
	UHizliSeyahat* Seyahat = GetWorld()->GetSubsystem<UHizliSeyahat>();
	if (!Seyahat) return;

	const FString Ad = BoxName.ToString();
	if (Ad == TEXT("HaritaDugmesi") || Ad == TEXT("HaritaKapat"))
	{
		Seyahat->HaritaAcKapat();
	}
	else if (Ad.StartsWith(TEXT("Durak_")))
	{
		Seyahat->Git(FCString::Atoi(*Ad.RightChop(6)));
	}
}

void ANewrozHUD::SeyahatBildirimi(const UHizliSeyahat& Seyahat, float YOrani, float Olcek)
{
	if (Seyahat.BildirimAlfa() <= 0.f) return;
	Yaz(Seyahat.Bildirim().ToString(), Canvas->ClipX * 0.5f, Canvas->ClipY * YOrani, FLinearColor(1.f, 0.82f, 0.3f, Seyahat.BildirimAlfa()), GEngine->GetSmallFont(), 1.7f * Olcek, true);
}

void ANewrozHUD::Alan(const FVector2D& Yer, const FVector2D& Boyut, FName Ad)
{
	Tiklanabilir.Emplace(FBox2D(Yer, Yer + Boyut), Ad);
	// Fare Tikla() ile, dokunma HUD tıklama kutusuyla gelir (fare için tıklama olayları kapalı)
	AddHitBox(Yer, Boyut, Ad, true);
}

bool ANewrozHUD::Tikla(const FVector2D& Konum)
{
	for (const TPair<FBox2D, FName>& A : Tiklanabilir)
	{
		if (A.Key.IsInside(Konum))
		{
			NotifyHitBoxClick(A.Value);
			return true;
		}
	}
	return false;
}

void ANewrozHUD::HaritayiCiz(UHizliSeyahat& Seyahat, float Olcek)
{
	const float G = Canvas->ClipX;
	const float Y = Canvas->ClipY;
	UFont* Yazi = GEngine->GetSmallFont();

	// Arka plan
	FCanvasTileItem Perde(FVector2D::ZeroVector, FVector2D(G, Y), FLinearColor(0.02f, 0.015f, 0.01f, 0.82f));
	Perde.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Perde);

	// Harita kutusu: solda kare. Web sürümündeki gibi x doğuya, z güneye: Dağ Kapı yukarıda (kuzey),
	// Mardin Kapı aşağıda, Urfa Kapı solda, Yeni Kapı sağda.
	const float Kenar = FMath::Min(Y * 0.8f, G * 0.52f);
	const FVector2D Sol(G * 0.06f, (Y - Kenar) * 0.5f);

	FBox2D Sinir(ForceInit);
	for (const FVector2D& P : Seyahat.SurCizgisi()) Sinir += P;
	const FVector2D Orta = Sinir.GetCenter();
	const float Yaricap = FMath::Max(Sinir.GetExtent().X, Sinir.GetExtent().Y) * 1.25f;
	auto Ekrana = [&](const FVector2D& P)
	{
		return Sol + (FVector2D(0.5f) + (P - Orta) / (2.f * Yaricap)) * Kenar;
	};
	auto Icinde = [&](const FVector2D& P) { return FMath::Abs(P.X - Orta.X) < Yaricap && FMath::Abs(P.Y - Orta.Y) < Yaricap; };

	Kutu(Sol.X, Sol.Y, Kenar, Kenar, FLinearColor(0.32f, 0.26f, 0.18f, 0.55f));

	auto Cokgen = [&](const TArray<FVector2D>& Noktalar, const FLinearColor& Renk, float Kalinlik, bool bKapali)
	{
		const int32 Son = bKapali ? Noktalar.Num() : Noktalar.Num() - 1;
		for (int32 i = 0; i < Son; ++i)
		{
			const FVector2D& A = Noktalar[i];
			const FVector2D& B = Noktalar[(i + 1) % Noktalar.Num()];
			if (!Icinde(A) || !Icinde(B)) continue;
			FCanvasLineItem Cizgi(Ekrana(A), Ekrana(B));
			Cizgi.LineThickness = Kalinlik;
			Cizgi.SetColor(Renk);
			Canvas->DrawItem(Cizgi);
		}
	};
	Cokgen(Seyahat.DicleCizgisi(), FLinearColor(0.2f, 0.5f, 0.75f), 5.f * Olcek, false);
	Cokgen(Seyahat.SurCizgisi(), FLinearColor(0.08f, 0.07f, 0.06f), 6.f * Olcek, true);
	Cokgen(Seyahat.IckaleCizgisi(), FLinearColor(0.12f, 0.1f, 0.08f), 3.f * Olcek, true);

	// Gezilmemiş yerler karanlık; kapılar gidilecek yer olarak üstte görünür kalır
	if (const UHaritaKesfi* Kesif = GetWorld()->GetSubsystem<UHaritaKesfi>())
	{
		const FBox2D Cerceve(Sol, Sol + FVector2D(Kenar));
		for (int32 Z = 0; Z < UHaritaKesfi::KenarSayisi; ++Z)
		{
			for (int32 X = 0; X < UHaritaKesfi::KenarSayisi; ++X)
			{
				if (Kesif->Acik(X, Z)) continue;
				// Yan yana karanlık hücreler tek şerit çizilir
				const int32 Bas = X;
				while (X + 1 < UHaritaKesfi::KenarSayisi && !Kesif->Acik(X + 1, Z)) ++X;
				FVector2D Ust = FVector2D::Max(Ekrana(UHaritaKesfi::Kose(Bas, Z)), Cerceve.Min);
				FVector2D Alt = FVector2D::Min(Ekrana(UHaritaKesfi::Kose(X + 1, Z + 1)), Cerceve.Max);
				// Şeritlerin arasında açık ya da çift koyu çizgi kalmasın diye tam piksele oturur
				Ust = FVector2D(FMath::RoundToDouble(Ust.X), FMath::RoundToDouble(Ust.Y));
				Alt = FVector2D(FMath::RoundToDouble(Alt.X), FMath::RoundToDouble(Alt.Y));
				if (Alt.X > Ust.X && Alt.Y > Ust.Y) Kutu(Ust.X, Ust.Y, Alt.X - Ust.X, Alt.Y - Ust.Y, FLinearColor(0.01f, 0.008f, 0.006f, 0.82f));
			}
		}
	}

	// Kapılar
	const TArray<FSeyahatDuragi>& Duraklar = Seyahat.Duraklar();
	for (int32 i = 0; i < Duraklar.Num(); ++i)
	{
		const FSeyahatDuragi& D = Duraklar[i];
		const FVector2D P = Ekrana(D.Konum);
		const bool bSecili = i == Seyahat.Secili();
		const float R = (bSecili ? 15.f : 11.f) * Olcek;
		if (bSecili)
		{
			FCanvasNGonItem Halka(P, FVector2D(R + 5.f * Olcek), 24, FLinearColor::White);
			Canvas->DrawItem(Halka);
		}
		FCanvasNGonItem Nokta(P, FVector2D(R), 24, D.bAcik ? FLinearColor(1.f, 0.62f, 0.15f) : FLinearColor(0.35f, 0.35f, 0.35f));
		Canvas->DrawItem(Nokta);
		Yaz(D.Ad.ToString(), P.X, P.Y + R + 4.f * Olcek, D.bAcik ? FLinearColor::White : FLinearColor(0.6f, 0.6f, 0.6f), Yazi, 1.25f * Olcek, true);
		Alan(P - FVector2D(R + 6.f * Olcek), FVector2D(2.f * (R + 6.f * Olcek)), FName(*FString::Printf(TEXT("Durak_%d"), i)));
	}

	// Kawa: baktığı yöne ok
	if (const APawn* Kawa = GetOwningPawn())
	{
		const FVector Yer = Kawa->GetActorLocation() / 100.f;
		// Haritanın dışındaysa (son savaşın tapınağı) kenarında kalsın
		const FVector2D Burasi(FMath::Clamp(Yer.X, Orta.X - Yaricap, Orta.X + Yaricap), FMath::Clamp(Yer.Y, Orta.Y - Yaricap, Orta.Y + Yaricap));
		const FVector2D P = Ekrana(Burasi);
		const float Aci = FMath::DegreesToRadians(Kawa->GetActorRotation().Yaw);
		const FVector2D Ileri(FMath::Cos(Aci), FMath::Sin(Aci));   // Unreal X → ekran sağ, Y → ekran aşağı
		const FVector2D Yan(-Ileri.Y, Ileri.X);
		const float B = 14.f * Olcek;
		FCanvasTriangleItem Ok(P + Ileri * B, P - Ileri * B * 0.6f + Yan * B * 0.7f, P - Ileri * B * 0.6f - Yan * B * 0.7f, GWhiteTexture);
		Ok.SetColor(FLinearColor(0.95f, 0.2f, 0.1f));
		Canvas->DrawItem(Ok);
	}

	// Sağda liste
	const float X = Sol.X + Kenar + 50.f * Olcek;
	float Satir = Sol.Y;
	Yaz(TEXT("Hızlı seyahat"), X, Satir, FLinearColor(1.f, 0.82f, 0.3f), Yazi, 2.2f * Olcek, false);
	Satir += 60.f * Olcek;
	Yaz(TEXT("Harita gezdikçe, kapılar yanına gidince açılır."), X, Satir, FLinearColor(1.f, 1.f, 1.f, 0.7f), Yazi, 1.3f * Olcek, false);
	Satir += 50.f * Olcek;
	const float SatirBoyu = 52.f * Olcek;
	for (int32 i = 0; i < Duraklar.Num(); ++i)
	{
		const FSeyahatDuragi& D = Duraklar[i];
		const bool bSecili = i == Seyahat.Secili();
		if (bSecili)
		{
			FCanvasTileItem Isik(FVector2D(X - 14.f * Olcek, Satir - 6.f * Olcek), FVector2D(G - X - 40.f * Olcek, SatirBoyu - 6.f * Olcek), FLinearColor(1.f, 0.62f, 0.15f, 0.22f));
			Isik.BlendMode = SE_BLEND_Translucent;
			Canvas->DrawItem(Isik);
		}
		const FLinearColor Renk = D.bAcik ? (bSecili ? FLinearColor(1.f, 0.82f, 0.3f) : FLinearColor::White) : FLinearColor(0.55f, 0.55f, 0.55f);
		Yaz(FString::Printf(TEXT("%s  %s"), bSecili ? TEXT("›") : TEXT(" "), *D.Ad.ToString()), X, Satir, Renk, Yazi, 1.6f * Olcek, false);
		Yaz(D.bAcik ? TEXT("açık") : TEXT("kilitli"), G - 118.f * Olcek, Satir + 4.f * Olcek, Renk, Yazi, 1.3f * Olcek, false);
		Alan(FVector2D(X - 14.f * Olcek, Satir - 6.f * Olcek), FVector2D(G - X - 40.f * Olcek, SatirBoyu - 6.f * Olcek),
			FName(*FString::Printf(TEXT("Durak_%d"), i)));
		Satir += SatirBoyu;
	}
	Satir += 20.f * Olcek;
#if PLATFORM_ANDROID || PLATFORM_IOS
	const TCHAR* Ipucu = TEXT("Gitmek için bir kapıya dokun");
#else
	const TCHAR* Ipucu = UPadHints::Pick(this, TEXT("W/S seç · E git · M kapat · tıkla: git"), TEXT("D-pad ↑ ↓ seç · A git · B kapat"));
#endif
	Yaz(Ipucu, X, Satir, FLinearColor(1.f, 1.f, 1.f, 0.7f), Yazi, 1.3f * Olcek, false);
	const FVector2D KapatBoyut(140.f * Olcek, 50.f * Olcek);
	const FVector2D KapatYer(X, Satir + 50.f * Olcek);
	FCanvasTileItem Kapat(KapatYer, KapatBoyut, FLinearColor(0.f, 0.f, 0.f, 0.5f));
	Kapat.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Kapat);
	Yaz(TEXT("Kapat"), KapatYer.X + KapatBoyut.X * 0.5f, KapatYer.Y + 10.f * Olcek, FLinearColor::White, Yazi, 1.5f * Olcek, true);
	Alan(KapatYer, KapatBoyut, TEXT("HaritaKapat"));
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

