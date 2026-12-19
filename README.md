# SpaceShooter 2D

<img src="old/spaceshooter.webp">

## Contexte

J'ai réalisé ce jeu 2D de type ***SpaceShooter*** pour apprendre les bases des langages C et C++, ainsi qu'à utiliser vcpkg dans Visual Studio Code avec l'extension CMake. Le projet a ensuite été étendu dans le cadre du Master 2 ISICG avec un module d'apprentissage par renforcement profond (Deep Q-Learning).

## Commandes

Les boutons de la souris permettent au joueur de tirer et les touches **Z, Q, S, D** permettent de se déplacer.

Pour mettre le jeu en pause, il faut appuyer sur **ECHAP** pour la version bureau et **E** pour la version web.

## Joueur

Le joueur est un petit vaisseau spatial qui apparaît au centre de l'écran au début de la partie. Il dispose de 3 vies affichées en haut à gauche et d'un score affiché en haut à droite.

## Types d'ennemis

Il existe 3 types d'astéroïdes qui rapportent tous 20 points lors de leur destruction :

- **Rocheux** : ce sont les astéroïdes de base.
- **Métalliques** : plus clairs que les astéroïdes rocheux, ils ont une chance d'apparaître avec un morceau de métal qui leur confère une protection contre le premier projectile rencontré.
- **Glaciaux** : ralentissent le joueur pendant 5 secondes s'ils le touchent.

## Bibliothèques utilisées

- **Jeu C++** : SDL2, SDL2_ttf, SDL2_image
- **Module IA** : pybind11, TensorFlow / Keras, NumPy, TensorBoard

## Structure du code

Ce projet ayant été réalisé sur plusieurs années et réécrit dans différents langages, plusieurs parties du code ont été restructurées au fil du temps.

### 1. Version C

Pour la version C, il n'existait que quelques fichiers compilés directement avec `gcc` dans un terminal :

- `main.c` : appelait la logique principale du jeu ;
- `Game.c` : regroupait toutes les actions et les entités (joueur, projectiles, astéroïdes...), ainsi que les fonctions utilitaires (rendu de texte, génération aléatoire...) ;
- `joueur.c` : représentait le joueur ;
- `asteroid.c` : représentait les différents types d'astéroïdes.

### 2. Version C++ (finale)

Passer au C++ m'a permis de revoir la structure globale du projet, d'utiliser CMake et vcpkg pour gérer les dépendances et la compilation, ainsi que d'ajouter une version web grâce à **Emscripten** ([disponible ici](https://valentin-ledur.github.io/valentin-ledur/spaceshooter/launch.html)).

L'architecture est passée d'une structure monolithique à un système de ***managers*** séparant les responsabilités :

- `PlayerManager` : gère les **actions relatives au joueur** ;
- `EnemyManager` : gère la **génération et le déplacement des astéroïdes** ;
- `UIManager` : gère les **éléments des menus (`start`, `play`, `game_over` et `pause`)** ;
- `ProjectileManager` : gère **la création et le déplacement des projectiles du joueur** ;
- `Game` : **orchestre l'ensemble des managers et gère les collisions entre entités** (ainsi que l'interface avec Python en mode IA) ;
- `Utils` : regroupe les fonctions utilitaires (création de textures, génération aléatoire, etc.).

## Compilation du jeu

Commencez par cloner le projet :

```bash
git clone [https://github.com/Valentin-Ledur/SpaceShooter.git](https://github.com/Valentin-Ledur/SpaceShooter.git)
cd SpaceShooter
```

Assurez-vous d'avoir installé **CMake**, **Ninja** et **vcpkg** (avec la variable d'environnement `VCPKG_ROOT` configurée), ainsi qu'**Emscripten** et la variable `EMSDK` si vous souhaitez compiler pour le Web.

### Visual Studio Code

Pour compiler via l'interface de Visual Studio Code, installez l'extension **CMake Tools** et lancez Visual Studio Code depuis un terminal ayant accès au compilateur ciblé (MSVC pour Windows, GCC/Clang pour Linux ou Emscripten pour le Web), puis sélectionnez le preset souhaité.

### CMake Windows

```bash
cmake --preset windows
cmake --build build_windows
```

### CMake Linux

```bash
cmake --preset linux
cmake --build build_linux
```

### CMake Emscripten (Web)

```bash
cmake --preset web
cmake --build build_web
```

## Intelligence Artificielle (Deep Q-Learning)

Le projet intègre un module d'apprentissage par renforcement profond permettant d'entraîner un agent autonome à jouer à **SpaceShooter 2D**. Le moteur C++ est exposé à Python via **pybind11** (`SpaceShooter_IA`) et piloté par un réseau **Double DQN multi-têtes** (une branche dédiée au déplacement et une branche dédiée au tir) implémenté avec **TensorFlow / Keras**.

### Structure du dossier `python/`

- `python/model.py` : architecture du réseau neuronal (MLP à 54 entrées et 2 sorties de 9 actions) et conversion des actions vers le moteur C++.
- `python/main.py` : script d'entraînement (Experience Replay, Double DQN, mise à jour douce du réseau cible et suivi TensorBoard).
- `python/test.py` : script de démonstration visuelle et d'évaluation quantitative (modèle entraîné ou baseline aléatoire).
- `python/best_ai_model.keras` : poids du meilleur modèle entraîné.

### Installation des dépendances Python

Depuis la racine du projet, créez un environnement virtuel puis installez les paquets nécessaires (Linux avec GPU NVIDIA recommandé) :

```bash
python3 -m venv .venv
source .venv/bin/activate
pip install "tensorflow[and-cuda]" tensorboard numpy
```

*(Pour une exécution sur CPU uniquement, remplacez `"tensorflow[and-cuda]"` par `tensorflow`.)*

### Compilation du module Python (`SpaceShooter_IA`)

Les presets CMake activent automatiquement l'option `PYTHON` ainsi que la feature vcpkg `python` afin de générer le module `SpaceShooter_IA` :

- **Linux (recommandé pour l'entraînement GPU) :**

```bash
cmake --preset linux-python-AI
cmake --build build_linux_AI
```

- **Windows :**

```bash
cmake --preset windows-python-AI
cmake --build build_windows_AI
```

### Entraînement de l'IA (`main.py`)

Lancez l'entraînement depuis la racine du dépôt (la fenêtre SDL reste masquée pour maximiser la vitesse de simulation) :

```bash
python python/main.py
```

Les poids du modèle sont sauvegardés périodiquement et les métriques d'entraînement (pertes, récompenses, score classique du jeu, temps de survie) sont enregistrées dans `logs/spaceshooter/`.

Pour visualiser les courbes d'apprentissage dans TensorBoard :

```bash
tensorboard --logdir logs/spaceshooter/
```

Puis ouvrez `http://localhost:6006/` dans votre navigateur.

### Démonstration et évaluation (`test.py`)

Exécutez les commandes suivantes depuis la **racine du projet** (nécessaire pour charger les textures du dossier `data/`) :

- **Démonstration visuelle (voir le meilleur modèle jouer) :**

```bash
python python/test.py --mode model --episodes 3 --render
```

- **Reproduire l'évaluation quantitative du modèle (30 épisodes, sans affichage) :**

```bash
python python/test.py --mode model --episodes 30
```

- **Reproduire l'évaluation de la baseline aléatoire (30 épisodes) :**

```bash
python python/test.py --mode random --episodes 30
```

- **Tester un fichier de poids spécifique :**

```bash
python python/test.py --mode model --model python/ai_model.keras --episodes 10 --render
```
