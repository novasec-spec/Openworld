#!/usr/bin/env bash
# Points Godot's editor settings at the Android SDK and JDK. Godot does not read these from the environment.
# Usage: configure_android.sh <godot-binary> <android-sdk-dir> <java-home>
set -euo pipefail
godot="$1"; sdk="$2"; jdk="$3"
config="${XDG_CONFIG_HOME:-$HOME/.config}/godot"
# Running the editor once headless creates the settings file if it does not exist yet.
if ! ls "$config"/editor_settings-*.tres >/dev/null 2>&1; then
  "$godot" --headless --editor --quit >/dev/null 2>&1 || true
fi
settings=$(ls "$config"/editor_settings-*.tres | head -n 1)
python3 - "$settings" "$sdk" "$jdk" <<'PY'
import re, sys
path, sdk, jdk = sys.argv[1:]
text = open(path).read()
for key, value in (("export/android/android_sdk_path", sdk), ("export/android/java_sdk_path", jdk)):
    line = f'{key} = "{value}"'
    if re.search(rf"^{re.escape(key)} = .*$", text, flags=re.M):
        text = re.sub(rf"^{re.escape(key)} = .*$", line, text, flags=re.M)
    else:
        text = text.replace("[resource]\n", f"[resource]\n{line}\n", 1)
open(path, "w").write(text)
print(f"Configured {path}: SDK={sdk} JDK={jdk}")
PY
