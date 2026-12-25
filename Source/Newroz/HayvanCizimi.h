#pragma once

#include "CoreMinimal.h"
#include "HayvanCizimi.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;

/** Hayvanların kurulduğu motor şekilleri. */
enum class EHayvanSekli : uint8 { Kure, Koni, Silindir, Sayi };

/** Bir hayvanın tek parçası: şekli, hayvana göre yeri ve rengi. */
struct FHayvanParcasi
{
	EHayvanSekli Sekil;
	FTransform Yer;
	FLinearColor Renk;
};

/**
 * Dört ayaklı bir hayvanın duruşu, kendi yerine göre (cm; X ileri, Z yukarı, sıfır noktası ayaklarının arası).
 * İki duruş arasında Karistir ile geçilir; bacaklar ayağın yerine göre kendiliğinden bükülür.
 */
struct FHayvanDurusu
{
	FVector Kalca = FVector::ZeroVector;
	FVector Omuz = FVector::ZeroVector;
	/** Sol ön, sağ ön, sol arka, sağ arka. */
	FVector Ayak[4] = {};
	FVector Bas = FVector::ZeroVector;
	/** Başın yana ve aşağı yukarı dönüşü (derece). */
	double BasYana = 0;
	double BasEgim = 0;
	/** Kuyruğun kalkıklığı (derece; 0 yatay, 90 dik) ve yana savruluşu. */
	double KuyrukKalkik = 0;
	double KuyrukYana = 0;
	/** 1: gözler açık, 0: kapalı. */
	double Goz = 1;
	/** Kulakların geriye yatıklığı (derece). */
	double Kulak = 0;

	void Karistir(const FHayvanDurusu& Hedef, double Oran);
};

/** Bir kedinin tüyü. */
struct FKediRengi
{
	FLinearColor Sirt;
	FLinearColor Karin;
	FLinearColor Cizgi;
	FLinearColor Goz;
	bool bCizgili = false;
};

namespace HayvanSekilleri
{
	NEWROZ_API void Kedi(const FHayvanDurusu& Durus, const FKediRengi& Renk, TArray<FHayvanParcasi>& Parcalar);
	/** Heybesi ve iki küfesiyle yük eşeği. */
	NEWROZ_API void Esek(const FHayvanDurusu& Durus, TArray<FHayvanParcasi>& Parcalar);
	/** İki nokta arasında sarkan yular ipi. */
	NEWROZ_API void Ip(const FVector& Bas, const FVector& Son, double Sarkma, TArray<FHayvanParcasi>& Parcalar);

	/** Yerde kayan ayak olmasın diye adım evresi gidilen yoldan ilerler; Evre 0-1. */
	NEWROZ_API FVector Adim(const FVector& Duran, double Evre, double AdimBoyu, double Kaldirma, double YerdePay);
}

/**
 * Bütün hayvanları tek bileşen kümesinde çizer: her şekil için bir örnekli bileşen, yani hayvan sayısı artsa da
 * çizim çağrısı artmaz. Güvercinlerle aynı malzemeyi kullanır; renk her örneğin kendi verisinde durur.
 */
UCLASS()
class NEWROZ_API UHayvanCizimi : public UObject
{
	GENERATED_BODY()

public:
	UHayvanCizimi();

	/** Bileşenleri verilen aktöre kurar; malzeme bulunamazsa false. */
	bool Kur(AActor& Tutan);
	/** Yeni bir hayvanın parçalarını ekler, sonradan Tasi'ya verilecek sırayı döndürür. */
	int32 Ekle(const FTransform& Yer, const TArray<FHayvanParcasi>& Parcalar);
	void Tasi(int32 Hayvan, const FTransform& Yer, const TArray<FHayvanParcasi>& Parcalar);
	/** Taşınanları çizime gönderir; kare başına bir kez. */
	void Gonder();
	int32 ParcaSayisi() const;

private:
	static constexpr int32 SekilSayisi = static_cast<int32>(EHayvanSekli::Sayi);

	// Kurucuda bulunur ki paketlenen oyuna da girsin
	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> Sekiller;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Bilesenler;

	struct FIlk { int32 Sira[SekilSayisi] = {}; };
	TArray<FIlk> Hayvanlar;
	TArray<FTransform> Yerler[SekilSayisi];
	bool bDegisti = false;
};
