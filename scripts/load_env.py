Import("env")

from pathlib import Path


project_dir = Path(env.subst("$PROJECT_DIR"))
dotenv_path = project_dir / ".env"
header_path = project_dir / "include" / "card_secret.h"

if not dotenv_path.exists():
    raise RuntimeError("Missing .env. Copy .env.example to .env and set CARD_KEY_HEX.")

values = {}
for raw_line in dotenv_path.read_text(encoding="utf-8").splitlines():
    line = raw_line.strip()
    if not line or line.startswith("#") or "=" not in line:
        continue
    key, value = line.split("=", 1)
    values[key.strip()] = value.strip()

key_hex = values.get("CARD_KEY_HEX", "")
if len(key_hex) != 32:
    raise RuntimeError("CARD_KEY_HEX must contain exactly 32 hexadecimal characters.")

try:
    key_bytes = bytes.fromhex(key_hex)
except ValueError as error:
    raise RuntimeError("CARD_KEY_HEX must contain only hexadecimal characters.") from error

header_lines = [
    "#pragma once",
    "",
    "#include <Arduino.h>",
    "",
    "const byte cardDataToWrite[16] = {",
    "    " + ", ".join(f"0x{value:02X}" for value in key_bytes) + ",",
    "};",
    "",
]
header_path.write_text("\n".join(header_lines), encoding="utf-8")
