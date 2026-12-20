# Pendu(view)

Jeu du Pendu moderne et classique développé en C++ avec SDL 1.2 et SDL_ttf.
Compatible **Linux**, **Windows** (MSVC / MinGW-w64) et les environnements de développement comme **CLion**.

## Fonctionnalités

- **Gestion native UTF-8** : Prise en charge complète de la langue française avec accents (É, È, Ê, À, Ç, Ô, etc.), comptage précis de lettres et correspondance intelligente (folding d'accents).
- **Modes de jeu complets** :
  - **Campagne classique** : Enchaînement de mots, gestion de série et de score. Le joueur dispose de 3 vies : chaque mot perdu en coûte une, et la campagne s'arrête quand elles sont épuisées.
  - **Multijoueur (2 à 4 joueurs)** : Saisie de mot secret masqué au clavier et devinettes à tour de rôle.
  - **Défis** : Défi 15 mots, Défi 5 mots parfaits, Contre-la-montre (2 minutes).
  - **Tableau des scores** : Classement top 10 par mode avec saisie de pseudo.
  - **Salle des trophées** : Système d'exploits avec étoiles d'or.
- **Ressources 100% libres de droits** :
  - Polices sous licence libre : *Bebas Neue* (SIL OFL 1.1) et *DejaVu Sans* (Bitstream Vera / Domaine public).
  - Graphismes et dessins du pendu générés spécifiquement pour le projet.
  - Effets sonores générés en ondes mathématiques pures (WAV standard 16-bit).
- **Moteur Audio SDL 1.2 natif** : Aucun composant propriétaire externe requis (ni FMOD, ni dépendances non libres).

## Compilation

### Prérequis

- **CMake** (>= 3.16)
- **Compilateur C++17** (GCC, Clang ou MSVC)
- **SDL 1.2** (`libsdl1.2-dev`)
- **SDL_ttf 2.0** (`libsdl-ttf2.0-dev`)

### Sous Linux (Ubuntu / Debian)

```bash
sudo apt-get update
sudo apt-get install -y libsdl1.2-dev libsdl-ttf2.0-dev cmake ninja-build g++

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/pendu
```

### Sous Windows (CLion / Visual Studio / MSVC)

1. Ouvrez le dossier du projet dans **CLion** ou Visual Studio.
2. CMake détecte automatiquement la configuration et les bibliothèques SDL 1.2 fournies dans `cmake/sdl12`.
3. Lancez la cible `pendu`.

### Sous Windows (MinGW-w64 via MSYS2)

MSYS2 ne fournit plus SDL_ttf pour SDL 1.2 : CMake utilise alors les bibliothèques SDL 1.2 fournies dans `cmake/sdl12`.

```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/pendu.exe
```

### Version

La version affichée dans le menu se règle avec `-DPENDU_VERSION=x.y.z` (par défaut `1.0`). Les releases GitHub
de cette branche sont créées par les tags `vX.Y` : la version du tag est utilisée pour l'application et l'installeur.

## Structure du Projet

```
Hangman_SDL/
├── .github/workflows/       # Intégration continue (CI/CD Linux & Windows)
├── assets/                  # Ressources libres de droits (images, sons, polices, données)
├── cmake/                   # Outils CMake et bibliothèques SDL 1.2 Windows
├── innosetup/               # Script d'installation Inno Setup
├── source/                  # Code source réorganisé et modulaire
│   ├── main.cpp             # Point d'entrée et menu principal
│   ├── game.cpp/.h          # Logique de jeu (Campagne & Défis)
│   ├── multiplayer.cpp/.h   # Mode Multijoueur
│   ├── challenges.cpp/.h    # Sélection des défis
│   ├── scores.cpp/.h        # Gestion et affichage des classements
│   ├── trophies.cpp/.h      # Salle des trophées
│   ├── renderer.cpp/.h      # Affichage graphique et rendu UTF-8
│   ├── assets.cpp/.h        # Résolution des chemins et cache
│   ├── audio.cpp/.h         # Moteur audio SDL natif (effets sonores WAV)
│   └── utf8_utils.cpp/.h    # Manipulation et normalisation UTF-8
├── CMakeLists.txt           # Configuration CMake multiplateforme
├── LICENSE                  # Licence MIT
├── OFL.txt                  # Licence SIL Open Font License
└── README.md
```

## Licence

- Code : Licence MIT (Copyright (c) 2014-2026 Rémi Fache)
- Polices : SIL Open Font License 1.1 / Bitstream Vera License
- Audio & Images : Domaine public / CC0
