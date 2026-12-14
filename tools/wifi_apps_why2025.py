#!/usr/bin/env python3
"""Put apps on the SD card of a WHY2025 badge over WiFi instead of BadgeLink (fast for big binaries).

1. Stages every app (as park_apps_why2025.py would put it in /sd/apps/<slug>/) into .wifi_apps/ in the repository.
2. Over BadgeLink (the badge must be in the launcher): deletes, in /sd/apps/<slug>/ of the apps named only, the
   files that will be replaced: the executable, metadata.json and any file whose size differs. SD Fetch never
   overwrites a file, so these have to go first. Nothing else on the card is touched.
3. Writes /sd/fetch/fetch.txt with a line for every staged file (an existing one is saved as fetch.txt.old first).
SD Fetch itself is parked over BadgeLink instead, so the app that does the downloading stays on the card.

Then run tools/serve_files.py .wifi_apps on this computer and start SD Fetch on the badge.

Usage: wifi_apps_why2025.py <this computer's address on the badge's network> [slug ...]   (default: all built)
       --data <folder>   also fetch every file under <folder> to the same path on the card, e.g. a folder
                         holding cnc/... ends up in /sd/cnc/...; files already on the card are left alone.
                         Bigger files go last, so the small ones are there first.
"""
import json
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile
import urllib.parse

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import park_apps_why2025 as park  # noqa: E402

BL = str(ROOT / "tools/badgelink-why.sh")
OUT = ROOT / ".wifi_apps"
FETCH = "com.github.sebastius.fetch"
PORT = 8000
ENV = {**os.environ, "BADGELINK_ACTIVE": "1"}


def bl(*args, check=True):
    for _ in range(4):
        r = subprocess.run([BL, *args], env=ENV, capture_output=True, text=True)
        if r.returncode == 0 or not check:
            return r
    raise SystemExit(f"BadgeLink failed: {' '.join(args)}\n{r.stdout}{r.stderr}")


def remote_size(path):
    r = bl("fs", "stat", path, check=False)
    if r.returncode != 0:
        return None
    for line in r.stdout.splitlines():
        if line.strip().startswith("Size:"):
            return int(line.split(":")[1])
    return None


def main(host, slugs, data=None):
    slugs = slugs or [s for s, (f, b, _) in park.APPS.items() if (ROOT / f / b).exists()]
    shutil.rmtree(OUT, ignore_errors=True)
    staged = {}
    for slug in slugs:
        folder, binary, extra = park.APPS[slug]
        d = OUT / "apps" / slug
        d.mkdir(parents=True)
        staged[slug] = park.stage(slug, folder, binary, extra, d)
    print(f"staged {len(slugs)} apps in {OUT}")

    subprocess.run([BL, "fs", "list", "/sd"], capture_output=True)  # switch the badge into BadgeLink mode
    lines = []
    for slug, names in staged.items():
        if slug == FETCH:
            continue
        meta = json.loads((OUT / "apps" / slug / "metadata.json").read_text())
        exe  = meta["application"][0]["executable"]
        for name in names:
            remote = f"/sd/apps/{slug}/{name}"
            size = remote_size(remote)
            local = (OUT / "apps" / slug / name).stat().st_size
            if size is not None and (size != local or name in ("metadata.json", exe)):
                bl("fs", "delete", remote)
                print(f"deleted {remote}")
            lines.append(f"http://{host}:{PORT}/apps/{slug}/{name} /apps/{slug}/{name}")

    if data is not None:
        files = sorted((p for p in data.rglob("*") if p.is_file()), key=lambda p: p.stat().st_size)
        for p in files:
            rel = p.relative_to(data).as_posix()
            dest = OUT / "data" / rel
            dest.parent.mkdir(parents=True, exist_ok=True)
            os.link(p.resolve(), dest)
            q = urllib.parse.quote(rel)  # a space would end the line's URL or path; SD Fetch decodes %XX
            lines.append(f"http://{host}:{PORT}/data/{q} /{q}")
        print(f"data: {len(files)} files from {data}")

    if FETCH in staged:
        park.main([FETCH])

    with tempfile.TemporaryDirectory() as tmp:
        if bl("fs", "stat", "/sd/fetch", check=False).returncode != 0:
            bl("fs", "mkdir", "/sd/fetch")
        if remote_size("/sd/fetch/fetch.txt") is not None:
            old = pathlib.Path(tmp) / "old.txt"
            bl("fs", "download", "/sd/fetch/fetch.txt", str(old))
            if remote_size("/sd/fetch/fetch.txt.old") is not None:
                bl("fs", "delete", "/sd/fetch/fetch.txt.old")
            bl("fs", "upload", "/sd/fetch/fetch.txt.old", str(old))
            bl("fs", "delete", "/sd/fetch/fetch.txt")
        txt = pathlib.Path(tmp) / "fetch.txt"
        txt.write_text("# apps for the launcher, from wifi_apps_why2025.py\n" + "\n".join(lines) + "\n")
        bl("fs", "upload", "/sd/fetch/fetch.txt", str(txt))
    total = sum(p.stat().st_size for p in OUT.rglob("*") if p.is_file())
    print(f"/sd/fetch/fetch.txt: {len(lines)} files, {total // (1024 * 1024)} MB")
    print(f"now: tools/serve_files.py {OUT.relative_to(ROOT)} {PORT}   and start SD Fetch on the badge")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    args, data = sys.argv[2:], None
    if "--data" in args:
        i = args.index("--data")
        data = pathlib.Path(args[i + 1])
        del args[i:i + 2]
    main(sys.argv[1], args, data)
