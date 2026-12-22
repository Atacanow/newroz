#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Etkilesimli.generated.h"

class AKawaCharacter;

UINTERFACE(MinimalAPI)
class UEtkilesimli : public UInterface
{
	GENERATED_BODY()
};

/**
 * Kawa'nın E tuşuyla (oyun kolunda Y/△) etkileşebildiği her şey: konuşan halk, kapılar, kuyu, Newroz ateşi...
 * Kawa en yakındaki etkileşimli şeyi bulur, ekranda "E: <yazı>" görünür.
 */
class NEWROZ_API IEtkilesimli
{
	GENERATED_BODY()

public:
	/** Ekranda gösterilecek eylem, ör. "Rojîn ile konuş". */
	virtual FText EtkilesimYazisi() const = 0;

	/** E'ye basılınca çalışır. */
	virtual void Etkiles(AKawaCharacter* Kawa) = 0;

	/** Şu an etkileşilebilir mi? Kapalıysa Kawa onu görmezden gelir. */
	virtual bool EtkilesimeAcik() const { return true; }

	/** Kawa'nın uzaklığı ölçtüğü nokta; varsayılan olarak aktörün yeri. Geniş alanlar (ör. görev hedefi)
	 *  Kawa'ya en yakın noktalarını verebilir. */
	virtual FVector EtkilesimYeri(const FVector& Kimden) const;
};
