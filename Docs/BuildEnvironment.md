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

## Self-hosted CI runner

GitHub-hosted runners do not have Unreal Engine or a suitable GPU, so compilation, tests and packaging run on a
self-hosted Windows machine (it can be the developer workstation).

1. Install everything in the table above.
2. In GitHub: **Settings → Actions → Runners → New self-hosted runner → Windows**. Follow the commands, and add
   the label `unreal` when the runner asks for labels. Run it as a service.
3. If the engine isn't in the default registry location, set the repository variable `UE_ROOT` (for example
   `C:\Program Files\Epic Games\UE_5.6`) under **Settings → Secrets and variables → Actions → Variables**.
4. **Security:** keep the repository private, or at minimum enable *Require approval for all outside
   collaborators* under **Settings → Actions → General**. The build workflow also refuses to run for fork pull
   requests.

## Licensed content on build machines

Marketplace (Fab), Quixel Megascans, MetaHuman and Epic sample content is installed locally into the gitignored
folders (`Content/ThirdParty`, `Content/Megascans`, `Content/MetaHumans`, `Content/Fab`). Each item is listed in
[AssetLicenses.md](AssetLicenses.md). The build machine needs the same content installed before packaging.
