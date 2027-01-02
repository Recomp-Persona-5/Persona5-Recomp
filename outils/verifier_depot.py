#!/usr/bin/env python3
"""Refuse les fichiers du jeu, le code généré et les binaires parmi les fichiers suivis par git."""
import json
import os
import subprocess
import sys

EXTENSIONS = {".iso", ".bin", ".elf", ".self", ".sprx", ".cpk", ".pkg", ".sfo", ".rsxcap", ".rap", ".edat",
              ".usm", ".acb", ".awb", ".adx", ".hca", ".at3", ".pam", ".ppm", ".exe", ".dll", ".zip", ".7z"}
DOSSIERS = {"game", "input", "hdd0", "hdd1", "gamedata", "ps3_game", "recompiled", "jobs", "logs"}
ENTETES = {b"\x7fELF": "ELF", b"SCE\0": "SELF", b"CPK ": "CPK", b"\0PSF": "SFO", b"\x7fPKG": "PKG",
           b"CRID": "USM", b"MZ": "programme Windows"}
TAILLE_MAX = 2 * 1024 * 1024


def defaut(chemin, debut, taille):
    """La raison de refuser ce fichier, ou None."""
    parties = chemin.lower().split("/")
    if os.path.splitext(parties[-1])[1] in EXTENSIONS:
        return "extension interdite"
    if DOSSIERS & set(parties[:-1]):
        return "dossier réservé au jeu ou au code généré"
    for entete, nom in ENTETES.items():
        if debut.startswith(entete):
            return "contenu " + nom
    if taille > TAILLE_MAX:
        return "plus de 2 Mo"
    return None


def main():
    racine = subprocess.check_output(["git", "rev-parse", "--show-toplevel"], text=True, encoding="utf-8").strip()
    fichiers = subprocess.check_output(["git", "ls-files", "-z"], cwd=racine).decode("utf-8").split("\0")
    erreurs = 0
    for f in filter(None, fichiers):
        p = os.path.join(racine, f)
        if not os.path.isfile(p):
            continue
        with open(p, "rb") as h:
            raison = defaut(f, h.read(4), os.path.getsize(p))
        if raison:
            print(f"{f} : {raison}")
            erreurs += 1
    # Sans ce nom, RecompLauncher garderait le jeu compilé par la version précédente.
    with open(os.path.join(racine, "lanceur", "VERSION.txt"), encoding="utf-8") as h:
        temoin = "version-%s.txt" % h.read().strip()
    with open(os.path.join(racine, "recomplauncher.json"), encoding="utf-8") as h:
        if "{data}/jeu/" + temoin not in json.load(h)["prepare"]["done"]:
            print(f"recomplauncher.json : {temoin} manque dans prepare.done")
            erreurs += 1
    print(f"{erreurs} problème(s)" if erreurs else "Dépôt propre")
    return 1 if erreurs else 0


if __name__ == "__main__":
    sys.exit(main())
