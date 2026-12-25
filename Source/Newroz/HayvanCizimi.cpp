#include "HayvanCizimi.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Motorun küre, koni ve silindiri 100 cm. */
	constexpr double SekilBoyu = 100.0;

	/** Merkezi, ölçüleri (ileri, yana, yukarı) ve dönüşü verilen yumru. */
	FHayvanParcasi Yumru(const FVector& Merkez, const FVector& Olcu, const FLinearColor& Renk, const FQuat& Donus = FQuat::Identity)
	{
		return { EHayvanSekli::Kure, FTransform(Donus, Merkez, Olcu / SekilBoyu), Renk };
	}

	/** A'dan B'ye uzanan yumru; uçları Tasma kadar öteye geçer. */
	FHayvanParcasi Uzun(const FVector& A, const FVector& B, double Tasma, double En, double Boy, const FLinearColor& Renk)
	{
		const FVector Fark = B - A;
		return Yumru((A + B) / 2, FVector(Fark.Size() + 2 * Tasma, En, Boy), Renk, FRotationMatrix::MakeFromXY(Fark, FVector::YAxisVector).ToQuat());
	}

	/** A'dan B'ye silindir ya da (ucu B'de) koni. */
	FHayvanParcasi Cubuk(EHayvanSekli Sekil, const FVector& A, const FVector& B, double Ileri, double En, const FLinearColor& Renk)
	{
		const FVector Fark = B - A;
		return { Sekil, FTransform(FRotationMatrix::MakeFromZY(Fark, FVector::YAxisVector).ToQuat(), (A + B) / 2, FVector(Ileri, En, Fark.Size()) / SekilBoyu), Renk };
	}

	/** İki kemikli bacağın eklemi: üstten ve ayaktan ölçülen boylara uyan, X'te Yon tarafına bükülen nokta. */
	FVector Eklem(const FVector& Ust, const FVector& Ayak, double UstBoy, double AltBoy, double Yon)
	{
		const FVector Fark = Ayak - Ust;
		const double Uzaklik = FMath::Clamp(Fark.Size(), FMath::Abs(UstBoy - AltBoy) + 0.1, UstBoy + AltBoy - 0.01);
		const FVector Dogru = Fark.GetSafeNormal(UE_SMALL_NUMBER, -FVector::ZAxisVector);
		const double Boyunca = (UstBoy * UstBoy - AltBoy * AltBoy + Uzaklik * Uzaklik) / (2 * Uzaklik);
		const double Disa = FMath::Sqrt(FMath::Max(0.0, UstBoy * UstBoy - Boyunca * Boyunca));
		FVector Yana = FVector(Yon, 0, 0) - Dogru * (Yon * Dogru.X);
		Yana = Yana.GetSafeNormal(UE_SMALL_NUMBER, FVector::ZAxisVector);
		return Ust + Dogru * Boyunca + Yana * Disa;
	}

	double Taraf(int32 Bacak) { return Bacak % 2 == 0 ? -1.0 : 1.0; }
}

void FHayvanDurusu::Karistir(const FHayvanDurusu& Hedef, double Oran)
{
	Kalca = FMath::Lerp(Kalca, Hedef.Kalca, Oran);
	Omuz = FMath::Lerp(Omuz, Hedef.Omuz, Oran);
	for (int32 I = 0; I < 4; ++I) Ayak[I] = FMath::Lerp(Ayak[I], Hedef.Ayak[I], Oran);
	Bas = FMath::Lerp(Bas, Hedef.Bas, Oran);
	BasYana = FMath::Lerp(BasYana, Hedef.BasYana, Oran);
	BasEgim = FMath::Lerp(BasEgim, Hedef.BasEgim, Oran);
	KuyrukKalkik = FMath::Lerp(KuyrukKalkik, Hedef.KuyrukKalkik, Oran);
	KuyrukYana = FMath::Lerp(KuyrukYana, Hedef.KuyrukYana, Oran);
	Goz = FMath::Lerp(Goz, Hedef.Goz, Oran);
	Kulak = FMath::Lerp(Kulak, Hedef.Kulak, Oran);
}

FVector HayvanSekilleri::Adim(const FVector& Duran, double Evre, double AdimBoyu, double Kaldirma, double YerdePay)
{
	Evre = FMath::Frac(Evre);
	if (Evre < YerdePay)
	{
		return Duran + FVector(AdimBoyu * (0.5 - Evre / YerdePay), 0, 0);
	}
	const double Havada = (Evre - YerdePay) / (1 - YerdePay);
	return Duran + FVector(AdimBoyu * (FMath::SmoothStep(0.0, 1.0, Havada) - 0.5), 0, Kaldirma * FMath::Sin(Havada * UE_DOUBLE_PI));
}

void HayvanSekilleri::Kedi(const FHayvanDurusu& D, const FKediRengi& Renk, TArray<FHayvanParcasi>& P)
{
	P.Reset();
	const FQuat Govde = FRotationMatrix::MakeFromXY(D.Omuz - D.Kalca, FVector::YAxisVector).ToQuat();
	const FVector Orta = (D.Omuz + D.Kalca) / 2;
	P.Add(Uzun(D.Kalca, D.Omuz, 7.5, 12.5, 14.0, Renk.Sirt));
	P.Add(Yumru(D.Kalca + Govde.RotateVector(FVector(1, 0, -0.5)), FVector(17, 13.5, 15.5), Renk.Sirt, Govde));
	P.Add(Yumru(D.Omuz + Govde.RotateVector(FVector(0, 0, -1)), FVector(15, 12, 15), Renk.Sirt, Govde));
	P.Add(Yumru(Orta + Govde.RotateVector(FVector(0, 0, -2.2)), FVector(32, 11, 11.5), Renk.Karin, Govde));
	P.Add(Yumru(D.Omuz + Govde.RotateVector(FVector(3.8, 0, -1.8)), FVector(10, 9.5, 12), Renk.Karin, Govde));
	// Tekirin sırt çizgileri; düz renklide görünmeyecek kadar küçük kalır, parça sayısı değişmez
	struct FCizgi { double Ileri, Yukari, En, Boy; };
	for (const FCizgi& C : { FCizgi{ -12.6, -0.4, 13.7, 15.7 }, FCizgi{ -6.6, 0.1, 12.2, 13.7 }, FCizgi{ -0.8, 0.1, 12.8, 14.3 }, FCizgi{ 5.0, 0.1, 12.5, 14.0 }, FCizgi{ 11.6, -0.9, 12.2, 15.2 } })
	{
		P.Add(Yumru(Orta + Govde.RotateVector(FVector(C.Ileri, 0, C.Yukari)), Renk.bCizgili ? FVector(2.4, C.En, C.Boy) : FVector(0.01), Renk.Cizgi, Govde));
	}

	for (int32 I = 0; I < 4; ++I)
	{
		const bool bOn = I < 2;
		const FVector Ust = (bOn ? D.Omuz : D.Kalca) + Govde.RotateVector(FVector(bOn ? 0 : -1, Taraf(I) * 4.4, -3.5));
		const FVector Bilek = D.Ayak[I] + FVector(-1, 0, 1.6);
		const FVector Diz = Eklem(Ust, Bilek, bOn ? 9.5 : 10.5, bOn ? 10.0 : 11.5, -1);
		P.Add(Uzun(Ust, Diz, 2.5, bOn ? 5.0 : 6.5, bOn ? 6.0 : 9.0, Renk.Sirt));
		P.Add(Uzun(Diz, Bilek, 1.2, 3.6, 3.8, bOn ? Renk.Karin : Renk.Sirt));
		P.Add(Yumru(D.Ayak[I] + FVector(0.6, 0, 0), FVector(6.0, 4.2, 3.2), Renk.Karin));
	}

	const FQuat Bas = FRotator(D.BasEgim, D.BasYana, 0).Quaternion();
	const auto Yuz = [&](double X, double Y, double Z) { return D.Bas + Bas.RotateVector(FVector(X, Y, Z)); };
	P.Add(Uzun(D.Omuz + Govde.RotateVector(FVector(3, 0, 1.5)), D.Bas + FVector(-1.5, 0, -1), 2.0, 8.0, 8.5, Renk.Sirt));
	P.Add(Yumru(D.Bas, FVector(11.5, 11, 10), Renk.Sirt, Bas));
	for (const double Y : { -1.0, 1.0 })
	{
		P.Add(Yumru(Yuz(4.6, Y * 1.5, -1.9), FVector(4.6, 3.8, 3.6), Renk.Karin, Bas));
		P.Add(Yumru(Yuz(4.65, Y * 2.55, 1.1), FVector(1.9, 2.5, 2.4) * FMath::Max(0.3, D.Goz), Renk.Goz, Bas));
		P.Add(Yumru(Yuz(5.45, Y * 2.75, 1.1), FVector(0.6, FMath::Lerp(2.6, 0.75, D.Goz), FMath::Max(0.35, 1.9 * D.Goz)), FLinearColor(0.004f, 0.004f, 0.004f), Bas));
		const FQuat Kulak = Bas * FRotator(D.Kulak, 0, Y * (14 + D.Kulak * 0.5)).Quaternion();
		const FVector Dip = Yuz(-0.4, Y * 3.5, 3.4);
		P.Add({ EHayvanSekli::Koni, FTransform(Kulak, Dip + Kulak.RotateVector(FVector(0, 0, 2.2)), FVector(2.6, 4.6, 6.0) / SekilBoyu), Renk.Sirt });
		P.Add({ EHayvanSekli::Koni, FTransform(Kulak, Dip + Kulak.RotateVector(FVector(0.6, 0, 1.8)), FVector(2.0, 3.2, 4.6) / SekilBoyu), FLinearColor(0.42f, 0.2f, 0.17f) });
	}
	P.Add(Yumru(Yuz(6.5, 0, -0.6), FVector(1.4, 1.9, 1.3), FLinearColor(0.35f, 0.11f, 0.1f), Bas));

	// Kuyruk: uca doğru kıvrılan altı boğum
	FVector Uc = D.Kalca + Govde.RotateVector(FVector(-7, 0, 2.5));
	for (int32 I = 0; I < 6; ++I)
	{
		const double Oran = I / 5.0;
		const double Kalkik = FMath::DegreesToRadians(D.KuyrukKalkik + 18 * FMath::Sin(Oran * UE_DOUBLE_PI));
		const double Yana = FMath::DegreesToRadians(D.KuyrukYana * (0.35 + Oran));
		FVector Sonraki = Uc + FVector(-FMath::Cos(Kalkik) * FMath::Cos(Yana), FMath::Cos(Kalkik) * FMath::Sin(Yana), FMath::Sin(Kalkik)) * 4.8;
		Sonraki.Z = FMath::Max(Sonraki.Z, 1.8);
		P.Add(Uzun(Uc, Sonraki, 1.4, 3.6 - Oran, 3.6 - Oran, Renk.bCizgili && I % 2 == 1 ? Renk.Cizgi : Renk.Sirt));
		Uc = Sonraki;
	}
}

void HayvanSekilleri::Esek(const FHayvanDurusu& D, TArray<FHayvanParcasi>& P)
{
	const FLinearColor Post(0.13f, 0.11f, 0.095f), Acik(0.36f, 0.32f, 0.27f), Koyu(0.035f, 0.03f, 0.028f);
	const FLinearColor Hasir(0.24f, 0.14f, 0.055f), HasirKoyu(0.12f, 0.065f, 0.025f), Keten(0.32f, 0.25f, 0.16f), Kirmizi(0.33f, 0.035f, 0.03f), Ceviz(0.17f, 0.085f, 0.035f);
	P.Reset();
	const FQuat Govde = FRotationMatrix::MakeFromXY(D.Omuz - D.Kalca, FVector::YAxisVector).ToQuat();
	const FVector Orta = (D.Omuz + D.Kalca) / 2;
	const auto Sirt = [&](double X, double Y, double Z) { return Orta + Govde.RotateVector(FVector(X, Y, Z)); };
	P.Add(Uzun(D.Kalca, D.Omuz, 21, 43, 47, Post));
	P.Add(Yumru(D.Kalca + Govde.RotateVector(FVector(-1, 0, 1)), FVector(50, 41, 47), Post, Govde));
	P.Add(Yumru(D.Omuz + Govde.RotateVector(FVector(2, 0, 0)), FVector(42, 37, 50), Post, Govde));
	P.Add(Yumru(Sirt(-2, 0, -7), FVector(88, 38, 39), Acik, Govde));
	// Eşeğin sırtındaki koyu haç: omurga boyunca ve omuzlardan aşağı
	P.Add(Yumru(Sirt(0, 0, 14), FVector(112, 5, 21), Koyu, Govde));
	P.Add(Yumru(D.Omuz + Govde.RotateVector(FVector(1, 0, 3)), FVector(5, 38.5, 46), Koyu, Govde));

	for (int32 I = 0; I < 4; ++I)
	{
		const bool bOn = I < 2;
		const FVector Ust = (bOn ? D.Omuz : D.Kalca) + Govde.RotateVector(FVector(bOn ? 2 : -5, Taraf(I) * 11.5, -10));
		const FVector Bilek = D.Ayak[I] + FVector(-2, 0, 9);
		const FVector Diz = Eklem(Ust, Bilek, 35, 37, bOn ? 1 : -1);
		P.Add(Uzun(Ust, Diz, 7, bOn ? 13 : 16, bOn ? 16 : 24, Post));
		P.Add(Cubuk(EHayvanSekli::Silindir, Diz, Bilek, 7.5, 7, Post));
		P.Add(Yumru(Diz, FVector(10.5, 9.5, 11), Post));
		P.Add(Yumru(Bilek, FVector(9, 8.5, 9), Post));
		P.Add(Cubuk(EHayvanSekli::Silindir, D.Ayak[I], Bilek + FVector(1, 0, -2), 10, 9, Koyu));
	}

	const FQuat Bas = FRotator(D.BasEgim, D.BasYana, 0).Quaternion();
	const auto Yuz = [&](double X, double Y, double Z) { return D.Bas + Bas.RotateVector(FVector(X, Y, Z)); };
	const FVector Boyun = D.Omuz + Govde.RotateVector(FVector(9, 0, 9));
	P.Add(Uzun(Boyun, D.Bas + FVector(-3, 0, -1), 9, 18, 27, Post));
	P.Add(Uzun(Boyun + FVector(-6, 0, 11), D.Bas + FVector(-9, 0, 9), 4, 4.5, 10, Koyu));
	P.Add(Yumru(Yuz(2, 0, 0), FVector(29, 18, 22), Post, Bas));
	P.Add(Yumru(Yuz(16, 0, -1.5), FVector(34, 14, 16), Post, Bas));
	P.Add(Yumru(Yuz(28, 0, -2.5), FVector(17, 13.5, 14), Acik, Bas));
	for (const double Y : { -1.0, 1.0 })
	{
		P.Add(Yumru(Yuz(8, Y * 6.7, 3.5), FVector(7.5, 4.2, 6.5), Acik, Bas));
		P.Add(Yumru(Yuz(8.4, Y * 8.0, 3.5), FVector(4.4, 2.6, FMath::Max(0.5, 4.0 * D.Goz)), Koyu, Bas));
		P.Add(Yumru(Yuz(35, Y * 3.6, -0.5), FVector(2.2, 2.0, 3.0), Koyu, Bas));
		const FQuat Kulak = Bas * FRotator(12 + D.Kulak - D.BasEgim * 0.6, 0, Y * 17).Quaternion();
		const FVector Dip = Yuz(-6, Y * 6, 9);
		P.Add(Yumru(Dip + Kulak.RotateVector(FVector(0, 0, 12)), FVector(5, 8.5, 29), Post, Kulak));
		P.Add(Yumru(Dip + Kulak.RotateVector(FVector(1.2, 0, 11.5)), FVector(3.6, 5.6, 23), Acik * 0.8f, Kulak));
		P.Add(Yumru(Dip + Kulak.RotateVector(FVector(-0.4, 0, 23)), FVector(4.4, 6, 8), Koyu, Kulak));
	}
	// Yular: burunluk ve ensesi
	P.Add(Yumru(Yuz(20, 0, -1.7), FVector(2.6, 15.2, 17), Kirmizi, Bas));
	P.Add(Yumru(Yuz(-3, 0, -0.5), FVector(2.6, 18.6, 23), Kirmizi, Bas));

	const FVector Kok = D.Kalca + Govde.RotateVector(FVector(-24, 0, 10));
	const double Yana = FMath::DegreesToRadians(D.KuyrukYana);
	const FVector Uc = Kok + FVector(-8, 34 * FMath::Sin(Yana), -34 * FMath::Cos(Yana));
	P.Add(Uzun(Kok, Uc, 2, 4, 4, Post));
	P.Add(Uzun(Uc, Uc + (Uc - Kok) * 0.42, 3, 6.5, 6.5, Koyu));

	// Yük: çul, semer, iki yanda küfe, küfelerde ceviz
	P.Add(Yumru(Sirt(-3, 0, 6), FVector(56, 47, 43), Kirmizi, Govde));
	P.Add(Yumru(Sirt(-3, 0, 9.5), FVector(44, 45, 41), Keten, Govde));
	P.Add(Cubuk(EHayvanSekli::Silindir, Sirt(-3, -30, 29), Sirt(-3, 30, 29), 6, 6, HasirKoyu));
	for (const double Y : { -1.0, 1.0 })
	{
		const FVector Dip = Sirt(-3, Y * 36, -16), Agiz = Sirt(-3, Y * 38, 20);
		P.Add(Cubuk(EHayvanSekli::Silindir, Dip, Agiz, 42, 29, Hasir));
		for (const double Z : { 0.06, 0.5, 0.96 })
		{
			const FVector Kusak = FMath::Lerp(Dip, Agiz, Z);
			P.Add(Cubuk(EHayvanSekli::Silindir, Kusak - FVector(0, 0, 1.6), Kusak + FVector(0, 0, 1.6), 44, 31, HasirKoyu));
		}
		P.Add(Yumru(Agiz, FVector(37, 25, 13), Ceviz, Govde));
		for (int32 I = 0; I < 7; ++I)
		{
			const double Aci = I * UE_DOUBLE_TWO_PI / 6 + Y;
			const double Uzak = I == 6 ? 0.0 : 1.0;
			P.Add(Yumru(Agiz + Govde.RotateVector(FVector(FMath::Cos(Aci) * 11 * Uzak, FMath::Sin(Aci) * 7 * Uzak, 7 - 2.5 * Uzak)), FVector(7.5, 7, 7), Ceviz * (I % 2 ? 1.25f : 0.8f)));
		}
	}
}

void HayvanSekilleri::Ip(const FVector& Bas, const FVector& Son, double Sarkma, TArray<FHayvanParcasi>& P)
{
	constexpr int32 Bogum = 8;
	FVector Once = Bas;
	for (int32 I = 1; I <= Bogum; ++I)
	{
		const double Oran = static_cast<double>(I) / Bogum;
		const FVector Simdi = FMath::Lerp(Bas, Son, Oran) - FVector(0, 0, Sarkma * 4 * Oran * (1 - Oran));
		P.Add(Cubuk(EHayvanSekli::Silindir, Once, Simdi, 1.8, 1.8, FLinearColor(0.3f, 0.2f, 0.1f)));
		Once = Simdi;
	}
}

UHayvanCizimi::UHayvanCizimi()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Kure(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Koni(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Silindir(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Sekiller = { Kure.Object, Koni.Object, Silindir.Object };
}

bool UHayvanCizimi::Kur(AActor& Tutan)
{
	UMaterialInterface* Tuy = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Hayvanlar/M_Feather.M_Feather"));
	if (!Tuy || Sekiller.Contains(nullptr)) return false;
	for (UStaticMesh* Sekil : Sekiller)
	{
		UInstancedStaticMeshComponent* Bilesen = NewObject<UInstancedStaticMeshComponent>(&Tutan);
		Bilesen->SetStaticMesh(Sekil);
		Bilesen->SetMaterial(0, Tuy);
		Bilesen->SetMobility(EComponentMobility::Movable);
		Bilesen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Bilesen->SetNumCustomDataFloats(3);
		Bilesen->SetupAttachment(Tutan.GetRootComponent());
		Bilesen->RegisterComponent();
		Bilesenler.Add(Bilesen);
	}
	return true;
}

int32 UHayvanCizimi::Ekle(const FTransform& Yer, const TArray<FHayvanParcasi>& Parcalar)
{
	FIlk& Ilk = Hayvanlar.AddDefaulted_GetRef();
	for (int32 S = 0; S < SekilSayisi; ++S) Ilk.Sira[S] = Yerler[S].Num();
	for (const FHayvanParcasi& Parca : Parcalar)
	{
		const int32 S = static_cast<int32>(Parca.Sekil);
		const FTransform Son = Parca.Yer * Yer;
		Yerler[S].Add(Son);
		const int32 Sira = Bilesenler[S]->AddInstance(Son, true);
		Bilesenler[S]->SetCustomDataValue(Sira, 0, Parca.Renk.R);
		Bilesenler[S]->SetCustomDataValue(Sira, 1, Parca.Renk.G);
		Bilesenler[S]->SetCustomDataValue(Sira, 2, Parca.Renk.B);
	}
	return Hayvanlar.Num() - 1;
}

void UHayvanCizimi::Tasi(int32 Hayvan, const FTransform& Yer, const TArray<FHayvanParcasi>& Parcalar)
{
	FIlk Sira = Hayvanlar[Hayvan];
	for (const FHayvanParcasi& Parca : Parcalar)
	{
		const int32 S = static_cast<int32>(Parca.Sekil);
		Yerler[S][Sira.Sira[S]++] = Parca.Yer * Yer;
	}
	bDegisti = true;
}

void UHayvanCizimi::Gonder()
{
	if (!bDegisti) return;
	bDegisti = false;
	// Çizim durumu kirli diye işaretlenmez: örnek verisi çizime kendiliğinden gider, işaret her karede bütün bileşeni yeniden kurdururdu
	for (int32 S = 0; S < SekilSayisi; ++S)
	{
		if (Yerler[S].Num()) Bilesenler[S]->BatchUpdateInstancesTransforms(0, Yerler[S], true, false, true);
	}
}

int32 UHayvanCizimi::ParcaSayisi() const
{
	int32 Toplam = 0;
	for (const TArray<FTransform>& Liste : Yerler) Toplam += Liste.Num();
	return Toplam;
}
