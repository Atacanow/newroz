#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GorevSatiri.generated.h"

/** Görevin ne zaman biteceği. */
UENUM(BlueprintType)
enum class EGorevKosulu : uint8
{
	/** Hedef yere varınca biter. */
	Var UMETA(DisplayName = "Yere var"),
	/** Hedef yerdeki Newroz ateşi yanınca biter. */
	AtesiYak UMETA(DisplayName = "Ateşi yak"),
};

/**
 * Görev tablosunun bir satırı (/Game/Veri/DT_Gorevler).
 * Tablo Veri/hikaye.json'dan Araclar/gorevleri_kur.py ile üretilir; görevler tablodaki sırayla oynanır.
 */
USTRUCT(BlueprintType)
struct FGorevSatiri : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gorev")
	FText Baslik;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gorev", meta = (MultiLine = true))
	FText Aciklama;

	/** Görev bitince ekranda çıkan yazı. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gorev", meta = (MultiLine = true))
	FText BitisMesaji;

	/** Hedef yerin kimliği (hikaye.json → yerler). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gorev")
	FName Yer;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gorev")
	FText YerAdi;

	/** Hedef yerin ortası (cm). Yükseklik önemsiz; varış yatayda ölçülür. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gorev")
	FVector Hedef = FVector::ZeroVector;

	/** Varış yarıçapı (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gorev", meta = (ClampMin = "100"))
	float Yaricap = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gorev")
	EGorevKosulu Kosul = EGorevKosulu::Var;
};
