#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "KawaCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class UInputAction;
class UInputMappingContext;

/**
 * Demirci Kawa: üçüncü şahıs kamerayla yürüyen, koşan, zıplayan oyuncu karakteri.
 * Gerçek model gelene kadar silindir gövde ve küre baştan oluşan yer tutucu bir bedeni var.
 * Tuşlar kodda tanımlı (W A S D, fare, Shift, Boşluk); ayrı girdi dosyası gerekmez.
 */
UCLASS()
class NEWROZ_API AKawaCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AKawaCharacter();

	/** Yürüme hızı (cm/sn). Web sürümündeki Kawa: 3,4 m/sn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kawa")
	float YurumeHizi = 340.f;

	/** Shift basılıyken koşma hızı (cm/sn). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kawa")
	float KosmaHizi = 650.f;

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Kawa")
	TObjectPtr<USpringArmComponent> KameraKolu;

	UPROPERTY(VisibleAnywhere, Category = "Kawa")
	TObjectPtr<UCameraComponent> Kamera;

	UPROPERTY(VisibleAnywhere, Category = "Kawa")
	TObjectPtr<UStaticMeshComponent> Govde;

	UPROPERTY(VisibleAnywhere, Category = "Kawa")
	TObjectPtr<UStaticMeshComponent> Bas;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> Tuslar;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> YurumeEylemi;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> BakmaEylemi;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ZiplamaEylemi;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> KosmaEylemi;

	void TuslariHazirla();
	void Yuru(const FInputActionValue& Deger);
	void Bak(const FInputActionValue& Deger);
	void KosmayaBasla();
	void KosmayiBirak();
};
