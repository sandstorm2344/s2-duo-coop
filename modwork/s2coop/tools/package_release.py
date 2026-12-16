"""package_release.py - builds the NOLA Sandstorm release (NOLA-Sandstorm-Auto.zip with install.bat, and
NOLA-Sandstorm-Manual.zip) without a game install or the original dev machine, for example on a GitHub runner.

    python -I package_release.py --dll <dir>/NolaNative.dll --base <NOLA-Auto.zip> --repak <repak> <out>

It runs build_release_cpp.py (same payload, same lint, same installer) and only swaps its dev-machine inputs:

- the DLL: the S2X_RELEASE build of this repo (the `build` workflow artifact), with its .pdb next to it;
- the third-party files and the pak, which this repo does not hold (UE4SS build 5e627997 with the Stalker 2
  signatures and VTableLayout.ini, and zzzzzz_Nola_P.pak, made from the game's own .cfg files): they are taken
  from a NOLA release package (--base), checked against a pinned sha256. NOLA Sandstorm is based on NOLA v1.6.1
  and has not changed the pak or UE4SS, so its NOLA-Auto.zip is the default base.

The pak from the base is unpacked into a temporary paksrc folder; build_release_cpp.py then packs, verifies and
lints it like a pak built from local sources. Nothing is written into the game or into the repo.
"""
import argparse, getpass, hashlib, os, shutil, subprocess, sys, zipfile

TOOLS = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, TOOLS)
import build_release_cpp as brc
import check_pak_nodes

# NOLA v1.6.1 NOLA-Auto.zip (github.com/Joaovitor404silva/NOLA-Stalker2-Coop/releases/download/v1.6.1/NOLA-Auto.zip)
BASE_SHA256 = "5f8d348fc5f55b4ab26e578bf8f289227a4fa1e446a9f26de196adec99b9075c"
BASE_ROOT = "NOLA-Auto/files/"
WIN64 = BASE_ROOT + "game/Stalker2/Binaries/Win64/"
PAK = BASE_ROOT + "game/Stalker2/Content/Paks/~mods/zzzzzz_Nola_P.pak"
UE4SS_FROM_BASE = {  # name in the UE4SS zip build_release_cpp.py reads -> path in the base package
    "dwmapi.dll": WIN64 + "dwmapi.dll",
    "ue4ss/UE4SS.dll": WIN64 + "ue4ss/UE4SS.dll",
    "ue4ss/LICENSE": WIN64 + "ue4ss/LICENSE",
    "ue4ss/UE4SS-settings.ini": BASE_ROOT + "if-missing/game/Stalker2/Binaries/Win64/ue4ss/UE4SS-settings.ini",
}


def sha256(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for c in iter(lambda: f.read(1 << 20), b""):
            h.update(c)
    return h.hexdigest()


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("out")
    ap.add_argument("--dll", required=True, help="NolaNative.dll of an S2X_RELEASE build (its .pdb next to it)")
    ap.add_argument("--base", required=True, help="the NOLA release package NOLA-Auto.zip to take UE4SS and the pak from")
    ap.add_argument("--base-sha256", default=BASE_SHA256)
    ap.add_argument("--repak", required=True, help="repak executable (github.com/trumank/repak)")
    ap.add_argument("--work", default="")
    ap.add_argument("--version", default="")
    ap.add_argument("--waive", action="append", default=[])
    ap.add_argument("--data", default="", help="data tables folder (default: data/ of this repo)")
    a = ap.parse_args()

    got = sha256(a.base)
    if got != a.base_sha256:
        sys.exit("REFUSED: %s has sha256 %s, expected %s" % (a.base, got, a.base_sha256))
    out = os.path.abspath(a.out)
    work = os.path.abspath(a.work or out + "_work")
    inputs = work + "/inputs"
    shutil.rmtree(inputs, ignore_errors=True)
    os.makedirs(inputs)

    with zipfile.ZipFile(a.base) as z:
        ue4ss_zip = inputs + "/ue4ss.zip"
        with zipfile.ZipFile(ue4ss_zip, "w") as u:
            for name, src in UE4SS_FROM_BASE.items():
                u.writestr(name, z.read(src))
        gamecfg = inputs + "/gamecfg"
        os.makedirs(gamecfg + "/UE4SS_Signatures")
        with open(gamecfg + "/VTableLayout.ini", "wb") as fh:
            fh.write(z.read(WIN64 + "ue4ss/VTableLayout.ini"))
        for s in brc.SIGNATURES:
            with open(gamecfg + "/UE4SS_Signatures/%s.lua" % s, "wb") as fh:
                fh.write(z.read(WIN64 + "ue4ss/UE4SS_Signatures/%s.lua" % s))
        base_pak = inputs + "/base.pak"
        with open(base_pak, "wb") as fh:
            fh.write(z.read(PAK))

    paksrc = inputs + "/paksrc"
    os.makedirs(paksrc + "/nola_v161")
    strip = brc.PAK_MOUNT + "Stalker2/Content/GameLite/GameData/"
    r = subprocess.run([a.repak, "unpack", "-q", "-s", strip, "-o", paksrc + "/nola_v161", base_pak], capture_output=True, text=True)
    if r.returncode != 0:
        sys.exit("REFUSED: repak unpack failed: %s%s" % (r.stdout[-800:], r.stderr[-800:]))
    n = sum(len(fs) for _, _, fs in os.walk(paksrc))
    print("base %s (sha256 ok): UE4SS files %d, signatures %d, pak files %d" % (os.path.basename(a.base), len(UE4SS_FROM_BASE), len(brc.SIGNATURES), n))

    brc.UE4SS_ZIP = ue4ss_zip
    brc.GAMECFG = gamecfg
    brc.REPAK = a.repak
    brc.PAKSRC = paksrc.replace("\\", "/")
    check_pak_nodes.REPAK = a.repak
    # The dev-string lint also looks for the name of the account running the build, to catch the dev's own
    # user name. On a build machine that account is generic (runneradmin, root) and short words like "root"
    # are in the game data and in UE4SS itself, so that one needle is dropped; the dev paths stay.
    me = getpass.getuser().lower()
    for needles in (brc.NEEDLES_ALL, brc.NEEDLES_THIRD):
        needles[:] = [n for n in needles if n != me]

    argv = [brc.__file__, out, "--dll", a.dll, "--work", work + "/brc"]
    if a.version:
        argv += ["--version", a.version]
    if a.data:
        argv += ["--data", a.data]
    for w in a.waive:
        argv += ["--waive", w]
    sys.argv = argv
    brc.main()


if __name__ == "__main__":
    main()
