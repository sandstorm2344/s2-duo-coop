"""Exercise journal rollback using fake game folders and harmless files."""
from pathlib import Path
import hashlib
import os
import shutil
import stat
import subprocess
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
INSTALLER = ROOT / "modwork/s2coop/tools/installer"
W64 = "game/Stalker2/Binaries/Win64"

# A fake package: the "files" folder of NOLA-Sandstorm-Auto.zip with harmless content.
PAYLOAD = {
    W64 + "/dwmapi.dll": b"nola loader",
    W64 + "/ue4ss/UE4SS.dll": b"nola ue4ss",
    W64 + "/ue4ss/LICENSE": b"ue4ss licence",
    W64 + "/ue4ss/VTableLayout.ini": b"vtable",
    W64 + "/ue4ss/UE4SS_Signatures/FName_Constructor.lua": b"function Register() end",
    W64 + "/ue4ss/Mods/NolaNative/dlls/main.dll": b"nola mod",
    W64 + "/ue4ss/Mods/NolaNative/assets/nola_title.png": b"png",
    "game/Stalker2/Content/Paks/~mods/zzzzzz_Nola_P.pak": b"pak",
    "if-missing/" + W64 + "/ue4ss/UE4SS-settings.ini": b"[Hooks]\r\nHookEngineTick = 1\r\n",
    "if-missing/" + W64 + "/ue4ss/Mods/mods.txt": b"NolaNative : 1\r\n",
    "C/nola_bridge/flags.txt": b"lang=en\r\n",
}


def write(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(value)


def read_only(path):
    os.chmod(path, stat.S_IREAD)


def is_read_only(path):
    return not os.stat(path).st_mode & stat.S_IWRITE


def make_writable(base):
    for dirpath, _, names in os.walk(base):
        for n in names:
            os.chmod(os.path.join(dirpath, n), stat.S_IREAD | stat.S_IWRITE)


def journal(win64, name, entries, meta=()):
    root = win64 / name
    rows = ["NOLA-JOURNAL 1"] + [f"M\t{k}\t{v}" for k, v in meta]
    for i, (path, original) in enumerate(entries):
        backup = "-" if original is None else str(i)
        if original is not None:
            write(root / "files" / backup, original)
        rows.append(f"F\t{path}\t{backup}")
    write(root / "state.txt", ("\n".join(rows) + "\n").encode("utf-8"))


def check_case(case):
    with TemporaryDirectory(prefix="nola-uninstall-") as tmp:
        base = Path(tmp)
        game = base / "game"
        win64 = game / "Stalker2/Binaries/Win64"
        dll = win64 / "ue4ss/Mods/NolaNative/dlls/main.dll"
        mods = win64 / "ue4ss/Mods/mods.txt"
        write(win64 / "Stalker2-Win64-Shipping.exe", b"fixture")
        write(dll, b"current mod")
        write(mods, b"current settings")
        write(win64 / "untouched.txt", b"other mod")
        if case != "nopayload":  # uninstall needs only the backup, not the package's "files" folder
            write(base / "files/CHECKSUMS.txt", b"")
        shutil.copyfile(INSTALLER / "nola_install.ps1", base / "nola_install.ps1")
        victim = base / "victim.txt"
        write(victim, b"not ours")

        if case == "stacked":
            journal(win64, "s2coop_backup", [(dll, None), (mods, b"original settings")])
            journal(win64, "nola_backup", [(dll, b"older mod"), (mods, b"older settings")])
        elif case == "moved":
            # Installed into <base>\old, then the whole game folder was moved to <base>\game.
            old = base / "old"
            owin = old / "Stalker2/Binaries/Win64"
            journal(win64, "nola_backup",
                    [(owin / "ue4ss/Mods/NolaNative/dlls/main.dll", None), (owin / "ue4ss/Mods/mods.txt", b"original settings")],
                    meta=[("version", "test"), ("game", str(old))])
        else:
            original = b"manual install" if case == "manual" else None
            entries = [(dll, original), (mods, b"original settings")]
            if case == "tampered":
                # Lines no install writes: a file outside the game folder, plainly and through "..".
                entries += [(victim, None), (f"{game}\\..\\victim.txt", b"evil")]
            journal(win64, "nola_backup", entries)
        if case == "readonly":
            # Backups keep the read-only attribute of the player's own files.
            read_only(win64 / "nola_backup/files/1")
            read_only(mods)

        shutil.copyfile(INSTALLER / "uninstall.bat", base / "uninstall.bat")
        result = subprocess.run(
            ["cmd.exe", "/d", "/c", "uninstall.bat", "-Game", str(game), "-NoFw", "-Yes"],
            cwd=base, stdin=subprocess.DEVNULL, text=True, capture_output=True, timeout=30,
        )
        output = result.stdout + result.stderr
        if case == "manual":
            assert result.returncode != 0 and "NOLA Sandstorm files remain" in output, output
            assert dll.read_bytes() == b"manual install", "Keep a backed-up manual installation"
            assert "[ok] uninstall done" not in output, output
        else:
            assert result.returncode == 0 and "[ok] uninstall done" in output, output
            assert not dll.exists(), f"{case}: rollback restored a NOLA DLL"
        assert mods.read_bytes() == b"original settings", case
        assert (win64 / "untouched.txt").read_bytes() == b"other mod", case
        assert victim.read_bytes() == b"not ours", f"{case}: uninstall touched a file outside the game folder"
        assert ("Skipped a backup line" in output) == (case == "tampered"), output
        assert not any((win64 / name).exists() for name in ("nola_backup", "s2coop_backup")), case
        if case == "moved":
            assert not (base / "old").exists(), "uninstall recreated the old game folder"
        if case == "readonly":
            assert is_read_only(mods), "the restored file lost its read-only attribute"
        make_writable(base)
        print(f"PASS uninstall {case}")


def run_ps(base, *args):
    result = subprocess.run(
        ["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(base / "nola_install.ps1"), *args],
        cwd=base, stdin=subprocess.DEVNULL, text=True, capture_output=True, timeout=60,
    )
    return result.returncode, result.stdout + result.stderr


def check_install(case):
    """Install over read-only files of the player, move the game folder, uninstall."""
    with TemporaryDirectory(prefix="nola-install-") as tmp:
        base = Path(tmp)
        game = base / "lib1/game"
        bridge = base / "bridge"
        sums = []
        for rel, data in PAYLOAD.items():
            write(base / "files" / rel, data)
            sums.append(f"{hashlib.md5(data).hexdigest()}  {rel}\n")
        write(base / "files/CHECKSUMS.txt", "".join(sums).encode("ascii"))
        shutil.copyfile(INSTALLER / "nola_install.ps1", base / "nola_install.ps1")

        win64 = game / "Stalker2/Binaries/Win64"
        own = {
            win64 / "dwmapi.dll": b"player loader",
            win64 / "ue4ss/UE4SS-settings.ini": b"[Hooks]\r\nHookEngineTick = 0\r\n",
            win64 / "ue4ss/Mods/mods.txt": b"OtherMod : 1\r\n",
        }
        write(win64 / "Stalker2-Win64-Shipping.exe", b"fixture")
        for path, data in own.items():
            write(path, data)
            read_only(path)
        if case == "stale":
            # A read-only backup copy left without its journal by an older version.
            write(win64 / "nola_backup/files/00001", b"orphan")
            read_only(win64 / "nola_backup/files/00001")

        args = ["-Net", "steam", "-Bridge", str(bridge), "-NoFw", "-Yes"]
        rc, output = run_ps(base, "-Action", "install", "-Game", str(game), *args)
        assert rc == 0, output
        mod = win64 / "ue4ss/Mods/NolaNative/dlls/main.dll"
        assert mod.read_bytes() == b"nola mod", output
        assert (win64 / "dwmapi.dll").read_bytes() == b"nola loader", output
        assert b"HookEngineTick = 1" in (win64 / "ue4ss/UE4SS-settings.ini").read_bytes(), output
        assert b"NolaNative : 1" in (win64 / "ue4ss/Mods/mods.txt").read_bytes(), output

        if case == "moved":
            # Steam "Move install folder": the journal moves with the game.
            moved = base / "lib2/game"
            moved.parent.mkdir()
            os.rename(game, moved)
            game = moved
            win64 = game / "Stalker2/Binaries/Win64"
            own = {win64 / p.relative_to(base / "lib1/game/Stalker2/Binaries/Win64"): d for p, d in own.items()}
            mod = win64 / "ue4ss/Mods/NolaNative/dlls/main.dll"

        rc, output = run_ps(base, "-Action", "uninstall", "-Game", str(game), "-NoFw", "-Yes")
        assert rc == 0 and "[ok] uninstall done" in output, output
        assert not mod.exists(), output
        assert not (win64 / "nola_backup").exists(), output
        for path, data in own.items():
            assert path.read_bytes() == data, path
            assert is_read_only(path), f"{path} lost its read-only attribute"
        if case == "moved":
            assert not (base / "lib1/game").exists(), "uninstall recreated the old game folder"
        make_writable(base)
        print(f"PASS install {case}")


def check_mask():
    """collect_logs must keep the promise of the docs: no names, IP addresses, Steam ids or e-mails in crash files."""
    script = (
        "$e=$null;$t=$null;$a=[Management.Automation.Language.Parser]::ParseFile($env:NOLA_PS1,[ref]$t,[ref]$e);"
        "$f=$a.Find({param($x) $x -is [Management.Automation.Language.FunctionDefinitionAst] -and $x.Name -eq 'Mask-Text'},$true);"
        "Invoke-Expression $f.Extent.Text;Mask-Text $env:NOLA_TEXT"
    )
    secrets = ["Bob Smith", "ABC123", "76561198000000002", "192.168.1.20", "joe@mail.example.com", "zorro77"]
    text = (r"C:\Users\Bob Smith\x C:\\Users\\Bob Smith\\y <MachineId>ABC123</MachineId> 76561198000000002 192.168.1.20:7779 "
            r"joe@mail.example.com ZORRO77 127.0.0.1 ver 5.5.4 drv 31.0.15.5222")
    with TemporaryDirectory(prefix="nola-mask-") as tmp:
        ps1 = Path(tmp) / "nola_install.ps1"
        shutil.copyfile(INSTALLER / "nola_install.ps1", ps1)
        env = dict(os.environ, NOLA_PS1=str(ps1), NOLA_TEXT=text, USERNAME="zorro77", COMPUTERNAME="TESTPC-1")
        r = subprocess.run(["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass", "-Command", script],
                           stdin=subprocess.DEVNULL, text=True, capture_output=True, timeout=60, env=env)
    out = r.stdout + r.stderr
    for s in secrets:
        assert s.lower() not in out.lower(), f"{s} is not masked: {out}"
    for keep in ("127.0.0.1", "5.5.4", "31.0.15.5222"):
        assert keep in out, f"{keep} should stay readable: {out}"
    print("PASS collect mask")


for case in ("single", "stacked", "manual", "readonly", "moved", "nopayload", "tampered"):
    check_case(case)
check_mask()
for case in ("readonly", "stale", "moved"):
    check_install(case)
