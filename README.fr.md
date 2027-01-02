<p align="center"><a href="https://recomp-persona-5.github.io/fr/"><img src="https://cdn2.steamgriddb.com/hero_thumb/d346c2bc24a74cc35bc7c84444da4925.jpg" alt="Persona 5 Recomp" width="100%" /></a></p>

<p align="center">
  <img src="https://cdn2.steamgriddb.com/thumb/1266ec139fca80cab1939250958861b0.jpg" alt="Jaquette de Persona 5" width="230" />
  <br /><sub>Visuels © ATLUS / SEGA. Bannière mise en ligne par <a href="https://www.steamgriddb.com/hero/16019">SirNinja</a>, jaquette par <a href="https://www.steamgriddb.com/grid/81216">Sapphyrre</a>, sur SteamGridDB.</sub>
</p>

<p align="center"><b>Persona 5 (PS3) en jeu Windows natif, sans émulateur.</b></p>

<p align="center"><a href="https://recomp-persona-5.github.io/fr/">Site</a> · <a href="README.md">English</a> · <b>Français</b></p>

<p align="center">
  <a href="#acheter-les-jeux-officiels">Acheter les jeux</a> ·
  <a href="#installation">Installation</a> ·
  <a href="#plateformes">Plateformes</a> ·
  <a href="#où-en-est-le-jeu">Où en est le jeu</a> ·
  <a href="#touches">Touches</a> ·
  <a href="#réglages">Réglages</a> ·
  <a href="#sauvegardes">Sauvegardes</a> ·
  <a href="#ça-ne-marche-pas">Ça ne marche pas</a>
</p>

<p align="center">
  <a href="https://github.com/Recomp-Persona-5/Persona5-Recomp/releases"><img src="https://img.shields.io/badge/T%C3%A9l%C3%A9charger-versions-d8101c?style=for-the-badge&amp;labelColor=111111" alt="Télécharger" /></a>
  <a href="docs/PLATFORMS.md#français"><img src="https://img.shields.io/badge/Windows-b%C3%AAta-d8101c?style=for-the-badge&amp;labelColor=111111" alt="Windows" /></a>
  <a href="docs/PLATFORMS.md#français"><img src="https://img.shields.io/badge/Steam%20Deck%20%7C%20Linux-exp%C3%A9rimental-777777?style=for-the-badge&amp;labelColor=111111" alt="Steam Deck, Linux" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/licence-MIT-ffffff?style=for-the-badge&amp;labelColor=111111" alt="Licence MIT" /></a>
</p>

<p align="center">
  <a href="https://recomplauncher.com/game/persona5-recomp"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Disponible sur RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>
</p>

Le code PS3 du jeu est converti en C++, puis compilé pour Windows. Le rendu passe par Direct3D 12.

Le jeu n'est pas fourni : il vous faut votre propre disque européen (`BLES02247`). Les autres versions ne sont pas prises en charge.

Projet de fans non officiel, sans lien avec ATLUS, SEGA ou Sony : voir les [mentions légales](docs/LEGAL.md#français).

## Acheter les jeux officiels

Si Persona 5 vous plaît, soutenez ses créateurs. **Persona 5 Royal existe en français** : [prix du jour et boutiques sur Le Grimoire du Cœur](https://personalegrimoireducoeur.fr/jeux/persona-5-royal-fr/), le site de fans de chenetulipe.

| Jeu | Support | Boutique officielle |
|---|---|---|
| Persona 5 Royal | PC | [Steam](https://store.steampowered.com/app/1687950/Persona_5_Royal/) |
| Persona 5 Royal | PS4, PS5 | [PlayStation Store](https://store.playstation.com/fr-fr/concept/10002771) |
| Persona 5 Royal | Xbox, PC | [Xbox](https://www.xbox.com/fr-FR/games/store/p/9NZDHXL9SJJ8) |
| Persona 5 Royal | Nintendo Switch | [Nintendo](https://www.nintendo.com/fr-fr/Jeux/Jeux-a-telecharger-sur-Nintendo-Switch/Persona-5-Royal-2232781.html) |
| Persona 5 | PS4 | [PlayStation Store](https://store.playstation.com/fr-fr/product/EP4062-CUSA06638_00-PERSONA512345678) |

Vérifié le 2 janvier 2027. Ces versions ne marchent pas avec ce projet, qui lit seulement le disque PS3. Persona 5 sur PS4 n'est pas en français.

## Installation

Il vous faut :

- Windows 10 ou 11 en 64 bits, avec un processeur AVX2 et une carte graphique Direct3D 12
- 40 Go libres, en plus de l'ISO
- l'ISO **déchiffrée** de votre disque

1. Téléchargez `Persona5Recomp-...-Windows-x64.zip` dans les [versions](https://github.com/Recomp-Persona-5/Persona5-Recomp/releases).
2. Décompressez-le dans un dossier au chemin court, par exemple `D:\P5`.
3. Ouvrez `Persona5Recomp-Launcher.exe`, cliquez sur **Installer** et choisissez votre ISO.
4. Une fois l'installation finie, cliquez sur **Jouer**.

Le jeu se trouve aussi sur [RecompLauncher](https://recomplauncher.com/game/persona5-recomp), qui le télécharge et le tient à jour.

Le programme n'est pas signé : Windows peut demander de confirmer, avec « Informations complémentaires » puis « Exécuter quand même ».

Le jeu est compilé sur votre PC, à partir de votre disque : comptez de 15 minutes à plus d'une heure. Les outils (environ 1 Go) sont téléchargés tout seuls. Rien n'est installé dans Windows, tout reste dans le dossier `travail`. Après une mise à jour, recommencez l'étape 3 avec le même ISO, sinon l'ancien jeu reste en place. En cas de coupure, recommencez l'étape 3 : l'installation reprend.

Au premier lancement, le jeu installe ses données (4,7 Go) : l'écran peut rester noir quelques minutes.

<details>
<summary>Sans le lanceur, depuis le dépôt</summary>

Il faut aussi [Git](https://git-scm.com/download/win).

```powershell
git clone https://github.com/Recomp-Persona-5/Persona5-Recomp
cd Persona5-Recomp
powershell -ExecutionPolicy Bypass -File installer.ps1 -Iso "D:\Persona 5.iso"
```

Pour jouer, ouvrez `travail\jeu\LANCER.bat`.

</details>

## Plateformes

| Plateforme | État |
|---|---|
| Windows 10 et 11 | disponible, en bêta |
| Steam Deck et Linux | expérimental avec Proton, pas encore essayé sur une vraie machine |
| Mac | pas disponible |
| Android | pas disponible |

Comment essayer, et ce qui manque : [Plateformes](docs/PLATFORMS.md#français). Un fichier pour Mac ou Android qui porte le nom de ce projet ne vient pas de nous.

## Où en est le jeu

L'intro, les menus et le début du jeu tournent. Personne ne l'a encore fini : attendez-vous à des bugs, et gardez plusieurs sauvegardes.

Le jeu tourne à 60 FPS, à la vitesse de la PS3. Si votre PC ne tient pas 60 FPS, le jeu ralentit : choisissez alors 30 dans le menu F1, puis relancez le jeu. Le tableau donne les FPS sans limite, pour voir la marge.

| Scène | Ryzen 5 5500, RX 7600 | Ryzen 7 9700X, RTX 5060 Ti |
|---|---|---|
| Menu principal | 85 à 92 FPS | 94 à 110 FPS |
| Palais du début | 90 FPS | pas testé |
| Tokyo (Yongen-Jaya) | 54 à 89 FPS | 84 à 107 FPS |

Les autres PC, et comment mesurer et partager vos FPS : [FPS selon le PC](docs/FPS.md#français).

La suite est dans [Avancement](docs/AVANCEMENT.md).

## Touches

| Manette PS3 | Clavier |
|---|---|
| Croix, rond, carré, triangle | Z, X, A, S |
| Croix directionnelle et stick gauche | flèches |
| Stick droit (caméra) | I, J, K, L |
| L1, R1 | Q, W |
| L2, R2 | 1, 2 |
| Start, Select | Entrée, Tab |

| Touche | Effet |
|---|---|
| F1 ou M, ou L3 + R3 à la manette | menu des réglages |
| F3 | affiche ou cache les FPS |
| F11 | plein écran ou fenêtre |
| Échap deux fois de suite | ferme le jeu, sans sauvegarder |

Le jeu lit les manettes Xbox, PlayStation et Switch, et la plupart des autres, en USB ou en Bluetooth. Le clavier marche toujours à côté. Fermez DS4Windows s'il tourne : il n'est plus nécessaire.

Une manette inconnue reçoit une disposition courante, qui peut être fausse. Dans ce cas, ajoutez sa ligne à `travail\jeu\gamecontrollerdb.txt`, ou ouvrez une issue avec le nom de la manette, affiché en bas du menu F1.

## Trophées

Le menu F1 montre les 49 trophées du jeu, et une notification s'affiche quand vous en obtenez un. Depuis RecompLauncher, ils comptent aussi comme succès, sauf le platine. Ils sont gardés dans `travail\jeu\gamedata\trophies`.

## Réglages

Appuyez sur **F1** (ou **M**, si F1 règle le son sur votre portable) pendant le jeu : résolution jusqu'à la 4K, plein écran, 30 ou 60 FPS, synchro verticale, lissage des contours, volume, vibrations, compteur de FPS, logos au démarrage. Les choix sont gardés dans `travail\jeu\REGLAGES.txt`. Seuls les FPS et les logos attendent le prochain lancement. Relancer l'installateur ne touche pas à vos réglages.

Les autres variables, pour les développeurs, sont dans [Déboguer](docs/DEBOGUER.md).

## Sauvegardes

Elles sont dans `travail\jeu\hdd0\home\00000001\savedata`. Copiez ce dossier avant de changer de version.

## Ça ne marche pas

- **L'ISO est refusée :** elle est sans doute encore chiffrée. Il faut la déchiffrer avec la clé de votre disque.
- **L'installation s'arrête :** relancez-la, elle reprend.
- **Le jeu plante :** ouvrez une [issue](https://github.com/Recomp-Persona-5/Persona5-Recomp/issues) avec votre carte graphique, l'endroit du plantage et les fichiers du dossier `travail\jeu\logs`. N'envoyez aucun fichier du jeu.

## Participer

- [Reprendre le projet de A à Z](docs/REPRISE.md)
- [Reconstruire le projet à la main](docs/RECONSTRUIRE.md), sous Windows ou Linux
- [Déboguer, outils et pièges connus](docs/DEBOGUER.md)

Le code du port est dans `port/`, les corrections du toolkit dans `patches/`.

## Crédits et licence

- [Gappy05](https://github.com/Gappy05) : porteur du projet
- [chenetulipe](https://github.com/chenetulipe) : compilation Windows et installateur
- Claude (Anthropic) : code et corrections
- [ps3recomp-ce](https://github.com/dysasm/ps3recomp-ce) : toolkit de recompilation, licence MIT, Copyright (c) 2026 Ned Heller / sp00nznet and the ps3recomp-ce Contributors
- [SDL](https://github.com/libsdl-org/SDL) et [SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB) : manettes, licence zlib
- [Persona2-PSP-Recomp](https://github.com/Saumayd/Persona2-PSP-Recomp) : inspiration pour la présentation

Le code de ce dépôt est sous [licence MIT](LICENSE). Persona 5, sa jaquette et ses personnages appartiennent à ATLUS et SEGA. Ce projet n'est lié ni à l'un ni à l'autre : voir les [mentions légales](docs/LEGAL.md#français).
