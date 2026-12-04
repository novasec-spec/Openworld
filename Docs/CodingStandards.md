# Coding standards

These follow the [Epic C++ coding standard](https://dev.epicgames.com/documentation/en-us/unreal-engine/epic-cplusplus-coding-standard-for-unreal-engine), plus the project rules below.

## Naming
- Prefixes: `U` UObject, `A` Actor, `F` struct/plain class, `I` interface, `E` enum, `T` template, `b` for bools.
- Project types start with `Nova` (for example `ANovaCharacter`, `FNovaEventBus`).
- Asset prefixes: `SM_` static mesh, `SK_`/`SKM_` skeletal mesh, `T_` texture, `M_` material, `MI_` material
  instance, `BP_` Blueprint, `ABP_` Animation Blueprint, `DA_` data asset, `IA_` input action, `IMC_` mapping
  context, `NS_` Niagara system, `MS_` MetaSound, `L_` level, `PH_` placeholder (must be replaced before release).

## C++ rules
- The first line of every source file is `// Copyright Nova City Project. All Rights Reserved.` (checked by CI).
- `UPROPERTY` on every UObject pointer member that must keep its object alive. Use `TObjectPtr` for members and
  `TWeakObjectPtr` for non-owning references that can outlive their target.
- Never store a raw UObject pointer in a non-UPROPERTY container or lambda capture. Capture a weak pointer, or
  register with an owner (for example `FNovaEventBus::Listen` with an owner).
- `PrimaryActorTick.bCanEverTick = false` by default. Justify every tick in a comment.
- No `ConstructorHelpers::FObjectFinder` for content. Reference assets through Blueprint or Data Asset properties.
- Log through `LogNova` (or a system category). No `GEngine->AddOnScreenDebugMessage` in committed code.
- Formatting: `.clang-format` (clang-format 18). CI fails on unformatted code.

## Blueprints
- Blueprints configure and compose C++ systems. Core rules and simulation stay in C++.
- No logic on Tick in Blueprints without review.

## Git
- Branches: `main` (stable, releases), `develop` (integration), `feature/<topic>`.
- Small commits with an imperative subject line. Pull requests into `develop` need green CI.
- Binary assets go through Git LFS. Lock `.uasset`/`.umap` files before editing them (`git lfs lock`).
