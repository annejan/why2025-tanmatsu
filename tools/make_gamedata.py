#!/usr/bin/env python3
"""Build the game data packages that the web flasher (and later the launcher) offers next to a game.

Usage: tools/make_gamedata.py [--upload]

Only data that may be passed on for free is here: freeware, shareware that may be shared unmodified (all of its
files, as released), and open licences. Each package is a ZIP whose paths start at the root of the SD card
(supaplex/..., scummvm/bass/...), so unpacking it there puts everything in place. Sources are downloaded once
into gamedata/cache/ and checked by SHA-256; the packages go to gamedata/out/ (both git-ignored).
--upload puts the packages on the GitHub release RELEASE_TAG of this repository (gh release create/upload).
Game data is not in git and not on GitHub Pages: Pages has a 100 MB file limit and the repository would grow.
"""
import hashlib
import io
import json
import pathlib
import subprocess
import sys
import tarfile
import urllib.request
import zipfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
CACHE = ROOT / "gamedata/cache"
OUT = ROOT / "gamedata/out"
REPO = "sebastius/why2025-tanmatsu"
RELEASE_TAG = "gamedata-1"
RELEASE_URL = f"https://github.com/{REPO}/releases/download/{RELEASE_TAG}/"

SVM = "https://downloads.scummvm.org/frs/extras/"
ENGINE_DATA = "https://raw.githubusercontent.com/scummvm/scummvm/master/dists/engine-data/"

# name: (url, sha256)
SOURCES = {
    "opensupaplex.zip": ("https://github.com/sergiou87/open-supaplex/archive/refs/heads/master.zip",
                         "26d5f285b024798de9ad018ef06a8bcebbb243eb5fbe946bd20bb86e487239b7"),
    "desc14sw.tar.gz": ("https://icculus.org/d2x/data/desc14sw.tar.gz",
                        "8b65eda01d03401d7a2dc71976528fbb7e0b07a93ce8ee0a9f1d9103623ae249"),
    "3dduke13.zip": ("https://archive.org/download/3dduke13/3dduke13.zip",
                     "c67efd179022bc6d9bde54f404c707cbcbdc15423c20be72e277bc2bdddf3d0e"),
    "zork1.z3": ("https://raw.githubusercontent.com/historicalsource/zork1/master/COMPILED/zork1.z3",
                 "37084966477dff679282de42974b2077156b1bd68fad92a65d4ea94d8eb64d79"),
    "zork2.z3": ("https://raw.githubusercontent.com/historicalsource/zork2/master/COMPILED/zork2.z3",
                 "3ae7d5558943e9721f3e4b273c8a7faec1a03a604e1ae4ee1cde472c21cb24ac"),
    "zork3.z3": ("https://raw.githubusercontent.com/historicalsource/zork3/master/COMPILED/zork3.z3",
                 "b637a242865d059890184164ce8dec28554cc80901dcbf26c740b2d1ed0d4eb8"),
    "openomf-assets.zip": ("https://www.omf2097.com/pub/files/omf/openomf-assets.zip",
                           "de472c786adf9e618bf4b71a5f2cb85bb0b090f27da2b3008f305453a8dea67d"),
    "zork-LICENSE": ("https://raw.githubusercontent.com/historicalsource/zork1/master/LICENSE",
                     "98a96c38494df4963951e32b81ec4effebe4c8a812ab8d9e7d185d59e86fe2fc"),
    "bass-cd-1.2.zip": (SVM + "Beneath%20a%20Steel%20Sky/bass-cd-1.2.zip",
                        "53209b9400eab6fd7fa71518b2f357c8de75cfeaa5ba57024575ab79cc974593"),
    "FOTAQ_Talkie-1.1.zip": (SVM + "Flight%20of%20the%20Amazon%20Queen/FOTAQ_Talkie-1.1.zip",
                             "a25cdd5e003a0a5e402af99b218cc7ea81ad032cb36b8c05df3bd1167038d8a8"),
    "queen.tbl": (ENGINE_DATA + "queen.tbl", "b104d1a01e3ea552b63d98da9365f6beaba40864baa74b5b53159f17fc8f1149"),
    "lure-1.1.zip": (SVM + "Lure%20of%20the%20Temptress/lure-1.1.zip",
                     "f3178245a1483da1168c3a11e70b65d33c389f1f5df63d4f3a356886c1890108"),
    "lure.dat": (ENGINE_DATA + "lure.dat", "9c17cfb5349c4bd13e56b0652f81fd2bdec849de7bd875bfedf654a08916b568"),
    "drascula-1.0.zip": (SVM + "Drascula_%20The%20Vampire%20Strikes%20Back/drascula-1.0.zip",
                         "b731f6cb5a22ba8b4c3b3362f570b9a10a67b6cb0b395394b19a94b36e4e42de"),
    "drascula-audio-2.0.zip": (SVM + "Drascula_%20The%20Vampire%20Strikes%20Back/drascula-audio-2.0.zip",
                               "7e6afba36eed13dd02e0360119e9a6a8d0e7b334ddc11d7c46ab7faceb8fe401"),
    "drascula.dat": (ENGINE_DATA + "drascula.dat", "6da45e0e6d8eb04f5f826836f0ddf85c7e41ed32c64c587cea985974b2f76975"),
    "dreamweb-cd-uk-1.1.zip": (SVM + "Dreamweb/dreamweb-cd-uk-1.1.zip",
                               "4a6f13911ce67d62c526e41048ec067b279f1b378c9210f39e0ce8d3f2b80142"),
    "soltys-en-v1.0.zip": (SVM + "Soltys/soltys-en-v1.0.zip",
                           "87b89e654b8a5b8ebe342cb4c5c6049ab9a43a5efb474d9c49bafb77dcce48f6"),
    "sfinx-en-v1.1.zip": (SVM + "Sfinx/sfinx-en-v1.1.zip",
                          "f516b30a046526f78cbc923d8f907d267ab964ccd9b770afc72350e8d467ec4d"),
    "gotfree.zip": (SVM + "God%20of%20Thunder/gotfree.zip",
                    "94962e6fcbc6d547debda11224d00fdec7a0d03bacdf7d82d08ed8ea289c0c5e"),
    "griffon-1.0.zip": (SVM + "Griffon%20Legend/griffon-1.0.zip",
                        "0aad5fb10f51afb5c121cf04cc86539a6f0d89db85809f9e1767dfdc8d3191a4"),
}


def source(name):
    path = CACHE / name
    url, sha = SOURCES[name]
    if not path.exists():
        CACHE.mkdir(parents=True, exist_ok=True)
        print(f"downloading {url}")
        with urllib.request.urlopen(url) as r:
            path.write_bytes(r.read())
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != sha:
        raise SystemExit(f"{name}: SHA-256 does not match; the source changed")
    return data


def from_zip(name, dest, strip="", only=""):
    """(sd path, data) for every file of zip `name` below `only`, with `strip` taken off the front."""
    with zipfile.ZipFile(io.BytesIO(source(name))) as z:
        for info in z.infolist():
            if info.is_dir() or not info.filename.startswith(only):
                continue
            rel = info.filename[len(strip):] if info.filename.startswith(strip) else info.filename
            yield f"{dest}/{rel}", z.read(info)


def supaplex():
    yield from from_zip("opensupaplex.zip", "supaplex", strip="open-supaplex-master/resources/",
                        only="open-supaplex-master/resources/")


def descent():
    with tarfile.open(fileobj=io.BytesIO(source("desc14sw.tar.gz"))) as t:
        for m in t.getmembers():
            if m.isfile():
                yield "descent/" + m.name.split("/", 1)[1], t.extractfile(m).read()


def duke3d():
    outer = zipfile.ZipFile(io.BytesIO(source("3dduke13.zip")))
    for n in outer.namelist():  # LICENSE.TXT and FILE_ID.DIZ next to the game, as released
        if not n.upper().endswith(".SHR") and not n.upper().endswith(".EXE"):
            yield f"duke3d/{n}", outer.read(n)
    with zipfile.ZipFile(io.BytesIO(outer.read("DN3DSW13.SHR"))) as z:
        for n in z.namelist():
            yield f"duke3d/{n}", z.read(n)


def zork():
    for i in (1, 2, 3):
        yield f"frotz/zork{i}.z3", source(f"zork{i}.z3")
    yield "frotz/ZORK-LICENSE.txt", source("zork-LICENSE")


def omf():
    """One Must Fall 2097: the freeware game files as the OpenOMF project distributes them, with OpenOMF's own
    openomf.bk and language files (MIT; made with OpenOMF's languagetool, in apps/why-omf/resources)."""
    yield from from_zip("openomf-assets.zip", "omf/resources", strip="OMF2097/")
    yield "omf/resources/openomf.bk", (ROOT / "apps/why-omf/openomf/resources/openomf.bk").read_bytes()
    for f in sorted((ROOT / "apps/why-omf/resources").iterdir()):
        yield f"omf/resources/{f.name}", f.read_bytes()


def scummvm(name, folder, strip="", extra=()):
    def make():
        yield from from_zip(name, f"scummvm/{folder}", strip=strip)
        for e in extra:
            yield f"scummvm/{folder}/{e}", source(e)
    return make


def drascula():
    yield from scummvm("drascula-1.0.zip", "drascula", extra=("drascula.dat",))()
    yield from from_zip("drascula-audio-2.0.zip", "scummvm/drascula")


# id: (app slug, title, licence note, files)
PC = ROOT / "apps/why-pc"
FREEDOS_TXT = b"""FreeDOS 1.4 for the DOS app (tiny386) on the WHY2025 badge

C.IMG is FreeDOS 1.4 LiteUSB (https://download.freedos.org/1.4/FD14-LiteUSB.zip), changed by tab5-pc's
tools/make_sdcard.py (https://github.com/yejun/tab5-pc, MIT) to start at the C:\\> prompt instead of the installer,
with all of its packages installed. FreeDOS and its packages are free software, most under the GNU GPL; their
sources are at https://www.freedos.org/ (the 1.4 BonusCD and https://www.ibiblio.org/pub/micro/pc-stuff/freedos/).
tiny386.ini is the machine of the DOS app (apps/why-pc/sdcard).
"""


def freedos():
    yield "pc/C.IMG", (PC / "tab5-pc/sdcard/C.IMG").read_bytes()
    yield "pc/tiny386.ini", (PC / "sdcard/tiny386.ini").read_bytes()
    yield "pc/FREEDOS.TXT", FREEDOS_TXT.replace(b"\n", b"\r\n")


def pc_disk_d():
    yield "pc/D.IMG", (PC / "tab5-pc/sdcard/D.IMG").read_bytes()


# Optional per package: the path below /sd whose presence means "on the card", and whether the app needs it
PACKAGE_EXTRA = {
    "freedos": {"folder": "pc/C.IMG", "required": True},
    "pc-disk-d": {"folder": "pc/D.IMG"},
}

PACKAGES = {
    "supaplex": ("com.annejan.supaplex", "Supaplex: the game's data (freeware)",
                 "Freeware, from OpenSupaplex's resources", supaplex),
    "descent-shareware": ("com.annejan.descent", "Descent: shareware 1.4 (first 7 levels)",
                          "Shareware: \"freely distributable in unmodified form\"; all files as released", descent),
    "duke3d-shareware": ("com.annejan.duke3d", "Duke Nukem 3D: shareware 1.3D (episode 1)",
                         "Shareware: free web sites may offer it with all files unmodified (LICENSE.TXT)", duke3d),
    "zork": ("com.annejan.frotz", "Zork I, II and III (Infocom)", "MIT licence (Microsoft, 2025)", zork),
    "scummvm-bass": ("com.annejan.scummvm", "Beneath a Steel Sky (CD, with speech)", "Freeware (Revolution)",
                     scummvm("bass-cd-1.2.zip", "bass", strip="bass-cd-1.2/")),
    "scummvm-fotaq": ("com.annejan.scummvm", "Flight of the Amazon Queen (CD, with speech)", "Freeware",
                      scummvm("FOTAQ_Talkie-1.1.zip", "fotaq", extra=("queen.tbl",))),
    "scummvm-lure": ("com.annejan.scummvm", "Lure of the Temptress", "Freeware (Revolution)",
                     scummvm("lure-1.1.zip", "lure", strip="lure/", extra=("lure.dat",))),
    "scummvm-drascula": ("com.annejan.scummvm", "Drascula: The Vampire Strikes Back (with music)", "Freeware",
                         drascula),
    "scummvm-dreamweb": ("com.annejan.scummvm", "DreamWeb (CD, with speech)", "Freeware (Creative Reality)",
                         scummvm("dreamweb-cd-uk-1.1.zip", "dreamweb")),
    "scummvm-soltys": ("com.annejan.scummvm", "Soltys", "Freeware (LK Avalon)",
                       scummvm("soltys-en-v1.0.zip", "soltys")),
    "scummvm-sfinx": ("com.annejan.scummvm", "Sfinx", "Freeware (LK Avalon)",
                      scummvm("sfinx-en-v1.1.zip", "sfinx", strip="sfinx-en-v1.1/")),
    "scummvm-got": ("com.annejan.scummvm", "God of Thunder", "Freeware (Adept Software)",
                    scummvm("gotfree.zip", "got")),
    "scummvm-griffon": ("com.annejan.scummvm", "The Griffon Legend", "Freeware (Syn9)",
                        scummvm("griffon-1.0.zip", "griffon")),
    "omf": ("com.github.sebastius.omf", "One Must Fall 2097: the game's data (freeware)",
            "Freeware (Diversions Entertainment, 1999), as distributed by the OpenOMF project; OpenOMF files MIT", omf),
    "freedos": ("com.github.sebastius.pc", "FreeDOS 1.4: the C: disk and the machine (needed)",
                "FreeDOS: GNU GPL and other free licences, sources at freedos.org", freedos),
    "pc-disk-d": ("com.github.sebastius.pc", "Empty D: disk for programs and games (504 MB on the card)",
                  "Blank FAT16 disk with a speaker test (tab5-pc, MIT)", pc_disk_d),
}


def build():
    OUT.mkdir(parents=True, exist_ok=True)
    index = []
    for pid, (slug, title, licence, files) in PACKAGES.items():
        path = OUT / f"{pid}.zip"
        seen = {}
        for name, data in files():  # two sources may bring the same name (a readme): keep both
            if name in seen and seen[name] != data:
                stem, dot, ext = name.rpartition(".")
                name = f"{stem}-2.{ext}" if dot else name + "-2"
            seen[name] = data
        entries = sorted(seen.items())
        with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
            for name, data in entries:
                info = zipfile.ZipInfo(name, date_time=(2026, 1, 1, 0, 0, 0))  # the same bytes every build
                info.compress_type = zipfile.ZIP_DEFLATED
                z.writestr(info, data)
        data = path.read_bytes()
        index.append({"id": pid, "app": slug, "title": title, "licence": licence,
                      "folder": entries[0][0].split("/")[0] + "/" + (entries[0][0].split("/")[1] + "/"
                                                                     if entries[0][0].startswith("scummvm/") else ""),
                      "url": RELEASE_URL + path.name, "file": path.name, "size": len(data),
                      "unpacked": sum(len(d) for _, d in entries), "files": len(entries),
                      "sha256": hashlib.sha256(data).hexdigest(), **PACKAGE_EXTRA.get(pid, {})})
        print(f"{path.name:28} {len(data) // 1024:8} KB  {len(entries):4} files  {title}")
    (OUT / "gamedata.json").write_text(json.dumps(index, indent=2) + "\n")
    return index


def upload(index):
    files = [str(OUT / p["file"]) for p in index]
    exists = subprocess.run(["gh", "release", "view", RELEASE_TAG, "-R", REPO], capture_output=True).returncode == 0
    if not exists:
        subprocess.run(["gh", "release", "create", RELEASE_TAG, "-R", REPO, "--title", "Game data",
                        "--notes", "Freely distributable game data for the web flasher and the launcher: "
                        "see tools/make_gamedata.py for each package's source and licence. Unpack a package "
                        "in the root of the SD card."], check=True)
    subprocess.run(["gh", "release", "upload", RELEASE_TAG, "-R", REPO, "--clobber", *files], check=True)


if __name__ == "__main__":
    idx = build()
    if "--upload" in sys.argv[1:]:
        upload(idx)
