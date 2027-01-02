# FPS by PC / FPS selon le PC

**English** · [Français](#français)

## Results

| PC | Memory | Scene | Resolution | FPS limit | FPS |
|---|---|---|---|---|---|
| Ryzen 7 9700X, RTX 5060 Ti | not noted | Main menu | not noted | none | 94 to 110 |
| Ryzen 7 9700X, RTX 5060 Ti | not noted | Tokyo (Yongen-Jaya) | not noted | none | 84 to 107 |
| Ryzen 5 5500, RX 7600 | not noted | Main menu | not noted | none | 85 to 92 |
| Ryzen 5 5500, RX 7600 | not noted | First palace | not noted | none | 90 |
| Ryzen 5 5500, RX 7600 | not noted | Tokyo (Yongen-Jaya) | not noted | none | 54 to 89 |
| Intel U300 laptop, Intel UHD Graphics | 7.5 GB | Main menu | 720p | 30 | 30 |

"FPS limit" matters: with a limit of 30, 30 is the best possible result. The last line covers the main menu only; towns and fights are not measured on that PC yet.

### What players say

| PC | Memory | Version | Comment |
|---|---|---|---|
| Core i5-8400, GTX 1070, Windows 10 | 16 GB | beta 6 | "Tourne très bien" (runs very well), no FPS given |

From an anonymous review on [RecompLauncher](https://recomplauncher.com/game/persona5-recomp).

## Measure yours

1. Play, go to the place you want to measure and stay there for one minute.
2. Close the game from that place: **F1**, then the last line of the menu.
3. In `travail\jeu`, open `RAPPORT_FPS.bat` and type where you were.
4. The report is copied. Paste it [here](https://github.com/Recomp-Persona-5/Persona5-Recomp/issues/new?template=fps.yml).

The report holds your processor, graphics card, memory, Windows edition, settings and FPS. It has no name, no folder path and no game data. Nothing is sent unless you paste it yourself.

`RAPPORT_FPS.bat` comes with beta 8 and later. With beta 7, copy `RAPPORT_FPS.bat` and `RAPPORT_FPS.ps1` from the [lanceur](../lanceur) folder into `travail\jeu`.

## With Claude, Codex or Antigravity

Open the folder that holds `travail` in your assistant, play for a few minutes, close the game, then paste this:

```text
Measure my FPS in Persona 5 Recomp.
1. Ask me which place in the game I was in during the last minute.
2. In travail\jeu, run: powershell -ExecutionPolicy Bypass -File RAPPORT_FPS.ps1 -SansQuestion -Scene "<my answer>"
3. Show me rapport_fps.txt and explain it in two sentences: is it smooth, and which setting should I change?
Do not change any file. Do not upload or share anything: I will paste the report myself.
Never send the logs folder or any game file.
```

## Français

Le tableau est [plus haut](#results). « FPS limit » est la limite réglée dans le jeu : avec une limite de 30, le meilleur résultat possible est 30.

### Mesurer chez vous

1. Jouez, allez à l'endroit à mesurer et restez-y une minute.
2. Fermez le jeu depuis cet endroit : **F1**, puis « Quitter le jeu ».
3. Dans `travail\jeu`, ouvrez `RAPPORT_FPS.bat` et écrivez où vous étiez.
4. Le rapport est copié. Collez-le [ici](https://github.com/Recomp-Persona-5/Persona5-Recomp/issues/new?template=fps.yml).

Le rapport contient le processeur, la carte graphique, la mémoire, l'édition de Windows, les réglages et les FPS. Il ne contient ni nom, ni chemin de dossier, ni donnée du jeu. Rien n'est envoyé tant que vous ne le collez pas vous-même.

`RAPPORT_FPS.bat` est fourni à partir de la bêta 8. Avec la bêta 7, copiez `RAPPORT_FPS.bat` et `RAPPORT_FPS.ps1` du dossier [lanceur](../lanceur) dans `travail\jeu`.

### Avec Claude, Codex ou Antigravity

Ouvrez le dossier qui contient `travail` dans votre assistant, jouez quelques minutes, fermez le jeu, puis collez ceci :

```text
Mesure mes FPS dans Persona 5 Recomp.
1. Demande-moi où j'étais dans le jeu pendant la dernière minute.
2. Dans travail\jeu, lance : powershell -ExecutionPolicy Bypass -File RAPPORT_FPS.ps1 -SansQuestion -Scene "<ma réponse>"
3. Montre-moi rapport_fps.txt et explique-le en deux phrases : est-ce fluide, et quel réglage changer ?
Ne modifie aucun fichier. N'envoie et ne partage rien : je collerai le rapport moi-même.
N'envoie jamais le dossier logs ni un fichier du jeu.
```
