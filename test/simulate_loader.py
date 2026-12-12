"""Exercise the v3 callbacks in a process with no game or Northstar modules loaded."""
import ctypes as ct
import json
import time
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


def simulate_case(fixture, binary, case):
    mock = ct.WinDLL(str(fixture))
    engine = binary.with_name("engine.dll")
    shutil.copyfile(fixture, engine)
    mock_engine = ct.WinDLL(str(engine))
    mock.SetPercentage.argtypes = [ct.c_float]
    plugin = ct.WinDLL(str(binary))
    plugin.CreateInterface.argtypes = [ct.c_char_p, ct.POINTER(ct.c_int)]
    plugin.CreateInterface.restype = ct.c_void_p

    status = ct.c_int(-1)
    obj = plugin.CreateInterface(b"PluginCallbacks001", ct.byref(status))
    assert obj and status.value == 0
    slots = ct.cast(obj, ct.POINTER(ct.POINTER(ct.c_void_p))).contents

    def slot(index, result, *types):
        return ct.WINFUNCTYPE(result, ct.c_void_p, *types)(slots[index])

    init = slot(0, None, ct.c_void_p, ct.c_void_p, ct.c_bool)
    finalize = slot(1, None)
    unload = slot(2, ct.c_bool)
    notify = slot(5, None, ct.c_void_p, ct.c_char_p)
    frame = slot(6, None)

    # The fixture is also the synthetic client. Its file hash cannot match.
    log = binary.with_name("AimAssistScale.log")
    frame(obj)
    assert not log.exists() and mock.GetFactoryCalls() == 0
    init(obj, None, None, False)
    finalize(obj)
    assert unload(obj)

    if case == "missing-interface":
        mock.DisableFactory()

    notify(obj, mock._handle, b"bin/x64_retail/VSTDLIB.DLL" if case == "slash-path" else b"vstdlib.dll")
    if case != "late-client":
        notify(obj, mock._handle, b"client.dll")
    frame(obj)
    assert mock.GetFactoryCalls() == 1, "module notification must work with this loader path"
    if case == "missing-interface":
        for _ in range(250):
            frame(obj)
        assert mock.GetFactoryCalls() == 1, "factory failure must not poll OS exports"
        assert "VEngineCvar007 unavailable" in log.read_text(encoding="ascii")
        assert unload(obj)
        return

    assert mock.GetFindCalls() == 6
    mock.SetPercentage(100.0)
    for _ in range(120):
        frame(obj)
    assert mock.GetFactoryCalls() == 1 and mock.GetFindCalls() == 12
    assert "SHA-256 check failed" not in log.read_text(encoding="ascii"), "100% must not attempt installation"

    preferences = binary.with_name("AimAssistScale.settings.json")
    if case == "save-retry":
        preferences.mkdir()  # a directory at the destination blocks atomic replacement
    mock.SetPercentage(50.0)
    if case == "late-client":
        for _ in range(3):
            frame(obj)
        assert "SHA-256 check failed" not in log.read_text(encoding="ascii")
        notify(obj, mock._handle, b"client.dll")
    for _ in range(4):
        frame(obj)
    events = log.read_text(encoding="ascii")
    assert events.count("SHA-256 check failed; no detours installed") == 1
    assert "installed all five" not in events and unload(obj)
    if case == "save-retry":
        assert preferences.is_dir() and events.count("will retry") == 1
        preferences.rmdir()
        mock.SetPercentage(75.0)
        frame(obj)
        time.sleep(2.1)
        frame(obj)
        assert json.loads(preferences.read_text())["aimassist_strength_pct"] == 75.0
    else:
        assert json.loads(preferences.read_text())["aimassist_strength_pct"] == 50.0


def check_simulations(binary):
    fixture = binary.with_name("MockVstdlib.dll")
    for case in ("bare-name", "slash-path", "missing-interface", "late-client", "save-retry"):
        with tempfile.TemporaryDirectory(prefix="aimassist-loaders-") as directory:
            copy = Path(directory) / binary.name
            shutil.copyfile(binary, copy)
            subprocess.run([sys.executable, str(Path(__file__).resolve()), str(fixture), str(copy), case], check=True)
        print(f"PASS: simulated v3 host ({case})")


if __name__ == "__main__":
    if len(sys.argv) == 4:
        simulate_case(Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3])
    else:
        check_simulations(Path(sys.argv[1]).resolve())
