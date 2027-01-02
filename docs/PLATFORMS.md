# Platforms / Plateformes

**English** · [Français](#français)

| Platform | State | Why |
|---|---|---|
| Windows 10 and 11 | available, in beta | |
| Steam Deck and Linux | experimental | the Windows game, run by Proton; not tried on a real machine yet |
| Mac | not available | see [below](#mac) |
| Android | not available | see [below](#android) |

The only official downloads are on the [releases page](https://github.com/Recomp-Persona-5/Persona5-Recomp/releases). A file for Mac or Android that carries this project's name does not come from us.

## Steam Deck and Linux

The installation still needs a Windows PC, once.

1. Install the game on Windows, then copy the whole `travail/jeu` folder to the Steam Deck or the Linux PC.
2. Put [`LANCER.sh`](../lanceur/LANCER.sh) in that folder.
3. In Steam, install **Proton Experimental** (Library, Tools).
4. On the Steam Deck, switch to desktop mode. Open a terminal in the folder and type:

```bash
bash LANCER.sh
```

`LANCER.sh` uses umu-launcher if you have it, then the newest Proton of Steam, then Wine. It reads `REGLAGES.txt`, as on Windows. On a Steam Deck, start with `P5_FPS=30` and `RSX_SCALE=1`.

When you close the game, it writes `rapport_fps.txt`. Whether it works or not, share it on [issue 11](https://github.com/Recomp-Persona-5/Persona5-Recomp/issues/11). If it does not start, add `logs/run1.log`.

## Mac

The toolkit can draw with Metal, but the port itself still needs Windows for its settings menu, frame pacing and shader preparation, and the installer is a Windows script. These parts have to be rewritten and tested on a Mac. Nobody on the team has tested one.

## Android

The toolkit does not support Android, and the game was built for PC processors so far. A phone also needs its own controls, sound and file handling. It is a project of its own, after the Linux and Mac versions.

## Help

Code is welcome, above all for Linux: [open an issue](https://github.com/Recomp-Persona-5/Persona5-Recomp/issues) first, to say what you are taking on.

## Français

| Plateforme | État | Pourquoi |
|---|---|---|
| Windows 10 et 11 | disponible, en bêta | |
| Steam Deck et Linux | expérimental | le jeu Windows, lancé par Proton ; pas encore essayé sur une vraie machine |
| Mac | pas disponible | voir plus bas |
| Android | pas disponible | voir plus bas |

Les seuls téléchargements officiels sont sur la [page des versions](https://github.com/Recomp-Persona-5/Persona5-Recomp/releases). Un fichier pour Mac ou Android qui porte le nom de ce projet ne vient pas de nous.

### Steam Deck et Linux

L'installation demande encore un PC Windows, une seule fois.

1. Installez le jeu sous Windows, puis copiez tout le dossier `travail/jeu` sur le Steam Deck ou le PC Linux.
2. Mettez [`LANCER.sh`](../lanceur/LANCER.sh) dans ce dossier.
3. Dans Steam, installez **Proton Experimental** (Bibliothèque, Outils).
4. Sur le Steam Deck, passez en mode bureau. Ouvrez un terminal dans le dossier et tapez :

```bash
bash LANCER.sh
```

`LANCER.sh` prend umu-launcher s'il est là, sinon le Proton le plus récent de Steam, sinon Wine. Il lit `REGLAGES.txt`, comme sous Windows. Sur un Steam Deck, commencez avec `P5_FPS=30` et `RSX_SCALE=1`.

À la fermeture du jeu, il écrit `rapport_fps.txt`. Que ça marche ou non, partagez-le dans l'[issue 11](https://github.com/Recomp-Persona-5/Persona5-Recomp/issues/11). Si le jeu ne démarre pas, ajoutez `logs/run1.log`.

### Mac

Le toolkit sait dessiner avec Metal, mais le portage a encore besoin de Windows pour son menu de réglages, le rythme des images et la préparation des shaders, et l'installateur est un script Windows. Il faut réécrire ces parties et les essayer sur un Mac. Personne dans l'équipe ne l'a fait.

### Android

Le toolkit ne gère pas Android, et le jeu n'a été compilé que pour des processeurs de PC. Un téléphone demande aussi ses propres commandes, son et gestion des fichiers. C'est un projet à part entière, après Linux et Mac.

### Aider

Le code est bienvenu, surtout pour Linux : [ouvrez d'abord une issue](https://github.com/Recomp-Persona-5/Persona5-Recomp/issues) pour dire ce que vous prenez.
