#include "KawaCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AKawaCharacter::AKawaCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(35.f, 90.f);

	// Kamera karakterle dönmez; karakter yürüdüğü yöne döner.
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Hareket = GetCharacterMovement();
	Hareket->bOrientRotationToMovement = true;
	Hareket->RotationRate = FRotator(0.f, 540.f, 0.f);
	Hareket->MaxWalkSpeed = YurumeHizi;
	Hareket->JumpZVelocity = 520.f;
	Hareket->AirControl = 0.35f;
	Hareket->BrakingDecelerationWalking = 2000.f;

	KameraKolu = CreateDefaultSubobject<USpringArmComponent>(TEXT("KameraKolu"));
	KameraKolu->SetupAttachment(RootComponent);
	KameraKolu->TargetArmLength = 420.f;
	KameraKolu->SocketOffset = FVector(0.f, 40.f, 60.f);
	KameraKolu->bUsePawnControlRotation = true;
	KameraKolu->bEnableCameraLag = true;
	KameraKolu->CameraLagSpeed = 12.f;

	Kamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Kamera"));
	Kamera->SetupAttachment(KameraKolu, USpringArmComponent::SocketName);
	Kamera->bUsePawnControlRotation = false;

	// Yer tutucu beden: motorun temel şekilleri (repoya kopyalanmaz, motordan okunur).
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Silindir(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Kure(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Malzeme(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	Govde = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Govde"));
	Govde->SetupAttachment(RootComponent);
	Govde->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Govde->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.45f));
	Govde->SetRelativeLocation(FVector(0.f, 0.f, -17.f));

	Bas = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bas"));
	Bas->SetupAttachment(RootComponent);
	Bas->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bas->SetRelativeScale3D(FVector(0.3f));
	Bas->SetRelativeLocation(FVector(0.f, 0.f, 72.f));

	if (Silindir.Succeeded()) Govde->SetStaticMesh(Silindir.Object);
	if (Kure.Succeeded()) Bas->SetStaticMesh(Kure.Object);
	if (Malzeme.Succeeded())
	{
		Govde->SetMaterial(0, Malzeme.Object);
		Bas->SetMaterial(0, Malzeme.Object);
	}
}

void AKawaCharacter::BeginPlay()
{
	Super::BeginPlay();

	GetCharacterMovement()->MaxWalkSpeed = YurumeHizi;

	if (const APlayerController* Oyuncu = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Girdi = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Oyuncu->GetLocalPlayer()))
		{
			TuslariHazirla();
			Girdi->AddMappingContext(Tuslar, 0);
		}
	}
}

void AKawaCharacter::TuslariHazirla()
{
	if (Tuslar) return;

	YurumeEylemi = NewObject<UInputAction>(this, TEXT("Yurume"));
	YurumeEylemi->ValueType = EInputActionValueType::Axis2D;
	BakmaEylemi = NewObject<UInputAction>(this, TEXT("Bakma"));
	BakmaEylemi->ValueType = EInputActionValueType::Axis2D;
	ZiplamaEylemi = NewObject<UInputAction>(this, TEXT("Ziplama"));
	ZiplamaEylemi->ValueType = EInputActionValueType::Boolean;
	KosmaEylemi = NewObject<UInputAction>(this, TEXT("Kosma"));
	KosmaEylemi->ValueType = EInputActionValueType::Boolean;

	Tuslar = NewObject<UInputMappingContext>(this, TEXT("KawaTuslari"));

	// Yürüme: X = sağ/sol, Y = ileri/geri. W ve S'nin tek eksenli değeri Y'ye çevrilir.
	auto Ekle = [this](const FKey& Tus, bool bYEkseni, bool bTers)
	{
		FEnhancedActionKeyMapping& Baglanti = Tuslar->MapKey(YurumeEylemi, Tus);
		if (bYEkseni)
		{
			Baglanti.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Tuslar));
		}
		if (bTers)
		{
			Baglanti.Modifiers.Add(NewObject<UInputModifierNegate>(Tuslar));
		}
	};
	Ekle(EKeys::W, true, false);
	Ekle(EKeys::Up, true, false);
	Ekle(EKeys::S, true, true);
	Ekle(EKeys::Down, true, true);
	Ekle(EKeys::D, false, false);
	Ekle(EKeys::Right, false, false);
	Ekle(EKeys::A, false, true);
	Ekle(EKeys::Left, false, true);

	Tuslar->MapKey(BakmaEylemi, EKeys::Mouse2D);
	Tuslar->MapKey(ZiplamaEylemi, EKeys::SpaceBar);
	Tuslar->MapKey(KosmaEylemi, EKeys::LeftShift);

	// Oyun kolu ve telefon: ekrandaki sanal joystickler oyun kolu çubukları gibi davranır
	// (Config/DefaultInput.ini → DefaultTouchInterface). Sol çubuk yürür, sağ çubuk bakar.
	FEnhancedActionKeyMapping& SolCubukY = Tuslar->MapKey(YurumeEylemi, EKeys::Gamepad_LeftY);
	SolCubukY.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Tuslar));
	Tuslar->MapKey(YurumeEylemi, EKeys::Gamepad_LeftX);
	UInputModifierScalar* BakisHizi = NewObject<UInputModifierScalar>(Tuslar);
	BakisHizi->Scalar = FVector(2.5, -2.5, 1.0);
	FEnhancedActionKeyMapping& SagCubukX = Tuslar->MapKey(BakmaEylemi, EKeys::Gamepad_RightX);
	SagCubukX.Modifiers.Add(BakisHizi);
	FEnhancedActionKeyMapping& SagCubukY = Tuslar->MapKey(BakmaEylemi, EKeys::Gamepad_RightY);
	SagCubukY.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Tuslar));
	SagCubukY.Modifiers.Add(BakisHizi);
	Tuslar->MapKey(ZiplamaEylemi, EKeys::Gamepad_FaceButton_Bottom);
	Tuslar->MapKey(KosmaEylemi, EKeys::Gamepad_LeftThumbstick);
}

void AKawaCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	TuslariHazirla();
	if (UEnhancedInputComponent* Girdi = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		Girdi->BindAction(YurumeEylemi, ETriggerEvent::Triggered, this, &AKawaCharacter::Yuru);
		Girdi->BindAction(BakmaEylemi, ETriggerEvent::Triggered, this, &AKawaCharacter::Bak);
		Girdi->BindAction(ZiplamaEylemi, ETriggerEvent::Started, this, &ACharacter::Jump);
		Girdi->BindAction(ZiplamaEylemi, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		Girdi->BindAction(KosmaEylemi, ETriggerEvent::Started, this, &AKawaCharacter::KosmayaBasla);
		Girdi->BindAction(KosmaEylemi, ETriggerEvent::Completed, this, &AKawaCharacter::KosmayiBirak);
	}
}

void AKawaCharacter::Yuru(const FInputActionValue& Deger)
{
	const FVector2D Yon = Deger.Get<FVector2D>();
	if (!Controller) return;

	const FRotator Bakis(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FRotationMatrix Matris(Bakis);
	AddMovementInput(Matris.GetUnitAxis(EAxis::X), Yon.Y);
	AddMovementInput(Matris.GetUnitAxis(EAxis::Y), Yon.X);
}

void AKawaCharacter::Bak(const FInputActionValue& Deger)
{
	const FVector2D Fare = Deger.Get<FVector2D>();
	AddControllerYawInput(Fare.X);
	AddControllerPitchInput(-Fare.Y);
}

void AKawaCharacter::KosmayaBasla()
{
	GetCharacterMovement()->MaxWalkSpeed = KosmaHizi;
}

void AKawaCharacter::KosmayiBirak()
{
	GetCharacterMovement()->MaxWalkSpeed = YurumeHizi;
}
