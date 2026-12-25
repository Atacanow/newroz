#pragma once

#include "Components/PoseableMeshComponent.h"
#include "CoreMinimal.h"
#include "HayvanGovdesi.generated.h"

/**
 * Dört ayaklı bir hayvanın duruşu, kendi yerine göre (cm; X ileri, Z yukarı, sıfır noktası ayaklarının arası).
 * İki duruş arasında Karistir ile geçilir; bacaklar ayağın yerine göre kendiliğinden bükülür.
 */
struct FHayvanDurusu
{
	/** Arka ve ön bacakların gövdeye bağlandığı yerin ortası. Omuz yalnız gövdenin yönünü verir, boyu iskeletten gelir. */
	FVector Kalca = FVector::ZeroVector;
	FVector Omuz = FVector::ZeroVector;
	/** Sırtın kamburluğu (derece). */
	double Kambur = 0;
	/** Ayakların yere bastığı yer: sol ön, sağ ön, sol arka, sağ arka. */
	FVector Ayak[4] = {};
	/** Ön ve arka bileklerin yatıklığı (derece): 0 ayakta, 80 dolayında bilekten aşağısı yere serilir. */
	double OnBilek = 0;
	double ArkaBilek = 0;
	/** Boynun uzandığı yer. */
	FVector Bas = FVector::ZeroVector;
	/** Başın yana ve aşağı yukarı dönüşü (derece). */
	double BasYana = 0;
	double BasEgim = 0;
	/** Kuyruğun kalkıklığı (derece; 0 geriye yatay, 90 dik) ve yana savruluşu. */
	double KuyrukKalkik = 0;
	double KuyrukYana = 0;
	/** 1: gözler açık, 0: kapalı. */
	double Goz = 1;
	/** Kulakların geriye yatıklığı (derece); iskeletinde kulak olmayanda etkisiz. */
	double Kulak = 0;

	void Karistir(const FHayvanDurusu& Hedef, double Oran);

	/** Yerde kayan ayak olmasın diye adım evresi gidilen yoldan ilerler; Evre 0-1. */
	static FVector Adim(const FVector& Duran, double Evre, double AdimBoyu, double Kaldirma, double YerdePay);
};

UENUM()
enum class EHayvanTuru : uint8 { Kedi, Esek };

/**
 * İskeletli hayvan modeli: hazır animasyon oynatmaz, her karede verilen duruşa göre kemiklerini yerleştirir.
 * Böylece ayaklar gidilen yola uyar, baş istenen yere bakar. Modeller: Kaynaklar/Modeller/KAYNAK.md.
 */
UCLASS()
class NEWROZ_API UHayvanGovdesi : public UPoseableMeshComponent
{
	GENERATED_BODY()

public:
	/** Türün modelini yükler; model ya da beklenen kemikler yoksa false. */
	bool Kur(EHayvanTuru Tur);
	void Durusla(const FHayvanDurusu& Durus);
	/** Son duruşta yularının bağlandığı halka, bileşene göre (yalnız eşekte anlamlı). */
	FVector YularYeri() const { return Yular; }

private:
	/** Üst, alt, bilek, ayak. */
	struct FBacak { int32 Kemik[4]; };

	TArray<int32> Ebeveyn;
	/** Modelin kendi duruşunda kemiklerin bileşene göre yeri ve yönü. */
	TArray<FTransform> Asil;
	/** Kemiklerin asıl duruşa göre dönüşü ve yeni yeri. */
	TArray<FQuat> Donus;
	TArray<FVector> Yer;
	/** Duruşun yerleştirdiği kemikler; gerisi üstündeki kemiğe uyar. */
	TBitArray<> Surulen;

	int32 Govde[3] = {};
	TArray<int32> Boyun;
	int32 Bas = INDEX_NONE;
	int32 Kapak[2] = { INDEX_NONE, INDEX_NONE };
	int32 Kulak[2] = { INDEX_NONE, INDEX_NONE };
	FBacak Bacak[4] = {};
	TArray<int32> Kuyruk;
	FVector YularAsil = FVector::ZeroVector;
	FVector Yular = FVector::ZeroVector;

	void Cevir(int32 Kemik, const FQuat& YeniDonus);
};
