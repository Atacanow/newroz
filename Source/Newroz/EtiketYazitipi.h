#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EtiketYazitipi.generated.h"

/**
 * Haritadaki yer etiketlerine (TextRenderActor) Türkçe ve Kurmancî harfleri olan yazı tipini verir.
 * Motorun varsayılan yazı tipinde ş, ı, ğ, ê, î, û yok; bu harfler etiketlerde boş görünüyordu (#99).
 * Harita her açılışta düzeltildiği için haritanın kendisini değiştirmek gerekmiyor
 * (Araclar/yazitipi_kur.py aynısını haritaya kalıcı olarak da yazabilir).
 * Yalnızca motorun varsayılan yazı tipini kullanan etiketlere dokunur; özellikle seçilmiş yazı tipleri kalır.
 */
UCLASS()
class NEWROZ_API UEtiketYazitipi : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& Dunya) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type Tur) const override;
};
