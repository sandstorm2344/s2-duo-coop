"""build_release_cpp.py --manual-only: refuses a payload that did not pass lint, and the zips ship the GPL text."""
from pathlib import Path
import sys
import zipfile
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
TOOLS = ROOT / "modwork/s2coop/tools"
sys.path.insert(0, str(TOOLS))
import build_release_cpp as brc  # noqa: E402

# A fake payload with the shipped names and harmless content (no PE file, no dev strings).
PAYLOAD = {
    "dwmapi.dll": b"fake loader",
    "ue4ss/UE4SS.dll": b"fake ue4ss",
    "ue4ss/UE4SS-settings.ini": b"[Hooks]\r\nHookEngineTick = 1\r\n",
    "ue4ss/LICENSE": b"MIT",
    "ue4ss/VTableLayout.ini": b"[x]\r\n",
    "ue4ss/UE4SS_Signatures/GMalloc.lua": b"function Register() end\n",
    "ue4ss/Mods/mods.txt": b"NolaNative : 1\r\n",
    "ue4ss/Mods/NolaNative/dlls/main.dll": b"fake mod",
    "ue4ss/Mods/NolaNative/assets/nola_title.png": b"fake png",
    "paks/zzzzzz_Nola_P.pak": b"fake pak",
    "flags/flags.txt": b"lang=en\r\n",
}


def run_main(*args):
    sys.argv = ["build_release_cpp.py", *args]
    try:
        brc.main()
    except SystemExit as e:
        return str(e.code)
    return None


def refused(out, why):
    r = run_main(out, "--manual-only")
    assert r is not None and r.startswith("REFUSED: --manual-only"), f"{why}: {r}"
    assert not Path(out, "NOLA-Sandstorm-Auto.zip").exists(), why
    print("PASS refused: " + why)


with TemporaryDirectory(prefix="nola-release-") as tmp:
    out = tmp.replace("\\", "/")
    refused(out, "no payload")

    for rel, data in PAYLOAD.items():
        p = Path(out, "payload", rel)
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
    refused(out, "payload without a lint stamp (for example left by a full build that failed lint)")

    stamp = Path(out, brc.LINT_STAMP)
    stamp.write_text("0" * 32 + " test-1", encoding="utf-8")
    refused(out, "stamp of another payload")

    stamp.write_text(brc.payload_digest(brc.payload_rows(out + "/payload")) + " test-1", encoding="utf-8")
    r = run_main(out, "--manual-only")
    assert r is None, r
    licence = (ROOT / "LICENSE").read_bytes()
    assert b"GNU GENERAL PUBLIC LICENSE" in licence
    for name, root in (("NOLA-Sandstorm-Manual.zip", "NOLA-Sandstorm-Manual"), ("NOLA-Sandstorm-Auto.zip", "NOLA-Sandstorm-Auto")):
        with zipfile.ZipFile(Path(out, name)) as z:
            assert z.read(root + "/LICENSE.txt") == licence, name + ": GPL text missing"
            readme = z.read(root + "/README.md").decode("ascii")
            assert "Version: test-1" in readme, name + ": version not taken from the stamp"
            assert "LICENSE.txt" in readme and "source code" in readme and "https://" in readme, name + ": README has no licence or source pointer"
    assert "`LICENSE.txt`" in Path(out, "MANIFEST.md").read_text(encoding="utf-8")
    print("PASS manual-only rebuild of a linted payload ships LICENSE.txt and the source pointer")

    for name in ("NOLA-Sandstorm-Manual.zip", "NOLA-Sandstorm-Auto.zip"):
        Path(out, name).unlink()
    Path(out, "payload/ue4ss/Mods/NolaNative/dlls/main.dll").write_bytes(b"other mod")
    refused(out, "payload changed after lint")
