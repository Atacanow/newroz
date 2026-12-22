#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "KurmanciAdlar.h"
#include "AdOnericiWidget.generated.h"

class UButton;
class UEditableTextBox;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKurmanciAdDegisti, const FString&, Ad, const FKurmanciAd&, Kayit);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKurmanciAdOnaylandi, const FString&, Ad, const FKurmanciAd&, Kayit);

/**
 * Karakter oluşturma ekranı (#88) içine gömülebilen UMG Kürtçe (Kurmancî) ad önerici (#93).
 * Web sürümündeki NameSuggester.ts + style.css tasarımıyla birebir uyumludur:
 * Tümü/Kadın/Erkek filtreleri, düzenlenebilir ad kutusu, Rastgele Ad düğmesi, anlam notu ve Onayla düğmesi.
 */
UCLASS()
class NEWROZ_API UAdOnericiWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Ad kutusu her değiştiğinde tetiklenir. */
	UPROPERTY(BlueprintAssignable, Category = "Newroz|Ad Onerici")
	FOnKurmanciAdDegisti OnAdDegisti;

	/** Kullanıcı "Onayla" düğmesine bastığında veya Enter'a bastığında tetiklenir. */
	UPROPERTY(BlueprintAssignable, Category = "Newroz|Ad Onerici")
	FOnKurmanciAdOnaylandi OnAdOnaylandi;

	/** Seçili filtreye göre rastgele bir Kurmancî ad önerir (havuz bitmeden aynı adı tekrarlamaz). */
	UFUNCTION(BlueprintCallable, Category = "Newroz|Ad Onerici")
	void YeniAdOner();

	/** Metin kutusundaki geçerli adı döner. */
	UFUNCTION(BlueprintCallable, Category = "Newroz|Ad Onerici")
	FString GetSeciliAd() const;

	UFUNCTION(BlueprintCallable, Category = "Newroz|Ad Onerici")
	const FKurmanciAd& GetMevcutKayit() const { return MevcutKayit; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	EAdCinsiyet SeciliCinsiyet = EAdCinsiyet::Tumu;
	FKurmanciAd MevcutKayit;
	bool bKayitBulundu = false;
	bool bArayuzKuruldu = false;
	TSet<FString> Gorulenler;

	UPROPERTY(Transient) TObjectPtr<UEditableTextBox> AdKutusu;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> NotBaslikMetni;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> NotAnlamMetni;
	UPROPERTY(Transient) TObjectPtr<UButton> TumuDugmesi;
	UPROPERTY(Transient) TObjectPtr<UButton> KadinDugmesi;
	UPROPERTY(Transient) TObjectPtr<UButton> ErkekDugmesi;

	void ArayuzuKur();
	void CinsiyetDugmeleriniGuncelle();
	void NotuGuncelle();
	void Onayla();

	UFUNCTION() void TumuSecildi();
	UFUNCTION() void KadinSecildi();
	UFUNCTION() void ErkekSecildi();
	UFUNCTION() void RastgeleTiklandi();
	UFUNCTION() void OnaylaTiklandi();
	UFUNCTION() void MetinDegisti(const FText& YeniMetin);
	UFUNCTION() void MetinOnaylandi(const FText& Metin, ETextCommit::Type Yontem);
};
