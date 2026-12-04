// Copyright Nova City Project. All Rights Reserved.

#include "NovaGameMode.h"

#include "NovaCharacter.h"

ANovaGameMode::ANovaGameMode()
{
	DefaultPawnClass = ANovaCharacter::StaticClass();
}
