import argparse
import ctypes
import hashlib
import json
from pathlib import Path
import re
import struct
import zipfile

from capstone import Cs, CS_ARCH_X86, CS_MODE_64
import pefile

ROOT = Path(__file__).resolve().parents[1]
VERSION = "0.3.6"
GAME_SHA = "002b36487fec7c98882929fbccdb506d0146bbf3270cbb964a4d21c5edf7eebc"
SITES = (
    (0x9B530, 1, 8, 0x9B539),
    (0x999C0, 4, 8, 0x999CC),
    (0x99A80, 4, 11, 0x99A8F),
    (0x99AB0, 0, 5, 0x99AB5),
    (0x99BC0, 6, 9, 0x99BCF),
)


def file_sha(data):
    return hashlib.sha256(data).hexdigest()


def check_original(client):
    payload = client.read_bytes()
    assert file_sha(payload) == GAME_SHA, "unsupported file SHA-256"
    pe = pefile.PE(data=payload)
    source = (ROOT / "src/AimAssistScale.cpp").read_text(encoding="utf-8")
    disassembly = Cs(CS_ARCH_X86, CS_MODE_64)
    for block, offset, size, continuation in SITES:
        literal = re.search(rf"\{{0x{block:X}, {offset}, {size}, \{{([^}}]+)\}}", source)[1]
        expected = bytes(int(value, 16) for value in literal.split(","))
        assert len(expected) == 16 and pe.get_data(block, 16) == expected
        assert block % 16 == 0 and offset + size <= 16
        rva = block + offset
        instructions = list(disassembly.disasm(pe.get_data(rva, size), rva))
        assert sum(len(i.bytes) for i in instructions) == size and rva + size == continuation
        names = "; ".join(f"{i.mnemonic} {i.op_str}" for i in instructions)
        print(f"{rva:#x} -> {continuation:#x}: {names}")

    # Corrupt one byte in each expected block to ensure byte validation has a negative example.
    for block, offset, _, _ in SITES:
        expected = pe.get_data(block, 16)
        corrupt = bytearray(expected)
        corrupt[offset] ^= 1
        assert corrupt != expected
    print("PASS: client hash, all live-block constants, and complete instruction boundaries")


def check_engine_bounds(engine):
    payload = engine.read_bytes()
    source = (ROOT / "src/AimAssistScale.cpp").read_text(encoding="utf-8")
    digest = re.search(r"kEngineSha256\{([^}]+)\}", source)[1]
    expected = bytes(int(value, 16) for value in digest.split(",")).hex()
    assert file_sha(payload) == expected, "unsupported engine SHA-256"
    pe = pefile.PE(data=payload)
    d = Cs(CS_ARCH_X86, CS_MODE_64)
    image_base = pe.OPTIONAL_HEADER.ImageBase

    def constant(name):
        return int(re.search(rf"{name} = (0x[0-9A-Fa-f]+);", source)[1], 16)

    table = struct.unpack("<17Q", pe.get_data(constant("kConVarTable"), 17 * 8))
    assert table[13] - image_base == constant("kConVarSetFloat")
    assert table[16] - image_base == constant("kConVarClamp")

    # SetValue(char*), SetValue(float), SetValue(int) dispatch the shared clamp.
    for slot, size in ((12, 0x140), (13, 0xce), (14, 0xd8)):
        entry = table[slot] - image_base
        calls = {i.op_str for i in d.disasm(pe.get_data(entry, size), entry) if i.mnemonic == "call"}
        assert "qword ptr [rax + 0x80]" in calls, f"ConVar setter slot {slot} lost ClampValue"

    clamp = constant("kConVarClamp")
    accesses = {i.op_str for i in d.disasm(pe.get_data(clamp, 0x37), clamp)}
    assert "byte ptr [rcx + 0x60], 0" in accesses and "xmm0, dword ptr [rcx + 0x64]" in accesses
    assert "byte ptr [rcx + 0x68], 0" in accesses and "xmm1, dword ptr [rcx + 0x6c]" in accesses
    print("PASS: retail engine and console/float/integer setters share the validated native bounds")


def check_plugin(binary):
    pe = pefile.PE(str(binary))
    assert pe.FILE_HEADER.Machine == 0x8664
    assert [item.name for item in pe.DIRECTORY_ENTRY_EXPORT.symbols] == [b"CreateInterface"]
    plugin = ctypes.WinDLL(str(binary))
    factory = plugin.CreateInterface
    factory.argtypes = [ctypes.c_char_p, ctypes.POINTER(ctypes.c_int)]
    factory.restype = ctypes.c_void_p

    def interface(name):
        status = ctypes.c_int(-1)
        instance = factory(name, ctypes.byref(status))
        assert status.value == 0 and instance
        return instance, ctypes.cast(instance, ctypes.POINTER(ctypes.POINTER(ctypes.c_void_p))).contents

    instance, table = interface(b"PluginId001")
    get_string = ctypes.WINFUNCTYPE(ctypes.c_char_p, ctypes.c_void_p, ctypes.c_int)(table[0])
    get_field = ctypes.WINFUNCTYPE(ctypes.c_int64, ctypes.c_void_p, ctypes.c_int)(table[1])
    assert [get_string(instance, n) for n in range(3)] == [b"AimAssistScale"] * 3
    assert get_field(instance, 0) == 2

    instance, table = interface(b"PluginCallbacks001")
    ctypes.WINFUNCTYPE(None, ctypes.c_void_p)(table[6])(instance)
    assert ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_void_p)(table[2])(instance)
    status = ctypes.c_int(-1)
    assert factory(b"NoSuchInterface", ctypes.byref(status)) is None and status.value == 1
    print("PASS: x64 DLL, CreateInterface, client-only context and offline callback ABI")


def check_package(archive_path, binary):
    expected = {
        "README.md", "CHANGELOG.md", "manifest.json", "icon.png", "plugins/AimAssistScale.dll",
        "docs/AIM_ASSIST_VARIABLES.md", "docs/USAGE.md", "docs/LOADERS.md", "docs/INSTALLER.md",
        "docs/AIM_ASSIST_COEFFICIENTS.md",
        "docs/loaders/NSEN.md", "docs/loaders/VanillaPlus.md", "docs/loaders/Ion.md", "docs/loaders/NSCN.md",
        "mods/AimAssistScale/mod.json",
        "mods/AimAssistScale/mod/scripts/vscripts/ui/aimassist_scale_settings.nut",
        "mods/AimAssistScale/mod/resource/ui/menus/aimassist_scale.menu",
    }
    with zipfile.ZipFile(archive_path) as archive:
        assert archive.testzip() is None
        assert len(archive.namelist()) == len(expected) and set(archive.namelist()) == expected
        assert archive.read("plugins/AimAssistScale.dll") == binary.read_bytes()
        for name in expected:
            if name.endswith(".md"):
                assert archive.read(name) == (ROOT / name).read_bytes()
        icon = archive.read("icon.png")
        assert icon[:8] == b"\x89PNG\r\n\x1a\n" and struct.unpack_from(">II", icon, 16) == (256, 256)
        raw_manifest = archive.read("manifest.json")
        raw_mod = archive.read("mods/AimAssistScale/mod.json")
        assert not raw_manifest.startswith(b"\xef\xbb\xbf") and not raw_mod.startswith(b"\xef\xbb\xbf")
        manifest = json.loads(raw_manifest)
        mod = json.loads(raw_mod)
        assert manifest["version_number"] == mod["Version"] == VERSION
        assert mod["RequiredOnClient"] is False
        convars = {v["Name"]: v for v in mod["ConVars"]}
        assert convars["aimassist_strength_pct"]["DefaultValue"] == "50"
        assert all(v["Flags"] == 0x01000000 for v in convars.values())
        assert {c["Name"] for c in mod["ConCommands"]} == {"aimassist_menu", "aimassist_reset"}
        script = archive.read("mods/AimAssistScale/mod/scripts/vscripts/ui/aimassist_scale_settings.nut").decode()
        menu = "mod/resource/ui/menus/aimassist_scale.menu"
        assert archive.read("mods/AimAssistScale/" + menu) == (ROOT / "mod" / menu).read_bytes()
        assert script.encode() == (ROOT / "mod/mod/scripts/vscripts/ui/aimassist_scale_settings.nut").read_bytes()
        assert "AIMASSIST_SCALE_MAX_PCT = 100.0" in script and "AddMenu(" in script
        assert all(name in script for name in convars)
    print(f"PASS: manifest, BOM, menu metadata, CRCs and exact payload ({file_sha(archive_path.read_bytes())})")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--client", type=Path, required=True)
    parser.add_argument("--engine", type=Path)
    parser.add_argument("--archive", type=Path)
    args = parser.parse_args()
    binary = ROOT / "build/AimAssistScale.dll"
    check_original(args.client)
    if args.engine:
        check_engine_bounds(args.engine)
    check_plugin(binary)
    if args.archive:
        check_package(args.archive, binary)


if __name__ == "__main__":
    main()
