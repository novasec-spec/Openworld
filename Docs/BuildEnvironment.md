# Build environment

## Developer machine (Windows)

| Component | Minimum | Recommended |
|---|---|---|
| OS | Windows 10 22H2 64-bit | Windows 11 |
| CPU | 6 cores | 12+ cores |
| RAM | 32 GB | 64 GB |
| GPU | DX12, SM6, 8 GB VRAM (RTX 2070 / RX 6700) | RTX 3080 / RX 6800 XT or better, 12+ GB |
| Disk | 300 GB free on NVMe SSD | 1 TB NVMe |
| Unreal Engine | Version in `NovaCity.uproject` (Epic Games Launcher or source build) | |
| Visual Studio 2022 | "Game development with C++" workload, plus the Windows SDK and MSVC toolset recommended by the engine release notes | |
| Git + Git LFS | Git 2.40+, LFS 3.x | |

Record your machine here after running the spec check in the M1 plan:

| Machine | GPU / VRAM | RAM | CPU | Free disk | UE version | VS version |
|---|---|---|---|---|---|---|
| _(to be filled)_ | | | | | | |

## Linux CI with Epic's engine container (no local Unreal needed)

`.github/workflows/linux-build-test.yml` compiles the project and runs every `Nova.` automation test on a free
GitHub-hosted Ubuntu runner. It uses Epic's official Unreal Engine container (`ghcr.io/epicgames/unreal-engine:dev-slim-5.8.0`).
This is the main way the code gets verified until a Windows machine with Unreal Engine is available.

One-time setup (about 10 minutes, free):
1. Sign in at epicgames.com. Under **Account → Apps and Accounts**, connect your GitHub account.
2. Accept the email invitation to the **EpicGames** organisation on GitHub. This grants access to the engine
   source and containers under the Unreal Engine EULA.
3. On GitHub: **Settings → Developer settings → Personal access tokens → Tokens (classic) → Generate new token**,
   with only the `read:packages` scope.
4. In this repository: **Settings → Secrets and variables → Actions → New repository secret**:
   - `EPIC_GHCR_USER`: your GitHub username
   - `EPIC_GHCR_TOKEN`: the token from step 3
5. Re-run the workflow (**Actions → Build and Test (Linux container) → Run workflow**).

Until the secrets exist, the job finishes with a visible warning saying the code was **not** compiled.

The same script runs on any Ubuntu machine with Unreal installed:
```bash
UE_ROOT=~/UnrealEngine Tools/linux/build_and_test.sh
TEST_FILTER=Nova.Law UE_ROOT=~/UnrealEngine Tools/linux/build_and_test.sh
```

## Self-hosted CI runner (Windows, optional)

Needed for Windows packaging and GPU tests (M2 onwards). The Windows workflows are manual-only until a runner exists.

1. Install everything in the table above.
2. In GitHub: **Settings → Actions → Runners → New self-hosted runner → Windows**. Follow the commands, and add
   the label `unreal` when the runner asks for labels. Run it as a service.
3. If the engine isn't in the default registry location, set the repository variable `UE_ROOT` (for example
   `C:\Program Files\Epic Games\UE_5.8`) under **Settings → Secrets and variables → Actions → Variables**.
4. **Security:** keep the repository private, or at minimum enable *Require approval for all outside
   collaborators* under **Settings → Actions → General**. The build workflow also refuses to run for fork pull
   requests.

## Licensed content on build machines

Marketplace (Fab), Quixel Megascans, MetaHuman and Epic sample content is installed locally into the gitignored
folders (`Content/ThirdParty`, `Content/Megascans`, `Content/MetaHumans`, `Content/Fab`). Each item is listed in
[AssetLicenses.md](AssetLicenses.md). The build machine needs the same content installed before packaging.
