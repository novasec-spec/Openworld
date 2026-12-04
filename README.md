# Nova City

An original open-world action-adventure game built with Unreal Engine 5 (C++ and Blueprints).

> **Status: Milestone 1 (Foundation), in progress.** The repository holds the project skeleton, the core
> C++ systems (event bus, player character, interaction), automated tests and CI. No game content has been
> authored yet. See [Docs/Roadmap.md](Docs/Roadmap.md) for what is verified and what is not.

## Quick start (Windows)

Requirements: Unreal Engine 5.8, Visual Studio 2022 with the
"Game development with C++" workload, Git and Git LFS. Details: [Docs/BuildEnvironment.md](Docs/BuildEnvironment.md).

```powershell
git clone https://github.com/novasec-spec/Openworld.git
cd Openworld
.\Tools\Setup.ps1        # Git LFS + Visual Studio project files
.\Tools\Build.ps1        # compiles NovaCityEditor Win64 Development
.\Tools\RunTests.ps1     # runs all "Nova." automation tests headless
```

Then open `NovaCity.uproject`. If your installed engine version differs, right-click the `.uproject` →
*Switch Unreal Engine version*. Follow [Docs/FirstRun.md](Docs/FirstRun.md) to get the player walking in the editor.

## Verification without a local engine

Every push compiles the code and runs the automation tests in Epic's Linux engine container on GitHub Actions.
This needs a one-time setup of two repository secrets; see
[Docs/BuildEnvironment.md](Docs/BuildEnvironment.md#linux-ci-with-epics-engine-container-no-local-unreal-needed).

## Repository layout

| Path | Contents |
|---|---|
| `Source/NovaCity` | Thin primary game module (game mode) |
| `Plugins/Nova/NovaCore` | Logging, native gameplay tags, gameplay event bus, shared interfaces |
| `Plugins/Nova/NovaCharacter` | Third-person player character, input, interaction component |
| `Plugins/Nova/NovaLaw` | Wanted level: crime heat, stars, evasion; event-driven |
| `Plugins/Nova/NovaMissions` | Data-driven missions: objectives, checkpoints, time limits, save state |
| `Config/` | Engine, game, input settings |
| `Content/NovaCity/` | Project-owned assets (Git LFS) |
| `Tools/` | Build, test and package scripts (Windows `.ps1`, Ubuntu `linux/`); `Tools/ci` checks |
| `.github/workflows/` | Lint (GitHub-hosted), Build and Test + Package (self-hosted Unreal runner) |
| `Docs/` | Architecture, decisions (ADR), standards, roadmap, asset licences |

## Documentation

- [Architecture](Docs/Architecture.md) and [decision records](Docs/ADR/)
- [Coding standards](Docs/CodingStandards.md)
- [Testing](Docs/Testing.md)
- [Build environment and CI runner](Docs/BuildEnvironment.md)
- [Asset licence register](Docs/AssetLicenses.md)
- [Roadmap and acceptance criteria](Docs/Roadmap.md)

## Legal

Nova City is original intellectual property. Do not add characters, maps, logos, music or other material
from existing games. Licensed third-party content must not be committed to this repository unless its licence
allows redistribution; see [Docs/AssetLicenses.md](Docs/AssetLicenses.md).
