#include "EsekliSatici.h"

#include "AIController.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "KawaCharacter.h"
#include "KurmanciAdlar.h"

namespace
{
	/** Satıcının Kawa'ya söyledikleri: Kurmancî ve Türkçesi. Kurmancî metinler gözden geçirilmeli (#96). */
	const TCHAR* Sozler[] = {
		TEXT("Gûz û mewîj! Were, hosta Kawa! (Ceviz ve kuru üzüm! Gel, Kawa usta!)"),
		TEXT("Kerê min westiyaye, em hinekî bisekinin. (Eşeğim yoruldu, biraz duralım.)"),
		TEXT("Bazar îro xweş e. (Çarşı bugün güzel.)"),
		TEXT("Gûzên çiyê ne, ji bo Newrozê. (Dağ cevizi, Newroz için.)"),
	};

	constexpr double IzAraligi = 20.0;
	/** Eşeğin ön ve arka ayakları ize göre satıcının bu kadar gerisinde (cm). */
	constexpr double OnUzaklik = 175.0;
	constexpr double AyakArasi = 84.0;
	constexpr double EsekAdimBoyu = 74.0;
	constexpr double YerdePay = 0.64;

	/** Karakterleri saymadan zemini bulur. */
	double ZeminZ(const UWorld& Dunya, const FVector& Yer)
	{
		FHitResult Vurus;
		return Dunya.LineTraceSingleByObjectType(Vurus, Yer + FVector(0, 0, 90), Yer - FVector(0, 0, 200), FCollisionObjectQueryParams(ECC_WorldStatic))
			? Vurus.ImpactPoint.Z : Yer.Z;
	}
}

AEsekliSatici::AEsekliSatici()
{
	// Halk erkeğinin modelinde eller yok; yuları tutacak el bu kıyafette var
	Kit = TEXT("/Game/Karakterler/HalkRanger/halk_ranger");
	YurumeHizi = 105.f;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();
	GetCharacterMovement()->RotationRate = FRotator(0.f, 160.f, 0.f);

	EsekGovdesi = CreateDefaultSubobject<UBoxComponent>(TEXT("EsekGovdesi"));
	EsekGovdesi->SetupAttachment(RootComponent);
	EsekGovdesi->SetUsingAbsoluteLocation(true);
	EsekGovdesi->SetUsingAbsoluteRotation(true);
	EsekGovdesi->SetBoxExtent(FVector(72, 45, 65));
	EsekGovdesi->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	EsekGovdesi->SetCollisionObjectType(ECC_WorldDynamic);
	EsekGovdesi->SetCollisionResponseToAllChannels(ECR_Ignore);
	EsekGovdesi->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	EsekGovdesi->SetCanEverAffectNavigation(false);
	EsekGovdesi->CanCharacterStepUpOn = ECB_No;
}

void AEsekliSatici::BeginPlay()
{
	Super::BeginPlay();
	Ad = UKurmanciAdKutuphanesi::RastgeleAdOner(EAdCinsiyet::Erkek).Ad;

	// Eşek satıcının tam arkasında dursun diye geçmediği yolu izde geçmiş gibi gösterir
	const FVector Ayak = GetActorLocation() - FVector(0, 0, GetSimpleCollisionHalfHeight());
	const FVector Geri = -GetActorForwardVector().GetSafeNormal2D();
	for (double Uzaklik = 400; Uzaklik >= 0; Uzaklik -= IzAraligi) Iz.Add(Ayak + Geri * Uzaklik);
	EsekOn = IzdeGeri(OnUzaklik);
	EsekArka = IzdeGeri(OnUzaklik + AyakArasi);
	EsegiYurut(0.f);
	DurumaGec(EDurum::Yuru, FMath::FRandRange(10.f, 20.f));
}

void AEsekliSatici::DurumaGec(EDurum Yeni, float Sure)
{
	Durum = Yeni;
	DurumSure = Sure;
	Dongu(Yeni == EDurum::Yuru ? TEXT("") : TEXT("Idle_Talking_Loop"));
}

void AEsekliSatici::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Zaman += DeltaSeconds;
	DurumSure -= DeltaSeconds;
	switch (Durum)
	{
	case EDurum::Yuru:
		Yuru(DeltaSeconds);
		if (DurumSure <= 0.f) DurumaGec(EDurum::Sat, FMath::FRandRange(6.f, 11.f));
		break;
	case EDurum::Konus:
		if (const AActor* Kisi = Muhatap.Get())
		{
			const FRotator Donus = (Kisi->GetActorLocation() - GetActorLocation()).GetSafeNormal2D().Rotation();
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), Donus, DeltaSeconds, 6.f));
		}
		[[fallthrough]];
	case EDurum::Sat:
		if (DurumSure <= 0.f) DurumaGec(EDurum::Yuru, FMath::FRandRange(16.f, 28.f));
		break;
	}
	EsegiYurut(DeltaSeconds);
}

bool AEsekliSatici::OnuAcik(const FVector& Yon) const
{
	FCollisionQueryParams Ayar;
	Ayar.AddIgnoredActor(this);
	FCollisionObjectQueryParams Turler(ECC_WorldStatic);
	Turler.AddObjectTypesToQuery(ECC_WorldDynamic);
	Turler.AddObjectTypesToQuery(ECC_Pawn);
	FHitResult Vurus;
	// Gövde kalınlığında, dizden yukarı: eşik ve kaldırım engel sayılmaz
	return !GetWorld()->SweepSingleByObjectType(Vurus, GetActorLocation() + FVector(0, 0, 10), GetActorLocation() + FVector(0, 0, 10) + Yon * 190.0,
		FQuat::Identity, Turler, FCollisionShape::MakeCapsule(42.f, 55.f), Ayar);
}

void AEsekliSatici::Yuru(float DeltaSeconds)
{
	if (Yol.Num() < 2) return;
	// Eşek geride kaldıysa (önünü biri kesmiştir) bekle
	if (FVector::Dist2D(GetActorLocation(), EsekOn) > OnUzaklik + 130.0) return;

	const FVector2D Fark = Yol[Hedef % Yol.Num()] - FVector2D(GetActorLocation());
	if (Fark.Size() < 90.0)
	{
		Hedef = (Hedef + 1) % Yol.Num();
		return;
	}
	const FVector Dogru(Fark.GetSafeNormal(), 0);
	SapmaSure -= DeltaSeconds;
	if (SapmaSure <= 0.f)
	{
		// Önü kapalıysa en az sapmayla geçebileceği yanı seç, bir süre ondan şaşma
		Sapma = 0;
		SapmaSure = 0.25f;
		if (!OnuAcik(Dogru))
		{
			for (const double Aci : { 30.0, -30.0, 60.0, -60.0, 90.0, -90.0, 130.0, -130.0 })
			{
				if (OnuAcik(Dogru.RotateAngleAxis(Aci, FVector::UpVector)))
				{
					Sapma = Aci;
					SapmaSure = 1.2f;
					break;
				}
			}
		}
	}
	AddMovementInput(Dogru.RotateAngleAxis(Sapma, FVector::UpVector));

	// Yine de ilerleyemiyorsa bu noktayı bırakıp sonrakine yönel
	TakilmaSure = GetVelocity().Size2D() < 25.f ? TakilmaSure + DeltaSeconds : 0.f;
	if (TakilmaSure > 5.f)
	{
		TakilmaSure = 0.f;
		Hedef = (Hedef + 1) % Yol.Num();
	}
}

FVector AEsekliSatici::IzdeGeri(double Uzaklik) const
{
	FVector Once = GetActorLocation() - FVector(0, 0, GetSimpleCollisionHalfHeight());
	for (int32 I = Iz.Num() - 1; I >= 0; --I)
	{
		const double Parca = FVector::Dist2D(Once, Iz[I]);
		if (Parca >= Uzaklik && Parca > UE_KINDA_SMALL_NUMBER) return FMath::Lerp(Once, Iz[I], Uzaklik / Parca);
		Uzaklik -= Parca;
		Once = Iz[I];
	}
	return Once;
}

void AEsekliSatici::EsegiYurut(float DeltaSeconds)
{
	const FVector Ayak = GetActorLocation() - FVector(0, 0, GetSimpleCollisionHalfHeight());
	if (Iz.IsEmpty() || FVector::Dist2D(Iz.Last(), Ayak) > IzAraligi)
	{
		Iz.Add(Ayak);
		if (Iz.Num() > 60) Iz.RemoveAt(0);
	}

	// Ön ayaklar izi izler, arka ayaklar öndekilerin peşinden sürüklenir: dönüşte gövde savrulmaz
	FVector Hedefi = IzdeGeri(OnUzaklik);
	FVector2D Fark(Hedefi - EsekOn);
	double Ilerleme = FMath::Min(Fark.Size(), 170.0 * DeltaSeconds);
	if (Ilerleme > UE_KINDA_SMALL_NUMBER)
	{
		// Önünde biri duruyorsa itmez, bekler
		const FVector Ileri(Fark.GetSafeNormal(), 0);
		FCollisionQueryParams Ayar;
		Ayar.AddIgnoredActor(this);
		if (GetWorld()->OverlapAnyTestByObjectType(EsekOn + Ileri * 45.0 + FVector(0, 0, 80), FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(38.f), Ayar))
		{
			Ilerleme = 0;
		}
		EsekOn += Ileri * Ilerleme;
	}
	else
	{
		Ilerleme = 0;
	}
	EsekHizi = DeltaSeconds > 0.f ? FMath::FInterpTo(EsekHizi, Ilerleme / DeltaSeconds, DeltaSeconds, 6.0) : 0.0;
	AdimEvresi = FMath::Frac(AdimEvresi + Ilerleme * YerdePay / EsekAdimBoyu);
	const FVector2D Geri = FVector2D(EsekArka - EsekOn).GetSafeNormal();
	EsekArka = FVector(FVector2D(EsekOn) + Geri * AyakArasi, EsekArka.Z);

	const auto Oturt = [&](FVector& Nokta)
	{
		const double Z = ZeminZ(*GetWorld(), Nokta);
		Nokta.Z = DeltaSeconds > 0.f ? FMath::FInterpTo(Nokta.Z, Z, DeltaSeconds, 10.0) : Z;
	};
	Oturt(EsekOn);
	Oturt(EsekArka);
	const FTransform Yer = EsekYeri();
	EsekGovdesi->SetWorldLocationAndRotation(Yer.TransformPosition(FVector(4, 0, 72)), Yer.GetRotation());
}

FTransform AEsekliSatici::EsekYeri() const
{
	return FTransform(FRotationMatrix::MakeFromXZ(EsekOn - EsekArka, FVector::UpVector).ToQuat(), (EsekOn + EsekArka) / 2);
}

void AEsekliSatici::EsekParcalari(TArray<FHayvanParcasi>& Liste) const
{
	const double Yuruyus = FMath::Clamp(EsekHizi / 60.0, 0.0, 1.0);
	const double Sallanti = FMath::Sin(AdimEvresi * UE_DOUBLE_TWO_PI * 2);
	FHayvanDurusu D;
	D.Kalca = FVector(-42, 0, 92 + 1.4 * Sallanti * Yuruyus);
	D.Omuz = FVector(40, 0, 91 - 1.4 * Sallanti * Yuruyus);
	// Yürüyüşte ayaklar sırayla basar: sol arka, sol ön, sağ arka, sağ ön
	const double Evreler[] = { 0.25, 0.75, 0.0, 0.5 };
	for (int32 I = 0; I < 4; ++I)
	{
		const FVector Duran(I < 2 ? 42 : -42, I % 2 == 0 ? -11 : 11, 0);
		D.Ayak[I] = FMath::Lerp(Duran, HayvanSekilleri::Adim(Duran, 1.0 - Evreler[I] + AdimEvresi, EsekAdimBoyu, 13, YerdePay), Yuruyus);
	}
	// Dururken ara sıra başını eğer
	const double Dalgin = (1 - Yuruyus) * FMath::SmoothStep(0.2, 0.7, FMath::Sin(Zaman * 0.45));
	D.Bas = FMath::Lerp(FVector(88, 0, 133 + 2.5 * Sallanti * Yuruyus), FVector(98, 0, 98), Dalgin);
	D.BasEgim = FMath::Lerp(-38.0, -58.0, Dalgin);
	D.BasYana = (1 - Yuruyus) * 14 * FMath::Sin(Zaman * 0.7);
	D.KuyrukYana = 22 * FMath::Sin(Zaman * 2.1) * FMath::Max(0.0, FMath::Sin(Zaman * 0.6));
	D.Kulak = 16 * FMath::Max(0.0, FMath::Sin(Zaman * 1.3) - 0.6) / 0.4;
	D.Goz = FMath::Frac(Zaman * 0.23) < 0.03 ? 0.0 : 1.0;
	HayvanSekilleri::Esek(D, Liste);

	// Yular satıcının elinden eşeğin çenesine
	const FName El(TEXT("hand_r"));
	const FVector Elde = GetMesh()->DoesSocketExist(El) ? GetMesh()->GetSocketLocation(El) : GetActorLocation() - GetActorForwardVector() * 15;
	const FVector Cene = D.Bas + FRotator(D.BasEgim, D.BasYana, 0).RotateVector(FVector(20, 0, -9));
	const FVector ElYerel = EsekYeri().InverseTransformPosition(Elde);
	HayvanSekilleri::Ip(Cene, ElYerel, FMath::Clamp(170 - FVector::Dist(Cene, ElYerel), 6.0, 34.0), Liste);
}

FText AEsekliSatici::EtkilesimYazisi() const
{
	return FText::FromString(FString::Printf(TEXT("%s ile konuş"), *Ad));
}

void AEsekliSatici::Etkiles(AKawaCharacter* Kawa)
{
	GetCharacterMovement()->StopMovementImmediately();
	Muhatap = Kawa;
	DurumaGec(EDurum::Konus, 5.f);
	if (Kawa)
	{
		Kawa->Soyle(FText::FromString(Ad), FText::FromString(Sozler[FMath::RandRange(0, UE_ARRAY_COUNT(Sozler) - 1)]), 5.f);
	}
}
