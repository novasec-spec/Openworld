// Copyright Nova City Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NovaGameMode.generated.h"

/**
 * Default game mode for Nova City.
 * Kept deliberately thin: gameplay rules live in subsystems and plugins, not here.
 * Designers create a Blueprint child (BP_NovaGameMode) to assign the dressed player Blueprint.
 */
UCLASS()
class NOVACITY_API ANovaGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ANovaGameMode();
};
