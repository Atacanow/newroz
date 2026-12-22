#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "KurmanciAdlar.generated.h"

UENUM(BlueprintType)
enum class EAdCinsiyet : uint8
{
	Tumu  UMETA(DisplayName = "Tümü"),
	Kadin UMETA(DisplayName = "Kadın"),
	Erkek UMETA(DisplayName = "Erkek")
};

USTRUCT(BlueprintType)
struct NEWROZ_API FKurmanciAd
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Newroz|Ad")
	FString Ad;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Newroz|Ad")
	FString Cinsiyet;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Newroz|Ad")
	FString Anlam;
};

/**
 * Veri/isimler.json dosyasındaki Kurmancî adları (anlamlarıyla) okur ve rastgele ad önerir (#93).
 * Hem C++ hem Blueprint (UMG karakter oluşturma ekranı #88) tarafından kullanılabilir.
 */
UCLASS()
class NEWROZ_API UKurmanciAdKutuphanesi : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Veri/isimler.json içindeki tüm adları bir kez yükler ve önbellekten döner. */
	static const TArray<FKurmanciAd>& TumAdlar();

	/** İstenen cinsiyete göre filtrelenmiş Kurmancî ad listesini döner. */
	UFUNCTION(BlueprintCallable, Category = "Newroz|Ad Onerici")
	static TArray<FKurmanciAd> AdlariGetir(EAdCinsiyet Cinsiyet = EAdCinsiyet::Tumu);

	/** İstenen cinsiyetten rastgele bir Kurmancî ad önerir (mümkünse HaricAd'ı tekrarlamaz). */
	UFUNCTION(BlueprintCallable, Category = "Newroz|Ad Onerici")
	static FKurmanciAd RastgeleAdOner(EAdCinsiyet Cinsiyet = EAdCinsiyet::Tumu, const FString& HaricAd = TEXT(""));

	/** Verilen adı listede arar (büyük/küçük harf duyarsız). Bulursa true döner. */
	UFUNCTION(BlueprintCallable, Category = "Newroz|Ad Onerici")
	static bool AdBul(const FString& ArananAd, FKurmanciAd& BulunanAd);
};
