#include "EsekliSatici.h"

#include "AIController.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HayvanGovdesi.h"
#include "KawaCharacter.h"
#include "KurmanciAdlar.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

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
	constexpr double AyakArasi = 74.0;
	constexpr double EsekAdimBoyu = 54.0;
	constexpr double YerdePay = 0.64;
	constexpr int32 IpBogumu = 10;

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
	EsekGovdesi->SetBoxExtent(FVector(80, 52, 65));
	EsekGovdesi->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	EsekGovdesi->SetCollisionObjectType(ECC_WorldDynamic);
	EsekGovdesi->SetCollisionResponseToAllChannels(ECR_Ignore);
	EsekGovdesi->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	EsekGovdesi->SetCanEverAffectNavigation(false);
	EsekGovdesi->CanCharacterStepUpOn = ECB_No;

	Esek = CreateDefaultSubobject<UHayvanGovdesi>(TEXT("Esek"));
	Esek->SetupAttachment(RootComponent);
	Esek->SetUsingAbsoluteLocation(true);
	Esek->SetUsingAbsoluteRotation(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Silindir(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	for (int32 I = 0; I < IpBogumu; ++I)
	{
		UStaticMeshComponent* Bogum = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Ip%d"), I));
		Bogum->SetupAttachment(RootComponent);
		Bogum->SetStaticMesh(Silindir.Object);
		Bogum->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Bogum->SetCanEverAffectNavigation(false);
		Ip.Add(Bogum);
	}
}

void AEsekliSatici::BeginPlay()
{
	Super::BeginPlay();
	Ad = UKurmanciAdKutuphanesi::RastgeleAdOner(EAdCinsiyet::Erkek).Ad;

	if (!Esek->Kur(EHayvanTuru::Esek))
	{
		UE_LOG(LogTemp, Warning, TEXT("Eşeğin modeli yüklenemedi; satıcı yalnız dolaşacak"));
		Esek->SetVisibility(false);
		for (UStaticMeshComponent* Bogum : Ip) Bogum->SetVisibility(false);
		EsekGovdesi->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	UMaterialInterface* IpMalzemesi = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Hayvanlar/Esek/esek/Materials/Ip.Ip"));
	for (UStaticMeshComponent* Bogum : Ip) Bogum->SetMaterial(0, IpMalzemesi);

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
	EsekGovdesi->SetWorldLocationAndRotation(Yer.TransformPosition(FVector(22, 0, 72)), Yer.GetRotation());
	EsegiDurusla();
	IpiGer();
}

FTransform AEsekliSatici::EsekYeri() const
{
	return FTransform(FRotationMatrix::MakeFromXZ(EsekOn - EsekArka, FVector::UpVector).ToQuat(), (EsekOn + EsekArka) / 2);
}

void AEsekliSatici::EsegiDurusla()
{
	const double Yuruyus = FMath::Clamp(EsekHizi / 60.0, 0.0, 1.0);
	const double Sallanti = FMath::Sin(AdimEvresi * UE_DOUBLE_TWO_PI * 2) * Yuruyus;
	FHayvanDurusu D;
	D.Kalca = FVector(-26.5, 0, 84.2 + 0.9 * Sallanti);
	D.Omuz = FVector(49, 0, 74.4 - 0.9 * Sallanti);
	// Yürüyüşte ayaklar sırayla basar: sol arka, sol ön, sağ arka, sağ ön
	const double Evreler[] = { 0.25, 0.75, 0.0, 0.5 };
	for (int32 I = 0; I < 4; ++I)
	{
		const FVector Duran(I < 2 ? AyakArasi / 2 + 5 * Yuruyus : -AyakArasi / 2, I % 2 == 0 ? -10 : 10, 0);
		D.Ayak[I] = FMath::Lerp(Duran, FHayvanDurusu::Adim(Duran, 1.0 - Evreler[I] + AdimEvresi, EsekAdimBoyu, 11, YerdePay), Yuruyus);
	}
	// Dururken ara sıra başını eğer
	const double Dalgin = (1 - Yuruyus) * FMath::SmoothStep(0.2, 0.7, FMath::Sin(Zaman * 0.45));
	D.Bas = FMath::Lerp(FVector(82.5, 0, 126.5 + 2.2 * Sallanti), FVector(94, 0, 107), Dalgin);
	D.BasEgim = FMath::Lerp(1.5 * Sallanti, -9.0, Dalgin);
	D.BasYana = (1 - Yuruyus) * 14 * FMath::Sin(Zaman * 0.7);
	D.KuyrukKalkik = -78;
	D.KuyrukYana = 60 * FMath::Sin(Zaman * 2.1) * FMath::Max(0.0, FMath::Sin(Zaman * 0.6));
	D.Kulak = 22 * FMath::Max(0.0, FMath::Sin(Zaman * 1.3) - 0.6) / 0.4;
	Esek->SetWorldTransform(EsekYeri());
	Esek->Durusla(D);
}

void AEsekliSatici::IpiGer()
{
	const FName El(TEXT("hand_r"));
	const FVector Elde = GetMesh()->DoesSocketExist(El) ? GetMesh()->GetSocketLocation(El) : GetActorLocation() - GetActorForwardVector() * 15;
	const FVector Halka = EsekYeri().TransformPosition(Esek->YularYeri());
	const double Sarkma = FMath::Clamp(170 - FVector::Dist(Halka, Elde), 6.0, 34.0);
	FVector Once = Halka;
	for (int32 I = 0; I < Ip.Num(); ++I)
	{
		const double Oran = static_cast<double>(I + 1) / Ip.Num();
		const FVector Simdi = FMath::Lerp(Halka, Elde, Oran) - FVector(0, 0, Sarkma * 4 * Oran * (1 - Oran));
		const FVector Fark = Simdi - Once;
		// Motorun silindiri 100 cm; uçlar az biner ki boğum araları açılmasın
		Ip[I]->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(Fark).ToQuat(), (Once + Simdi) / 2, FVector(1.5, 1.5, Fark.Size() + 0.4) / 100.0));
		Once = Simdi;
	}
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
