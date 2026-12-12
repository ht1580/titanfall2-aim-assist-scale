"""Check UI calls against the Titanfall 2 menu scripts and Northstar command dispatcher."""
import json
from pathlib import Path
import re
import sys

# Minimum and maximum explicit arguments, excluding the implicit receiver.
ARITY = {
    "IsDialogActive": (1, 1), "IsDialog": (1, 1), "GetActiveMenu": (0, 0),
    "GetMenu": (1, 1), "AdvanceMenu": (1, 2), "CloseActiveMenu": (0, 2),
    "AddMenuEventHandler": (3, 3), "AddMenuFooterOption": (3, 7),
    "RHud_SetText": (2, 2),
}


def count_args(tokens, start):
    depth = commas = 0
    for index in range(start, len(tokens)):
        token = tokens[index]
        if token == ")" and depth == 0:
            return 0 if index == start else commas + 1
        if token in ("(", "[", "{"):
            depth += 1
        elif token in (")", "]", "}"):
            depth -= 1
        elif token == "," and depth == 0:
            commas += 1
    raise ValueError("Unclosed call")


def check(mod):
    data = json.loads((mod / "mod.json").read_text(encoding="utf-8"))
    script_root = mod / "mod/scripts/vscripts"
    source = "\n".join((script_root / script["Path"]).read_text(encoding="utf-8")
                       for script in data["Scripts"] if script["RunOn"] == "UI")
    tokens = [t for t in re.findall(r'"(?:\\.|[^"\\])*"|//[^\n]*|/\*.*?\*/|\w+|\S', source, re.S)
              if not t.startswith(("//", "/*"))]
    errors = []
    for index, name in enumerate(tokens[:-1]):
        if name in ARITY and tokens[index + 1] == "(":
            low, high = ARITY[name]
            count = count_args(tokens, index + 2)
            if not low <= count <= high:
                errors.append(f"{name} received {count} arguments, expected {low}..{high}")
    commands = [c for c in data["ConCommands"] if c["Context"] == "UI"]
    if not commands or not tokens:
        errors.append("Missing UI script or commands")
    for command in commands:
        # Northstar can supply no argument or a single array of strings.
        callback = re.escape(command["Function"])
        if not re.search(rf"\bvoid\s+function\s+{callback}\s*\(\s*array<string>\s+\w+\s*=\s*\[\s*\]\s*\)", source):
            errors.append(f"{command['Name']} must accept a bare command and an argument array")
    if errors:
        raise SystemExit("\n".join(errors))
    print(f"PASS: {data['Name']} UI menu calls and {len(commands)} command callbacks")


if __name__ == "__main__":
    check(Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[1] / "mod")
