#pragma once

#include "CoreMinimal.h"
#include "Etkilesimli.h"
#include "GameFramework/Actor.h"
#include "GorevSatiri.h"
#include "GorevHedefi.generated.h"

class ANewrozAtesi;
class UCapsuleComponent;

/**
 * Sıradaki görevin hedef yerindeki tetik. Görev yöneticisi oyun başlarken ve her görev bitince
 * koyar; haritaya elle konmaz. Kawa alana girince (ateş görevinde ateş de yanınca) görevi bitirir.
 *
 * Ateş görevinde ateş Kawa'nın uzanamayacağı yükseklikteyse (Keçi Burcu'nun tepesi; burca çıkan
 * merdiven henüz yok) alanın içinden E ile yakılabilir.
 */
UCLASS(NotPlaceable)
class NEWROZ_API AGorevHedefi : public AActor, public IEtkilesimli
{
	GENERATED_BODY()

public:
	AGorevHedefi();

	virtual void Tick(float DeltaSeconds) override;

	void Kur(const FGorevSatiri& Gorev);

	bool KawaIcinde() const { return bKawaIcinde; }

	/** Yerin yarıçapı içindeki en yakın Newroz ateşi. */
	static ANewrozAtesi* AtesBul(UWorld* Dunya, const FVector& Orta, float Yaricap);

	// IEtkilesimli: yalnızca ulaşılamayan ateş için
	virtual FText EtkilesimYazisi() const override;
	virtual void Etkiles(AKawaCharacter* Kawa) override;
	virtual bool EtkilesimeAcik() const override;
	virtual FVector EtkilesimYeri(const FVector& Kimden) const override;

private:
	/** Dikey bir silindir: yükseklik önemsiz, burcun tepesi de alanın içinde kalır. */
	UPROPERTY(VisibleAnywhere, Category = "Gorev")
	TObjectPtr<UCapsuleComponent> Alan;

	EGorevKosulu Kosul = EGorevKosulu::Var;
	float Yaricap = 1000.f;
	bool bKawaIcinde = false;

	/** Alandaki Newroz ateşi (en yakını). */
	ANewrozAtesi* Ates() const;
	bool AtesYandi() const;
};
