# Testing

## Test levels

| Level | Tool | Where | Runs on |
|---|---|---|---|
| Repository hygiene | `Tools/ci/check_repo.py` | CI Lint | GitHub-hosted |
| Formatting | clang-format 18 | CI Lint | GitHub-hosted |
| Unit / logic | Automation Spec (`BEGIN_DEFINE_SPEC`) in `Private/Tests` | `Nova.*` | GitHub-hosted Ubuntu in Epic's engine container, headless (`-nullrhi`) |
| Functional / gameplay | Functional Test actors in `/Game/NovaCity/Tests/Maps` | `Project.Functional Tests` | Self-hosted, with rendering (M2+) |
| Performance | Gauntlet + CSV profiler on a fixed route | M2+ | Self-hosted GPU machine |

## Running locally

```bash
UE_ROOT=~/UnrealEngine Tools/linux/build_and_test.sh   # Ubuntu
```
```powershell
.\Tools\RunTests.ps1                     # all Nova.* tests, headless
.\Tools\RunTests.ps1 -Filter Nova.Core   # one area
.\Tools\RunTests.ps1 -WithRendering      # tests that need a GPU
```
In the editor, open **Tools → Session Frontend → Automation** and filter for `Nova`.

## Current test inventory

| Test | Covers |
|---|---|
| `Nova.Core.EventBus.*` | Channel delivery, parent/child propagation, sibling isolation, invalid input, unlisten, owner-lifetime cleanup, re-entrancy |
| `Nova.Character.Default input configuration` | Runtime input config: all actions present, Axis2D move, 16 bindings |
| `Nova.Character.Gait.*` | Default run speed, sprint hold/release, walk toggle, sprint overriding walk |
| `Nova.Missions.Run.*` | Start validation, counted objectives, event-tag filters, completion, fail events (incl. child channels), time limits, checkpoint retry, save/restore round-trip and rejection |
| `Nova.Law.WantedModel.*` | Heat to stars, crime-tag heat lookup, severity, star cap, evasion timing per star, resets on sighting or new crime, settings defaults |

## Definition of done (every feature)

1. Compiles with no errors and no new warnings (editor and game targets).
2. Relevant automated tests are added and pass.
3. The log has no new errors or warnings after a play session.
4. No missing asset references.
5. Collision and physics have been checked in the editor.
6. The gameplay interaction has been tested by hand, and a screenshot or video is attached to the PR.
7. Known issues are logged as GitHub issues.
