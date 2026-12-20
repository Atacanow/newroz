#include "NewrozGameMode.h"
#include "KawaCharacter.h"

ANewrozGameMode::ANewrozGameMode()
{
	DefaultPawnClass = AKawaCharacter::StaticClass();
}
