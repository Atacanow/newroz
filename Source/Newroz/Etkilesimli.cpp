#include "Etkilesimli.h"

#include "GameFramework/Actor.h"

FVector IEtkilesimli::EtkilesimYeri(const FVector& Kimden) const
{
	const AActor* Aktor = Cast<const AActor>(this);
	return Aktor ? Aktor->GetActorLocation() : Kimden;
}
