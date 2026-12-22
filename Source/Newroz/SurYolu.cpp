#include "SurYolu.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogSurYolu, Log, All);

namespace
{
	// Araclar/haritayi_kur.py ile aynı ölçüler (m)
	constexpr float SurYuksekligi = 12.f;
	constexpr float SurKalinligi = 3.2f;
	constexpr float KemerYuksekligi = 13.f;   // kapı kemerinin üstü (SUR_Y - 3 + 4)

	// Sur üstü: dış kenarda 0,5 m korkuluk, kalanı yürüyüş yolu. Yanal ölçü sur ortasından,
	// sur içine doğru artı.
	constexpr float KorkulukKalinligi = 0.5f;
	constexpr float KorkulukYanal = -SurKalinligi / 2.f + KorkulukKalinligi / 2.f;
	constexpr float YolGenisligi = SurKalinligi - KorkulukKalinligi;
	constexpr float YolYanal = KorkulukKalinligi / 2.f;
	constexpr float KorkulukBoyu = 1.1f;
	constexpr float MazgalBoyu = 0.6f;

	// Sur üstünden burca çıkan basamaklar
	constexpr float BurcBasamakRiht = 0.3f;
	constexpr float BurcBasamakGenis = 0.4f;

	// Yerden sur üstüne çıkan merdiven: 40 basamak × 30 cm, 45 cm basamak, 2 m sahanlık
	constexpr int32 MerdivenBasamak = 40;
	constexpr float MerdivenGenis = 0.45f;
	constexpr float MerdivenEni = 2.2f;
	constexpr float Sahanlik = 2.f;
	constexpr float MerdivenYanal = SurKalinligi / 2.f + 0.05f + MerdivenEni / 2.f;

	struct FHarita
	{
		TArray<FVector2D> Sur;
		TSet<int32> Buyuk;
		TSet<int32> KapiKenarlari;
		float KapiGenisligi = 8.f;
	};

	bool HaritayiOku(FHarita& H)
	{
		FString Metin;
		if (!FFileHelper::LoadFileToString(Metin, *(FPaths::ProjectDir() / TEXT("Veri/harita.json"))))
		{
			return false;
		}
		TSharedPtr<FJsonObject> Kok;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Metin), Kok) || !Kok.IsValid())
		{
			return false;
		}
		const TArray<TSharedPtr<FJsonValue>>* Sur = nullptr;
		if (!Kok->TryGetArrayField(TEXT("disSur"), Sur))
		{
			return false;
		}
		for (const TSharedPtr<FJsonValue>& Nokta : *Sur)
		{
			const TArray<TSharedPtr<FJsonValue>>& XZ = Nokta->AsArray();
			if (XZ.Num() >= 2) H.Sur.Add(FVector2D(XZ[0]->AsNumber(), XZ[1]->AsNumber()));
		}
		const TArray<TSharedPtr<FJsonValue>>* Dizi = nullptr;
		if (Kok->TryGetArrayField(TEXT("buyukBurclar"), Dizi))
		{
			for (const TSharedPtr<FJsonValue>& D : *Dizi) H.Buyuk.Add(static_cast<int32>(D->AsNumber()));
		}
		if (Kok->TryGetArrayField(TEXT("kapilar"), Dizi))
		{
			for (const TSharedPtr<FJsonValue>& D : *Dizi)
			{
				const TSharedPtr<FJsonObject>* Kapi = nullptr;
				if (D->TryGetObject(Kapi)) H.KapiKenarlari.Add(static_cast<int32>((*Kapi)->GetNumberField(TEXT("edge"))));
			}
		}
		Kok->TryGetNumberField(TEXT("kapiGenisligi"), H.KapiGenisligi);
		return H.Sur.Num() >= 3;
	}
}

ASurYolu::ASurYolu()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	RootComponent->SetMobility(EComponentMobility::Static);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Kup(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Burc(TEXT("/Game/Malzemeler/Taslak/MI_BazaltBurc.MI_BazaltBurc"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Bazalt(TEXT("/Game/Malzemeler/Taslak/MI_Bazalt.MI_Bazalt"));

	Basamaklar = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Basamaklar"));
	Korkuluklar = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Korkuluklar"));
	for (UInstancedStaticMeshComponent* Parca : { Basamaklar.Get(), Korkuluklar.Get() })
	{
		Parca->SetupAttachment(RootComponent);
		Parca->SetMobility(EComponentMobility::Static);
		Parca->SetStaticMesh(Kup.Object);
		Parca->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	}
	Basamaklar->SetMaterial(0, Burc.Object);
	Korkuluklar->SetMaterial(0, Bazalt.Object);
	// Korkuluğun üstüne basılıp aşılmasın
	Korkuluklar->CanCharacterStepUpOn = ECB_No;
}

void ASurYolu::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Kur();
}

void ASurYolu::BeginPlay()
{
	Super::BeginPlay();
	if (Basamaklar->GetInstanceCount() == 0)
	{
		Kur();
	}
}

void ASurYolu::Kutu(UInstancedStaticMeshComponent* Hangi, const FVector2D& Merkez, float YawDerece, float Boy, float En, float Taban, float Yukseklik)
{
	// Küp 1 m: ölçek metre cinsinden boyut; harita düzlemi (x, z) → Unreal (X, Y)
	const FVector Yer(Merkez.X * 100.f, Merkez.Y * 100.f, (Taban + Yukseklik / 2.f) * 100.f);
	Hangi->AddInstance(FTransform(FRotator(0.f, YawDerece, 0.f), Yer, FVector(Boy, En, Yukseklik)), /*bWorldSpace=*/true);
}

void ASurYolu::Kur()
{
	Basamaklar->ClearInstances();
	Korkuluklar->ClearInstances();
	MerdivenBaslari.Reset();
	KapiUstleri.Reset();

	FHarita H;
	if (!HaritayiOku(H))
	{
		UE_LOG(LogSurYolu, Warning, TEXT("Veri/harita.json okunamadı; sur merdivenleri kurulmadı"));
		return;
	}

	const int32 N = H.Sur.Num();
	FVector2D Merkez = FVector2D::ZeroVector;
	for (const FVector2D& P : H.Sur) Merkez += P;
	Merkez /= N;

	auto Yaricap = [&](int32 i) { return H.Buyuk.Contains(i) ? 9.5f : 6.f; };
	auto BurcYuksekligi = [&](int32 i) { return H.Buyuk.Contains(i) ? 19.f : 15.f; };
	auto BurcBasamakSayisi = [&](int32 i) { return FMath::CeilToInt((BurcYuksekligi(i) - SurYuksekligi) / BurcBasamakRiht); };
	auto BurcMerdiveniBoyu = [&](int32 i) { return BurcBasamakSayisi(i) * BurcBasamakGenis; };

	// Burç T'den komşu burca doğru giden kenar: W kenar yönü, Ic sur içine bakan normal
	struct FYon { FVector2D T, W, Ic; float Boy; float Yaw; };
	auto Yon = [&](int32 Burc, int32 Komsu)
	{
		FYon Y;
		Y.T = H.Sur[Burc];
		const FVector2D Fark = H.Sur[Komsu] - Y.T;
		Y.Boy = Fark.Size();
		Y.W = Fark / Y.Boy;
		Y.Ic = FVector2D(-Y.W.Y, Y.W.X);
		if (FVector2D::DotProduct(Merkez - Y.T, Y.Ic) < 0.f) Y.Ic = -Y.Ic;
		Y.Yaw = FMath::RadiansToDegrees(FMath::Atan2(Y.W.Y, Y.W.X));
		return Y;
	};
	auto Nokta = [](const FYon& Y, float Boyunca, float Yanal) { return Y.T + Y.W * Boyunca + Y.Ic * Yanal; };

	for (int32 e = 0; e < N; ++e)
	{
		const int32 a = e, b = (e + 1) % N;
		const FYon Y = Yon(a, b);

		// Kenarın iki ucunda sur üstünden burç tepesine çıkan basamaklar
		for (const int32 Burc : { a, b })
		{
			const FYon U = Burc == a ? Y : Yon(b, a);
			const int32 Sayi = BurcBasamakSayisi(Burc);
			const float Riht = (BurcYuksekligi(Burc) - SurYuksekligi) / Sayi;
			const float R = Yaricap(Burc);
			for (int32 k = 1; k <= Sayi; ++k)
			{
				// Her basamak burca kadar dolu bir blok; üst üste binerek merdiven olur
				const float Bas = R - 0.5f, Son = R + (Sayi - k + 1) * BurcBasamakGenis;
				Kutu(Basamaklar, Nokta(U, (Bas + Son) / 2.f, YolYanal), U.Yaw, Son - Bas, YolGenisligi, SurYuksekligi, k * Riht);
				const float KBas = R + (Sayi - k) * BurcBasamakGenis;
				Kutu(Korkuluklar, Nokta(U, KBas + BurcBasamakGenis / 2.f, KorkulukYanal), U.Yaw, BurcBasamakGenis, KorkulukKalinligi,
					SurYuksekligi, k * Riht + KorkulukBoyu);
			}
		}

		// Düz sur üstü: dış kenarda korkuluk ve mazgallar
		const float Bas = Yaricap(a) + BurcMerdiveniBoyu(a);
		const float Son = Y.Boy - Yaricap(b) - BurcMerdiveniBoyu(b);
		if (Son <= Bas) continue;

		const bool bKapi = H.KapiKenarlari.Contains(e);
		const float K0 = Y.Boy / 2.f - H.KapiGenisligi / 2.f, K1 = Y.Boy / 2.f + H.KapiGenisligi / 2.f;
		const float KemerBas = K0 - 0.9f, KemerSon = K1 + 0.9f;
		auto Ustu = [&](float d) { return bKapi && d > KemerBas && d < KemerSon ? KemerYuksekligi : SurYuksekligi; };

		if (bKapi)
		{
			const FVector2D Onu = Nokta(Y, K0 - 6.f, YolYanal);
			KapiUstleri.Add(FTransform(FRotator(0.f, Y.Yaw, 0.f), FVector(Onu.X * 100.f, Onu.Y * 100.f, (SurYuksekligi + 1.f) * 100.f)));

			// Kemer surdan 1 m yüksek: iki yanına üçer rıhtlık basamak
			const float Riht = (KemerYuksekligi - SurYuksekligi) / 3.f;
			for (const float Yon1 : { -1.f, 1.f })
			{
				const float Kenar = Yon1 < 0.f ? K0 : K1;
				Kutu(Basamaklar, Nokta(Y, Kenar + Yon1 * 0.45f, YolYanal), Y.Yaw, 0.9f, YolGenisligi, SurYuksekligi, Riht);
				Kutu(Basamaklar, Nokta(Y, Kenar + Yon1 * 0.225f, YolYanal), Y.Yaw, 0.45f, YolGenisligi, SurYuksekligi, 2.f * Riht);
			}
			Kutu(Korkuluklar, Nokta(Y, (Bas + KemerBas) / 2.f, KorkulukYanal), Y.Yaw, KemerBas - Bas, KorkulukKalinligi, SurYuksekligi, KorkulukBoyu);
			Kutu(Korkuluklar, Nokta(Y, (KemerBas + KemerSon) / 2.f, KorkulukYanal), Y.Yaw, KemerSon - KemerBas, KorkulukKalinligi, SurYuksekligi,
				KemerYuksekligi - SurYuksekligi + KorkulukBoyu);
			Kutu(Korkuluklar, Nokta(Y, (KemerSon + Son) / 2.f, KorkulukYanal), Y.Yaw, Son - KemerSon, KorkulukKalinligi, SurYuksekligi, KorkulukBoyu);
		}
		else
		{
			Kutu(Korkuluklar, Nokta(Y, (Bas + Son) / 2.f, KorkulukYanal), Y.Yaw, Son - Bas, KorkulukKalinligi, SurYuksekligi, KorkulukBoyu);
		}
		for (float d = Bas + 0.6f; d + 1.f <= Son; d += 2.f)
		{
			Kutu(Korkuluklar, Nokta(Y, d + 0.5f, KorkulukYanal), Y.Yaw, 1.f, KorkulukKalinligi, Ustu(d + 0.5f) + KorkulukBoyu, MazgalBoyu);
		}
	}

	// Burç tepelerinde mazgallı çember; sur üstünden gelen basamakların önü açık
	for (int32 t = 0; t < N; ++t)
	{
		const float R = Yaricap(t) - KorkulukKalinligi / 2.f;
		const FVector2D T = H.Sur[t];
		const FVector2D Gelis[] = { Yon(t, (t + N - 1) % N).W, Yon(t, (t + 1) % N).W };
		const float Aciklik = FMath::Asin(FMath::Min(1.f, (SurKalinligi / 2.f + 0.4f) / R));
		const int32 Parca = FMath::Max(16, FMath::CeilToInt(2.f * PI * R / 1.f));
		for (int32 j = 0; j < Parca; ++j)
		{
			const float Aci = (j + 0.5f) * 2.f * PI / Parca;
			const FVector2D Yon2(FMath::Cos(Aci), FMath::Sin(Aci));
			if (FMath::Acos(FMath::Clamp(FVector2D::DotProduct(Yon2, Gelis[0]), -1.f, 1.f)) < Aciklik ||
				FMath::Acos(FMath::Clamp(FVector2D::DotProduct(Yon2, Gelis[1]), -1.f, 1.f)) < Aciklik)
			{
				continue;
			}
			Kutu(Korkuluklar, T + Yon2 * R, FMath::RadiansToDegrees(Aci) + 90.f, 2.f * PI * R / Parca * 1.08f, KorkulukKalinligi,
				BurcYuksekligi(t), j % 2 ? KorkulukBoyu : KorkulukBoyu + MazgalBoyu);
		}
	}

	// Seçili burçların yanına yerden sur üstüne çıkan merdiven: önce gelen, sığmazsa giden kenara
	const float MerdivenBoyu = Sahanlik + MerdivenBasamak * MerdivenGenis;
	const float Riht = SurYuksekligi / MerdivenBasamak;
	for (const int32 t : MerdivenliBurclar)
	{
		if (!H.Sur.IsValidIndex(t)) continue;
		bool bKondu = false;
		for (const int32 Komsu : { (t + N - 1) % N, (t + 1) % N })
		{
			const FYon Y = Yon(t, Komsu);
			const int32 Kenar = Komsu == (t + 1) % N ? t : Komsu;
			const float Ust = Yaricap(t) + BurcMerdiveniBoyu(t) + 1.f;   // sahanlık düz sur üstünün hemen yanında
			const float Alt = Ust + MerdivenBoyu;
			if (Alt > Y.Boy - Yaricap(Komsu) - BurcMerdiveniBoyu(Komsu) - 0.5f) continue;
			if (H.KapiKenarlari.Contains(Kenar))
			{
				const float Orta = Y.Boy / 2.f;   // kapı kenarın ortasında, iki yönden de aynı
				if (Alt > Orta - H.KapiGenisligi / 2.f - 3.f && Ust < Orta + H.KapiGenisligi / 2.f + 3.f) continue;
			}
			for (int32 k = 1; k <= MerdivenBasamak; ++k)
			{
				const float Son = Ust + Sahanlik + (MerdivenBasamak - k) * MerdivenGenis;
				Kutu(Basamaklar, Nokta(Y, (Ust + Son) / 2.f, MerdivenYanal), Y.Yaw, Son - Ust, MerdivenEni, 0.f, k * Riht);
			}
			// Sahanlığın burca bakan ucu boşluk: düz yürüyen aşağı düşmesin, sola sur üstüne dönsün
			Kutu(Korkuluklar, Nokta(Y, Ust + 0.25f, MerdivenYanal), Y.Yaw, KorkulukKalinligi, MerdivenEni, SurYuksekligi, KorkulukBoyu);
			const FVector2D Ayak = Nokta(Y, Alt + 1.5f, MerdivenYanal);
			MerdivenBaslari.Add(FTransform(FRotator(0.f, Y.Yaw + 180.f, 0.f), FVector(Ayak.X * 100.f, Ayak.Y * 100.f, 100.f)));
			bKondu = true;
			break;
		}
		if (!bKondu)
		{
			UE_LOG(LogSurYolu, Warning, TEXT("%d. burcun yanına merdiven sığmadı"), t);
		}
	}

	UE_LOG(LogSurYolu, Log, TEXT("Sur yolu kuruldu: %d merdiven, %d basamak, %d korkuluk parçası"),
		MerdivenBaslari.Num(), Basamaklar->GetInstanceCount(), Korkuluklar->GetInstanceCount());
}

bool USurYoluKurucu::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USurYoluKurucu::OnWorldBeginPlay(UWorld& Dunya)
{
	Super::OnWorldBeginPlay(Dunya);
	if (!Dunya.GetMapName().Contains(TEXT("SurIci")))
	{
		return;
	}
	for (TActorIterator<ASurYolu> It(&Dunya); It; ++It)
	{
		return;   // haritaya elle konmuş
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	P.ObjectFlags |= RF_Transient;
	Dunya.SpawnActor<ASurYolu>(ASurYolu::StaticClass(), FTransform::Identity, P);
}
