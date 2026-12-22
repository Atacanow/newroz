#include "KurmanciAdlar.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

const TArray<FKurmanciAd>& UKurmanciAdKutuphanesi::TumAdlar()
{
	static TArray<FKurmanciAd> Liste;
	static bool bOkundu = false;

	if (!bOkundu)
	{
		bOkundu = true;
		FString Metin;
		const FString DosyaYolu = FPaths::ProjectDir() / TEXT("Veri/isimler.json");
		if (FFileHelper::LoadFileToString(Metin, *DosyaYolu))
		{
			TSharedPtr<FJsonObject> Kok;
			if (FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Metin), Kok) && Kok.IsValid())
			{
				const TArray<TSharedPtr<FJsonValue>>* Dizi = nullptr;
				if (Kok->TryGetArrayField(TEXT("adlar"), Dizi) && Dizi)
				{
					for (const TSharedPtr<FJsonValue>& Deger : *Dizi)
					{
						const TSharedPtr<FJsonObject> O = Deger->AsObject();
						if (!O.IsValid()) continue;

						FKurmanciAd Kayit;
						O->TryGetStringField(TEXT("ad"), Kayit.Ad);
						O->TryGetStringField(TEXT("cinsiyet"), Kayit.Cinsiyet);
						O->TryGetStringField(TEXT("anlam"), Kayit.Anlam);
						if (!Kayit.Ad.IsEmpty())
						{
							Liste.Add(MoveTemp(Kayit));
						}
					}
				}
			}
		}

		if (Liste.IsEmpty())
		{
			Liste.Add({ TEXT("Rojîn"), TEXT("kadin"), TEXT("Güneşli, güneş gibi aydınlık") });
			Liste.Add({ TEXT("Azad"), TEXT("erkek"), TEXT("Özgür") });
		}
	}

	return Liste;
}

TArray<FKurmanciAd> UKurmanciAdKutuphanesi::AdlariGetir(EAdCinsiyet Cinsiyet)
{
	const TArray<FKurmanciAd>& Hepsi = TumAdlar();
	if (Cinsiyet == EAdCinsiyet::Tumu)
	{
		return Hepsi;
	}

	const FString Hedef = (Cinsiyet == EAdCinsiyet::Kadin) ? TEXT("kadin") : TEXT("erkek");
	TArray<FKurmanciAd> Sonuc;
	for (const FKurmanciAd& Kayit : Hepsi)
	{
		if (Kayit.Cinsiyet == Hedef)
		{
			Sonuc.Add(Kayit);
		}
	}
	return Sonuc;
}

FKurmanciAd UKurmanciAdKutuphanesi::RastgeleAdOner(EAdCinsiyet Cinsiyet, const FString& HaricAd)
{
	const TArray<FKurmanciAd> Liste = AdlariGetir(Cinsiyet);
	if (Liste.IsEmpty())
	{
		return { TEXT("Kawa"), TEXT("erkek"), TEXT("Demirci; zulme karşı Newroz ateşini yakan kahraman") };
	}

	if (Liste.Num() == 1)
	{
		return Liste[0];
	}

	for (int32 Deneme = 0; Deneme < 8; ++Deneme)
	{
		const FKurmanciAd& Secilen = Liste[FMath::RandRange(0, Liste.Num() - 1)];
		if (HaricAd.IsEmpty() || Secilen.Ad != HaricAd)
		{
			return Secilen;
		}
	}

	return Liste[FMath::RandRange(0, Liste.Num() - 1)];
}

bool UKurmanciAdKutuphanesi::AdBul(const FString& ArananAd, FKurmanciAd& BulunanAd)
{
	const FString Temiz = ArananAd.TrimStartAndEnd();
	if (Temiz.IsEmpty())
	{
		return false;
	}

	for (const FKurmanciAd& Kayit : TumAdlar())
	{
		if (Kayit.Ad.Equals(Temiz, ESearchCase::IgnoreCase))
		{
			BulunanAd = Kayit;
			return true;
		}
	}
	return false;
}
