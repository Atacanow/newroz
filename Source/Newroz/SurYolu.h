#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "SurYolu.generated.h"

class UInstancedStaticMeshComponent;

/**
 * Sur üstü yürüyüş yolu. Haritadaki dış sur Veri/harita.json'dan kuruluyor (Araclar/haritayi_kur.py);
 * bu aktör de aynı veriden şunları ekler:
 *  - seçili burçların yanına yerden sur üstüne çıkan taş merdiven,
 *  - sur üstünden her burcun tepesine çıkan kısa basamaklar (sur 12 m, burçlar 15-19 m),
 *  - kapı kemerlerinin üstüne basamak (kemer surdan 1 m yüksek),
 *  - surun dış kenarında ve burç tepelerinde mazgallı korkuluk, dışarı düşülmesin.
 * Sur içine doğru korkuluk yok; gerçekte de yok, oradan şehre atlanabilir.
 */
UCLASS()
class NEWROZ_API ASurYolu : public AActor
{
	GENERATED_BODY()

public:
	ASurYolu();

	/** Yerden merdiven konacak burçlar (harita.json disSur sırasıyla; 4 Keçi, 7 Yedi Kardeş, 8 Evli Beden). */
	UPROPERTY(EditAnywhere, Category = "Sur")
	TArray<int32> MerdivenliBurclar = { 4, 7, 8, 11, 12 };

	/** Yerden çıkan merdivenlerin alt ucu ve çıkış yönü (geliştirici komutu newroz.SuraGit için). */
	TArray<FTransform> MerdivenBaslari;

	/** Kapı kemerlerinin birkaç metre önünde sur üstü, kemere bakarak (geliştirici komutu için). */
	TArray<FTransform> KapiUstleri;

	/** Basamakları ve korkulukları baştan kurar. */
	void Kur();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Sur")
	TObjectPtr<UInstancedStaticMeshComponent> Basamaklar;

	UPROPERTY(VisibleAnywhere, Category = "Sur")
	TObjectPtr<UInstancedStaticMeshComponent> Korkuluklar;

private:
	/** Merkezi (m, harita düzleminde) verilen, Taban'dan Yukseklik kadar yükselen kutu. Boyut: boy, en (m). */
	void Kutu(UInstancedStaticMeshComponent* Hangi, const FVector2D& Merkez, float YawDerece, float Boy, float En, float Taban, float Yukseklik);
};

/** SurIci haritasında elle konmuş bir ASurYolu yoksa oyun başlarken bir tane koyar (harita kilitli). */
UCLASS()
class NEWROZ_API USurYoluKurucu : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& Dunya) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
};
