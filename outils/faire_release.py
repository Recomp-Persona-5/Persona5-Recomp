#!/usr/bin/env python3
"""Fabrique Persona5Recomp-<version>-Windows-x64.zip : lanceur, installateur, code du port et toolkit déjà corrigé.

    python3 outils/faire_release.py v0.1.0-beta.1 sortie/

Aucun code du jeu n'y entre : le joueur compile le jeu chez lui, à partir de son disque. Il faut git et MinGW-w64
(x86_64-w64-mingw32-gcc). Lancé par .github/workflows/release.yml à chaque étiquette v*.
"""
import os
import re
import subprocess
import sys
import tempfile
import zipfile

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GARDES = ("installer.ps1", "patches/", "recomplauncher.json", "README.md", "README.fr.md", "LICENSE", "port/", "outils/", "lanceur/",
          "docs/")
INUTILES_TOOLKIT = ("docs/", "tests/", "templates/", "packaging/", ".github/")


def git(*a, dossier=RACINE):
    return subprocess.check_output(["git", "-C", dossier, *a])


def main():
    version, sortie = sys.argv[1], os.path.abspath(sys.argv[2])
    with open(os.path.join(RACINE, "lanceur", "VERSION.txt"), encoding="utf-8") as f:
        prevue = "v" + f.read().strip()
    if version.startswith("v") and version != prevue:
        sys.exit(f"{version} demandée, mais lanceur/VERSION.txt dit {prevue}")
    os.makedirs(sortie, exist_ok=True)
    nom = f"Persona5Recomp-{version}-Windows-x64"
    with open(os.path.join(RACINE, "installer.ps1"), encoding="utf-8-sig") as f:
        script = f.read()
    url, commit = re.search(r"Toolkit = @\{ Url = '(.+?)'; Commit = '([0-9a-f]{40})'", script).groups()
    with tempfile.TemporaryDirectory() as tmp, \
            zipfile.ZipFile(os.path.join(sortie, nom + ".zip"), "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        tk = os.path.join(tmp, "tk")
        subprocess.check_call(["git", "init", "-q", tk])
        git("fetch", "-q", "--depth", "1", url, commit, dossier=tk)
        git("checkout", "-q", "FETCH_HEAD", dossier=tk)
        git("apply", "--ignore-whitespace", os.path.join(RACINE, "patches", "ps3recomp-ce.patch"), dossier=tk)
        git("add", "-A", dossier=tk)
        for f in git("ls-files", "-z", dossier=tk).decode().split("\0"):
            if f and not f.startswith(INUTILES_TOOLKIT):
                z.write(os.path.join(tk, f), f"{nom}/ps3recomp-ce/{f}")

        exe = os.path.join(tmp, "l.exe")
        subprocess.check_call(["x86_64-w64-mingw32-gcc", "-O2", "-municode", "-mwindows", "-static", "-s",
                               "-finput-charset=UTF-8", os.path.join(RACINE, "lanceur", "src", "lanceur.c"), "-o", exe,
                               "-lcomdlg32", "-lshell32", "-lgdi32"])
        z.write(exe, f"{nom}/Persona5Recomp-Launcher.exe")
        for f in git("ls-files", "-z").decode().split("\0"):
            if not f or not f.startswith(GARDES):
                continue
            with open(os.path.join(RACINE, f), "rb") as h:
                d = h.read()
            if f.endswith((".bat", ".ps1", ".txt")) and not f.endswith("CMakeLists.txt"):
                d = d.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")   # cmd.exe rate des étiquettes sans CRLF
            z.writestr(f"{nom}/{f}", d)
    print(os.path.join(sortie, nom + ".zip"))


if __name__ == "__main__":
    main()
