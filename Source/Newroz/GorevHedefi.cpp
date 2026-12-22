#include "GorevHedefi.h"

#include "Components/CapsuleComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GorevYoneticisi.h"
#include "NewrozAtesi.h"

namespace
{
	/** Alanın yüksekliğinin yarısı (cm): yerdeki, burçtaki ve yamaçtaki hedefler için yeterli. */
	constexpr float YariYukseklik = 5000.f;
}

AGorevHedefi::AGorevHedefi()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;

	Alan = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Alan"));
	Alan->SetCollisionProfileName(UCollisionProfile::CustomCollisionProfileName);
	Alan->SetCollisionObjectType(ECC_WorldDynamic);
	Alan->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Alan->SetCollisionResponseToAllChannels(ECR_Ignore);
	Alan->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Alan->SetGenerateOverlapEvents(true);
	Alan->SetCanEverAffectNavigation(false);
	Alan->SetCapsuleSize(1000.f, YariYukseklik);
	Alan->SetHiddenInGame(true);
	RootComponent = Alan;
}

void AGorevHedefi::Kur(const FGorevSatiri& Gorev)
{
	Kosul = Gorev.Kosul;
	Yaricap = Gorev.Yaricap;
	Alan->SetCapsuleSize(Yaricap, FMath::Max(Yaricap, YariYukseklik));
	Alan->UpdateOverlaps();
}

ANewrozAtesi* AGorevHedefi::AtesBul(UWorld* Dunya, const FVector& Orta, float Yaricap)
{
	ANewrozAtesi* EnYakin = nullptr;
	float EnAz = Yaricap;
	for (TActorIterator<ANewrozAtesi> It(Dunya); It; ++It)
	{
		const float Uzaklik = FVector::Dist2D(It->GetActorLocation(), Orta);
		if (Uzaklik <= EnAz)
		{
			EnAz = Uzaklik;
			EnYakin = *It;
		}
	}
	return EnYakin;
}

ANewrozAtesi* AGorevHedefi::Ates() const
{
	return AtesBul(GetWorld(), GetActorLocation(), Yaricap);
}

bool AGorevHedefi::AtesYandi() const
{
	const ANewrozAtesi* A = Ates();
	return A && A->bYanik;
}

bool AGorevHedefi::EtkilesimeAcik() const
{
	if (Kosul != EGorevKosulu::AtesiYak || !bKawaIcinde) return false;
	const ANewrozAtesi* A = Ates();
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Kawa = PC ? PC->GetPawn() : nullptr;
	if (!A || A->bYanik || !Kawa) return false;
	// Ateş Kawa'nın ayaklarından 2,5 m'den yüksekteyse ona kendisi uzanamaz
	return A->GetActorLocation().Z - (Kawa->GetActorLocation().Z - Kawa->GetSimpleCollisionHalfHeight()) > 250.f;
}

FVector AGorevHedefi::EtkilesimYeri(const FVector& Kimden) const
{
	// Alanın neresinde olursa olsun ateş Kawa'nın 3 m ötesinde, ateş tarafındaymış gibi:
	// Kawa burca dönünce seçilir, yanındaki biriyle konuşmanın da önüne geçmez
	const ANewrozAtesi* A = Ates();
	const FVector Yon = A ? (A->GetActorLocation() - Kimden).GetSafeNormal2D() : FVector::ZeroVector;
	return Kimden + Yon * 290.f;
}

FText AGorevHedefi::EtkilesimYazisi() const
{
	return NSLOCTEXT("Gorev", "YuksektekiAtes", "Burcun tepesindeki Newroz ateşini yak");
}

void AGorevHedefi::Etkiles(AKawaCharacter* Kawa)
{
	if (ANewrozAtesi* A = Ates())
	{
		A->Etkiles(Kawa);
	}
}

void AGorevHedefi::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Kawa = PC ? PC->GetPawn() : nullptr;
	bKawaIcinde = Kawa && Alan->IsOverlappingActor(Kawa);
	if (!bKawaIcinde) return;

	if (Kosul == EGorevKosulu::AtesiYak && !AtesYandi()) return;

	if (UGorevYoneticisi* Gorevler = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGorevYoneticisi>() : nullptr)
	{
		// Bu aktör burada yok edilir ve sıradaki görevin hedefi konur
		Gorevler->Tamamla();
	}
}
