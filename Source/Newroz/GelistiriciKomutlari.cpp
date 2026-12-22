// Oyunu denerken konsoldan (~) kullanılan kısayollar. Yayın sürümünde yoklar.
//   newroz.AteseGit [n]    Kawa'yı en yakın (ya da yakından uzağa n'inci) Newroz ateşinin önüne götürür
//   newroz.Etkiles [sn]    E'ye basmış gibi yapar
//   newroz.Foto [sn]       ekran görüntüsü alır (Saved/Screenshots)
//   newroz.SuraGit [n] [sn] Kawa'yı n'inci sur merdiveninin dibine götürür (0: Keçi Burcu);
//                          merdivenlerden sonraki sıralar kapı kemerlerinin önündeki sur üstü
#if !UE_BUILD_SHIPPING

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "KawaCharacter.h"
#include "NewrozAtesi.h"
#include "SurYolu.h"
#include "TimerManager.h"

namespace
{
	AKawaCharacter* Kawa(UWorld* Dunya)
	{
		const APlayerController* Oyuncu = Dunya ? Dunya->GetFirstPlayerController() : nullptr;
		return Oyuncu ? Cast<AKawaCharacter>(Oyuncu->GetPawn()) : nullptr;
	}

	void Sonra(const TArray<FString>& Arg, UWorld* Dunya, TFunction<void()> Is)
	{
		FTimerHandle Sayac;
		Dunya->GetTimerManager().SetTimer(Sayac, FTimerDelegate::CreateLambda(MoveTemp(Is)), FMath::Max(0.05f, Arg.Num() ? FCString::Atof(*Arg[0]) : 0.f), false);
	}

	FAutoConsoleCommandWithWorldAndArgs KomutSur(TEXT("newroz.SuraGit"), TEXT("Kawa'yı n'inci sur merdiveninin dibine götürür (kaç saniye sonra)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Arg, UWorld* Dunya)
		{
			const int32 Sira = Arg.Num() ? FCString::Atoi(*Arg[0]) : 0;
			TWeakObjectPtr<UWorld> W = Dunya;
			Sonra(Arg.Num() > 1 ? TArray<FString>{ Arg[1] } : TArray<FString>(), Dunya, [W, Sira]()
			{
				AKawaCharacter* K = Kawa(W.Get());
				TActorIterator<ASurYolu> It(W.Get());
				if (!K || !It) return;
				TArray<FTransform> Yerler = It->MerdivenBaslari;
				Yerler.Append(It->KapiUstleri);
				if (Yerler.IsEmpty()) return;
				const FTransform& Yer = Yerler[FMath::Abs(Sira) % Yerler.Num()];
				K->TeleportTo(Yer.GetLocation(), Yer.Rotator());
				if (AController* C = K->GetController()) C->SetControlRotation(Yer.Rotator() + FRotator(-10.f, 0.f, 0.f));
			});
		}));

	FAutoConsoleCommandWithWorldAndArgs KomutGit(TEXT("newroz.AteseGit"), TEXT("Kawa'yı en yakın Newroz ateşinin önüne götürür"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Arg, UWorld* Dunya)
	{
		AKawaCharacter* K = Kawa(Dunya);
		if (!K) return;
		TArray<ANewrozAtesi*> Atesler;
		for (TActorIterator<ANewrozAtesi> It(Dunya); It; ++It) Atesler.Add(*It);
		if (Atesler.IsEmpty()) return;
		Atesler.Sort([K](const ANewrozAtesi& A, const ANewrozAtesi& B) { return A.GetDistanceTo(K) < B.GetDistanceTo(K); });
		const ANewrozAtesi* Ates = Atesler[FMath::Clamp(Arg.Num() ? FCString::Atoi(*Arg[0]) - 1 : 0, 0, Atesler.Num() - 1)];
		const FVector Yon = (K->GetActorLocation() - Ates->GetActorLocation()).GetSafeNormal2D();
		K->SetActorLocation(Ates->GetActorLocation() + Yon * 170.f * Ates->Boyut + FVector(0.f, 0.f, 100.f));
		K->SetActorRotation((-Yon).Rotation());
		if (K->GetController()) K->GetController()->SetControlRotation((-Yon).Rotation());
	}));

	FAutoConsoleCommandWithWorldAndArgs KomutEtkiles(TEXT("newroz.Etkiles"), TEXT("E'ye basmış gibi yapar (kaç saniye sonra)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Arg, UWorld* Dunya)
	{
		TWeakObjectPtr<UWorld> W = Dunya;
		Sonra(Arg, Dunya, [W]() { if (AKawaCharacter* K = Kawa(W.Get())) K->Etkiles(); });
	}));

	FAutoConsoleCommandWithWorldAndArgs KomutFoto(TEXT("newroz.Foto"), TEXT("Ekran görüntüsü alır (kaç saniye sonra)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Arg, UWorld* Dunya)
	{
		TWeakObjectPtr<UWorld> W = Dunya;
		Sonra(Arg, Dunya, [W]() { if (W.IsValid() && W->GetFirstPlayerController()) W->GetFirstPlayerController()->ConsoleCommand(TEXT("HighResShot 1600x900")); });
	}));
}

#endif
