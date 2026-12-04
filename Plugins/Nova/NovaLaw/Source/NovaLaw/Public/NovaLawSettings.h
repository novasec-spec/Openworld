// Copyright Nova City Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "NovaWantedModel.h"
#include "NovaLawSettings.generated.h"

/** Project Settings > Nova City > Law. Stored in Config/DefaultGame.ini. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Law"))
class NOVALAW_API UNovaLawSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UNovaLawSettings();

	virtual FName GetCategoryName() const override { return TEXT("Nova City"); }

	UPROPERTY(Config, EditAnywhere, Category = "Wanted")
	FNovaWantedRules WantedRules;

	/** How often the wanted state is updated, in seconds. Not every frame. */
	UPROPERTY(Config, EditAnywhere, Category = "Wanted", meta = (ClampMin = "0.05", ClampMax = "2"))
	float UpdateInterval = 0.25f;
};
