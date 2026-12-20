# Pendu(view)

Jeu du Pendu moderne et classique développé en C++ avec **SDL 3** et **SDL3_ttf** (branche `SDL3`).
Compatible **Linux** et **Windows** (MinGW-w64), ainsi que les environnements de développement comme **CLion**.
La version SDL 1.2 reste disponible sur la branche `master`.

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
- **Moteur Audio SDL 3 natif** (flux audio `SDL_AudioStream`) : aucun composant propriétaire externe requis (ni FMOD, ni dépendances non libres).
- **Rendu SDL 3** (`SDL_Renderer`, présentation logique avec bandes noires) : fenêtre redimensionnable, plein écran (F11 / Alt+Entrée) et saisie de texte UTF-8 native.
- **Version affichée** dans le menu principal : numéro de version de l'application et version de SDL utilisée.

## Compilation

### Prérequis

- **CMake** (>= 3.21)
- **Compilateur C++17** (GCC ou Clang ; MinGW-w64 sous Windows)
- **SDL 3** (>= 3.2) et **SDL3_ttf** (>= 3.2)

### Sous Linux (Ubuntu / Debian)

SDL 3 et SDL3_ttf doivent être installés (paquets de votre distribution s'ils existent, sinon compilés
depuis les sources, voir `.github/workflows/build.yml` pour un exemple). Si leur préfixe d'installation n'est
pas standard, ajoutez `-DCMAKE_PREFIX_PATH=/chemin/vers/sdl3`.

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/pendu
```

### Sous Windows (CLion / MinGW-w64)

1. Ouvrez le dossier du projet dans **CLion** (toolchain MinGW).
2. Au premier chargement, CMake télécharge automatiquement les SDK officiels SDL 3 et SDL3_ttf
   (versions et empreintes SHA-256 fixées dans `CMakeLists.txt`). Si SDL 3 est déjà installé, il est utilisé à la place.
3. Lancez la cible `pendu` : les DLL SDL sont copiées à côté de l'exécutable.

### Sous Windows (MinGW-w64 via MSYS2)

```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/pendu.exe
```

### Version

La version affichée dans le menu se règle avec `-DPENDU_VERSION=x.y.z` (par défaut `1.0`). Les releases GitHub
de cette branche sont créées par les tags `sdl3-vX.Y` : la version du tag est utilisée pour l'application et l'installeur.

## Structure du Projet

```
Hangman_SDL/
├── .github/workflows/       # Intégration continue (CI/CD Linux & Windows)
├── assets/                  # Ressources libres de droits (images, sons, polices, données)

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
