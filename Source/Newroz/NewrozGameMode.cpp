#include "NewrozGameMode.h"
#include "KawaCharacter.h"
#include "NewrozHUD.h"

ANewrozGameMode::ANewrozGameMode()
{
	DefaultPawnClass = AKawaCharacter::StaticClass();
	HUDClass = ANewrozHUD::StaticClass();
}
