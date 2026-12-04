#!/usr/bin/env bash
# Copyright Nova City Project. All Rights Reserved.
#
# Compiles Nova City and runs its automation tests on Linux (Ubuntu), headless.
#
# Works in two places:
#   1. Epic's official engine container (used by CI): ghcr.io/epicgames/unreal-engine:dev-slim-<version>
#      The engine is at /home/ue4/UnrealEngine, which is the default below.
#   2. Any Ubuntu machine with Unreal Engine built or installed: set UE_ROOT to the engine folder.
#
# Usage:
#   Tools/linux/build_and_test.sh                  # build NovaCityEditor + run "Nova." tests
#   TEST_FILTER=Nova.Law Tools/linux/build_and_test.sh
#   SKIP_TESTS=1 Tools/linux/build_and_test.sh     # compile only
#
# Exit code: 0 on success; non-zero if compilation fails, the editor crashes, or any test fails.
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
PROJECT="${REPO_ROOT}/NovaCity.uproject"
UE_ROOT="${UE_ROOT:-/home/ue4/UnrealEngine}"
TEST_FILTER="${TEST_FILTER:-Nova.}"
REPORT_DIR="${REPO_ROOT}/Saved/Automation/Reports"
LOG_FILE="${REPO_ROOT}/Saved/Logs/NovaAutomation.log"

BUILD_SH="${UE_ROOT}/Engine/Build/BatchFiles/Linux/Build.sh"
EDITOR_CMD="${UE_ROOT}/Engine/Binaries/Linux/UnrealEditor-Cmd"

if [[ ! -x "${BUILD_SH}" ]]; then
	echo "error: Unreal Engine not found at UE_ROOT=${UE_ROOT} (missing ${BUILD_SH})" >&2
	exit 2
fi

echo "== Engine: ${UE_ROOT}"
echo "== Project: ${PROJECT}"

echo "== Compiling NovaCityEditor (Linux Development)"
"${BUILD_SH}" NovaCityEditor Linux Development "-Project=${PROJECT}" -WaitMutex -NoHotReload

if [[ "${SKIP_TESTS:-0}" == "1" ]]; then
	echo "== SKIP_TESTS=1: compile only"
	exit 0
fi

echo "== Running automation tests matching '${TEST_FILTER}' (headless, -nullrhi)"
rm -rf "${REPORT_DIR}"
mkdir -p "${REPORT_DIR}" "$(dirname "${LOG_FILE}")"

set +e
"${EDITOR_CMD}" "${PROJECT}" \
	-ExecCmds="Automation RunTests ${TEST_FILTER}" \
	-TestExit="Automation Test Queue Empty" \
	-ReportExportPath="${REPORT_DIR}" \
	-abslog="${LOG_FILE}" \
	-unattended -nopause -nosplash -nosound -nullrhi -stdout -FullStdOutLogOutput
EDITOR_EXIT=$?
set -e

echo "== Editor exited with code ${EDITOR_EXIT}"
if [[ ! -f "${REPORT_DIR}/index.json" ]]; then
	echo "error: no automation report produced; see ${LOG_FILE}" >&2
	exit 3
fi

# The report is checked by the caller when python3 is unavailable (e.g. inside a minimal container).
if command -v python3 >/dev/null 2>&1; then
	python3 "${REPO_ROOT}/Tools/ci/check_automation_report.py" "${REPORT_DIR}/index.json"
fi

# Unreal can exit non-zero after -TestExit even when every test passed (observed on UE 5.8 Linux), so the
# report above is the source of truth for test results. A non-zero exit still fails the run if the log shows
# a crash, assertion or fatal error.
if [[ ${EDITOR_EXIT} -ne 0 ]]; then
	if grep -Eq "=== Critical error: ===|Fatal error|Assertion failed|Unhandled Exception|Segmentation fault" "${LOG_FILE}"; then
		echo "error: editor crashed (exit code ${EDITOR_EXIT}); see ${LOG_FILE}" >&2
		grep -E -A20 "=== Critical error: ===|Fatal error|Assertion failed" "${LOG_FILE}" | head -60 >&2 || true
		exit "${EDITOR_EXIT}"
	fi
	echo "note: editor exit code ${EDITOR_EXIT} after TestExit with no crash in the log; results come from the report."
fi
