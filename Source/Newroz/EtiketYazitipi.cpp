#include "EtiketYazitipi.h"

#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "Engine/TextRenderActor.h"

namespace
{
	const TCHAR* EtiketYazisi = TEXT("/Game/Arayuz/Yazitipleri/Font_NotoSans_Etiket.Font_NotoSans_Etiket");
}

bool UEtiketYazitipi::DoesSupportWorldType(const EWorldType::Type Tur) const
{
	return Tur == EWorldType::Game || Tur == EWorldType::PIE;
}

void UEtiketYazitipi::OnWorldBeginPlay(UWorld& Dunya)
{
	Super::OnWorldBeginPlay(Dunya);

	UFont* Yazitipi = LoadObject<UFont>(nullptr, EtiketYazisi);
	if (!Yazitipi) return;

	for (TActorIterator<ATextRenderActor> It(&Dunya); It; ++It)
	{
		UTextRenderComponent* Yazi = It->GetTextRender();
		// Boş ya da motorun kendi yazı tipi (/Engine/...) ise değiştir
		if (Yazi && (!Yazi->Font || Yazi->Font->GetPathName().StartsWith(TEXT("/Engine/"))))
		{
			Yazi->SetFont(Yazitipi);
		}
	}
}
