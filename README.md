# ProMedia Studio

<p align="center"><img src="src/resources/promedia.png" width="128" alt="Icône ProMedia Studio"></p>

**Régie multicam, mixage audio et diffusion en direct.**
Fondateur et auteur : **Josué Mumbuku Mpewa**

C++17 · Qt 6.8 · CMake · encodage via ffmpeg · licence MIT

## Fonctionnalités

| Domaine | Détail |
|---|---|
| **Régie** | Écrans **APERÇU (PVW)** et **PROGRAMME (PGM)**, transitions : coupure, fondu, volets, glissements |
| **Multicam** | De **1 à 16 caméras**, mur de vignettes avec niveaux audio, scène « MULTIVUE » en grille, audio lié à chaque caméra (l'audio suit la vidéo) |
| **Sources** | Capture d'écran, capture de fenêtre, webcams / DroidCam / caméras virtuelles, images, vidéos, texte, couleur |
| **Scènes & calques** | Plusieurs scènes, superposition, déplacement / redimensionnement / rotation à la souris |
| **Filtres vidéo** | Correction colorimétrique, **fond vert (chroma key)**, recadrage, miroir |
| **Audio** | Mixeur multi-sources, volume, muet, décalage de synchronisation, vumètres, balance, **porte de bruit**, **compresseur** |
| **Journal / Habillage** | Bandeau titre animé, **déroulement** de sujets, bandeau défilant, « EN DIRECT », horloge, logo |
| **Enregistrement** | MKV (recommandé) ou MP4 |
| **Streaming** | RTMP / RTMPS et SRT, enregistrement et diffusion simultanés |
| **Encodeurs** | x264 (CPU), NVENC, QSV, AMF, VideoToolbox |
| **Plugins** | Nouvelles sources, filtres et actions de menu (voir `docs/PLUGINS.md`) |
| **Accessibilité** | Contraste élevé, taille d'interface jusqu'à 175 %, raccourcis clavier, infobulles |

## Installation (Windows)

1. Télécharge **`ProMediaStudio-Setup-x.y.z.exe`** (page *Releases* du dépôt, ou artefact `ProMediaStudio-Setup` de l'onglet *Actions*).
2. Double-clique dessus et suis l'assistant. Laisse cochée l'option **Télécharger ffmpeg** : il est nécessaire pour enregistrer et diffuser.
3. Lance **ProMedia Studio** depuis le menu Démarrer ou le Bureau.

> Windows peut afficher « Windows a protégé votre ordinateur » car le programme n'est pas signé numériquement : clique sur *Informations complémentaires*, puis *Exécuter quand même*.

## Raccourcis

| Touche | Action |
|---|---|
| `1` … `9`, `0` | Mettre la caméra n° 1…10 en aperçu |
| `Espace` | Transition aperçu → programme |
| `Ctrl + Entrée` | Coupure immédiate |
| `Ctrl + R` | Démarrer / arrêter l'enregistrement |
| Double-clic (vignette ou scène) | Envoyer directement à l'antenne |

## Compiler

Prérequis : **CMake ≥ 3.21**, un compilateur C++17, **Qt ≥ 6.8** (Widgets, Multimedia, Network) et **ffmpeg** à l'exécution.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/bin/ProMediaStudio
```

Sous Windows : Visual Studio 2022 + Qt 6.8 (MSVC), puis `windeployqt build/bin/ProMediaStudio.exe`.
L'installateur est construit avec **Inno Setup** (`installer/ProMediaStudio.iss`), automatiquement par GitHub Actions.

## Architecture

```
src/
├─ core/      Modèle : Source, Filter, Scene, Project (JSON), Compositor, Switcher (régie), Overlay (habillage)
├─ sources/   Sources intégrées
├─ filters/   Filtres intégrés
├─ audio/     Canaux (conversion, synchro, balance, gate, compresseur) et mixeur temps réel
├─ output/    FfmpegOutput : encodage, fichier, réseau
├─ plugin/    Interface et chargeur de plugins
├─ ui/        Interface Qt Widgets
└─ resources/ Icône
plugins/example_plugin/   Plugin modèle
installer/                Script d'installation Windows
tests/                    Tests QtTest
```

## Limites connues

- **Son du bureau** : Qt n'offre pas de capture « loopback » universelle (Linux : « Monitor of… » ; Windows : « Mixage stéréo » ou câble audio virtuel).
- **Rendu CPU** : avec beaucoup de caméras HD, réduis leur résolution (640×480 ou 1280×720).
- **Clé de stream** stockée en clair dans les réglages utilisateur.
- Pas encore de macOS (compilation officielle), de transitions personnalisées ni de lecture de séquences automatiques.

## Licence

MIT — voir `LICENSE`. © 2026 Josué Mumbuku Mpewa.
