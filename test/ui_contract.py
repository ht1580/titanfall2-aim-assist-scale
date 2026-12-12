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
    # Direct menu navigation from a console callback can crash footer cleanup.
    for command in commands:
        if not command["Name"].endswith("_menu"):
            continue
        entry = re.escape(command["Function"])
        callback = re.search(rf"void function {entry}\([^\n]*\)\s*\{{(.*?)\n\}}", source, re.S)
        handoff = callback and re.search(r"thread\s+(\w+)\(\)", callback[1])
        if not handoff or "AdvanceMenu(" in callback[1]:
            errors.append("Menu commands must defer navigation")
        elif not re.search(rf"void function {handoff[1]}\(\)\s*\{{\s*WaitFrame\(\)", source):
            errors.append("The menu thread must yield before changing menus")
    hide = source.index('ClientCommand( "hideconsole" )')
    nav = source.index("AdvanceMenu(", hide)
    after_hide = source[hide:nav]
    if not ("WaitFrame()" in after_hide and "GetActiveMenu()" in after_hide and
            after_hide.index("WaitFrame()") < after_hide.index("GetActiveMenu()") and
            "active != previous" in after_hide and "IsDialog( active )" in after_hide):
        errors.append("Recheck menu and dialogs after console closes on a separate frame")
    if source.count("AdvanceMenu(") != 1 or "file.openPending = false" not in after_hide:
        errors.append("Single deferred navigation with pending flag required")
    if "RHud_SetText(" in source or "RuiSetString(" in source:
        errors.append("Use only the label text layer for settings buttons")
    layout = next((mod / "mod/resource/ui/menus").glob("*.menu")).read_text(encoding="utf-8")
    if '"BackButton"' in layout or '"FooterButtons"' not in layout:
        errors.append("Use the single stock back footer")
    if '"LanguageButton"' not in layout or '"paintbackground" "1"' not in layout:
        errors.append("Missing language switch or background")
    if "IsActiveField(" not in source or "Hud_SetEnabled(" not in source:
        errors.append("Inactive fields must be excluded from editing")
    if errors:
        raise SystemExit("\n".join(errors))
    print(f"PASS: {data['Name']} UI menu calls and {len(commands)} command callbacks")


if __name__ == "__main__":
    check(Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[1] / "mod")
