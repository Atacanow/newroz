#include "NewrozOyuncuKontrol.h"

#include "AnaMenu.h"
#include "HAL/IConsoleManager.h"
#include "KawaCharacter.h"
#include "NewrozAyarlar.h"

namespace
{
	TAutoConsoleVariable<int32> CVarAnaMenu(
		TEXT("newroz.AnaMenu"), 1,
		TEXT("1: oyun ana menüyle açılır. 0: menü atlanır, doğrudan oynanır (geliştirirken)."));
}

void ANewrozOyuncuKontrol::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController()) return;

	if (UNewrozAyarlar* Ayarlar = UNewrozAyarlar::Get())
	{
		Ayarlar->SesleriUygula(this, true);
	}

	if (CVarAnaMenu.GetValueOnGameThread() != 0)
	{
		MenuyuAc();
	}
	else
	{
		bOyunBasladi = true;
	}
}

void ANewrozOyuncuKontrol::SetupInputComponent()
{
	Super::SetupInputComponent();
	// Menü açıkken tuşları menü kendisi işler; bu bağlantılar yalnızca oyundayken çalışır.
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ANewrozOyuncuKontrol::MenuTusu);
	InputComponent->BindKey(EKeys::Gamepad_Special_Right, IE_Pressed, this, &ANewrozOyuncuKontrol::MenuTusu);
	// Android'in geri tuşu; telefonda ayrıca sol üstte Menü düğmesi var (NewrozHUD)
	InputComponent->BindKey(EKeys::Android_Back, IE_Pressed, this, &ANewrozOyuncuKontrol::MenuTusu);
}

void ANewrozOyuncuKontrol::MenuTusu()
{
	if (!MenuAcik())
	{
		MenuyuAc();
	}
}

bool ANewrozOyuncuKontrol::MenuAcik() const
{
	return Menu && Menu->IsInViewport();
}

void ANewrozOyuncuKontrol::MenuyuAc()
{
	if (MenuAcik()) return;
	if (!Menu)
	{
		Menu = CreateWidget<UAnaMenu>(this, UAnaMenu::StaticClass(), TEXT("AnaMenu"));
		Menu->Kapaninca = [this]() { MenuyuKapat(); };
		Menu->AyarDegisince = [this]() { AyarlariUygula(); };
	}
	Menu->AddToViewport(10);
	Menu->Ac(bOyunBasladi);

	// Oyun başladıysa dünya durur; ilk açılışta şehir arkada yaşamaya devam eder.
	if (bOyunBasladi)
	{
		SetPause(true);
	}
	// Telefondaki ekran joystickleri menünün üstünde kalmasın
	ActivateTouchInterface(nullptr);

	FInputModeUIOnly Mod;
	Mod.SetWidgetToFocus(Menu->TakeWidget());
	Mod.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mod);
	SetShowMouseCursor(true);
	FlushPressedKeys();
}

void ANewrozOyuncuKontrol::MenuyuKapat()
{
	if (!MenuAcik()) return;
	Menu->Kapat();
	Menu->RemoveFromParent();
	bOyunBasladi = true;

	SetPause(false);
	CreateTouchInterface();
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
	FlushPressedKeys();
}

void ANewrozOyuncuKontrol::AyarlariUygula()
{
	if (const UNewrozAyarlar* Ayarlar = UNewrozAyarlar::Get())
	{
		Ayarlar->SesleriUygula(this);
	}
	// Tuş eşlemesi yalnız bir tuş ataması değişince yeniden kurulur (kaydırıcı her adımda buraya gelir)
	const UNewrozAyarlar* Ayarlar = UNewrozAyarlar::Get();
	if (Ayarlar && Ayarlar->Tuslar == UygulananTuslar) return;
	if (AKawaCharacter* Kawa = Cast<AKawaCharacter>(GetPawn()))
	{
		Kawa->TuslariYenile();
		if (Ayarlar) UygulananTuslar = Ayarlar->Tuslar;
	}
}
