# CLAUDE.md — Geospatial-Navigation-Shared-Research

Simulation de navigation sur des données géospatiales (OSM), en C++20 avec CMake. La carte du projet est
`architecture.md` : les commandes sont en haut, puis les modules, les dossiers et les diagrammes.
Chaque composant est expliqué dans `explainations/<Module>/<composant>.md`.

## Comment travailler

- Réponds en français, simplement et brièvement.
- **Reste dans ce qui est demandé.** Pas de fonctionnalité « pour plus tard », pas d'option en plus.
- **Un module, une fonction se pensent seuls.** On ne regarde que ses entrées et ses sorties. On ne cherche
  pas à faire tout le système, ni à préparer les modules suivants. Si un autre module doit changer, demande avant.
- **Avant de coder,** donne les entrées et les sorties, et un petit schéma (mermaid), puis attends mon accord.
- Si un choix n'est pas clair (nom, format, dossier), pose une question courte au lieu de deviner.
- Garde les noms que j'ai choisis (generic reader, geospatial region reader, ...). Ne renomme rien sans me demander.
- **Ne commit pas, ne push pas** sans que je le demande.
- **Ne crée ni ne modifie jamais de JSON dans `data/scripts/`** : ce sont des fichiers protégés que j'écris à la
  main. Ne crée une query de `data/query/` que si je la demande.
- À la fin, liste les fichiers ajoutés, modifiés et à supprimer, avec leur chemin.

## Code

- **Très très simple et compréhensible.** Pas de code inutile, pas d'abstraction en avance. Un débutant doit
  pouvoir le lire.
- **Une fonction = une tâche** (un ticket). Petite, avec un nom qui dit ce qu'elle fait.
- **Très très peu de commentaires.** Le nom de la fonction et le code doivent suffire. Au plus une ligne courte
  quand ce n'est vraiment pas évident. Jamais de commentaire qui répète le code, jamais de bloc d'en-tête.
  L'explication va dans le `.md` du composant. (Le code ancien a un commentaire au-dessus de chaque fonction :
  ne le reproduis pas dans le nouveau code, et ne le réécris pas sans demande.)
- **Classes génériques :** `GenericReader`, `GenericSaver`, `GenericLoader`, `GenericTranslator<Structure>`.
  Chaque reader, saver, loader ou translator hérite de sa classe générique. Les structures sont `Graph` et
  `PhysicalEnvironment`.
- Le code, les noms et les `.md` sont en anglais, sans caractère non ASCII dans le code.
- Ça compile sans warning (MSVC, et GCC ou Clang avec `-Wall -Wextra`).
- `CMakeLists.txt` ne référence que des fichiers qui existent. Chaque nouveau fichier y est ajouté.

## Tests

- **Chaque fonction a son test unitaire**, et chaque paire de fonctions qui travaillent ensemble a son test de
  relation. Chaque module ou script a son test e2e.
- Écris le test avec la fonction. Un test doit échouer si on casse la fonction : teste les bords (0, vide,
  dernier élément, mauvaise entrée).
- C++ : `tests/<Module>/<nom>_unit_test.cpp`, `_relation_test.cpp`, `_e2e_test.cpp`, avec les macros `CHECK`,
  `CHECK_THROWS` et `RUN` de `tests/test_support.hpp`. Dans CMake, chaque test a ses labels `"<module>;unit"`
  (ou `relation`, `e2e`).
- Python : `unittest`, hors CTest (la compilation C++ ne doit jamais demander Python).
- Avant de dire que c'est fini : `cmake --build build`, puis `build\main.exe tests all` (ou le choix 4 du menu),
  et les tests Python s'il y en a. Tout doit passer.

## Explications (.md)

- Un `.md` court par composant, dans `explainations/<Module>/`, avec des phrases simples. Sections :
  - What it is ;
  - un tableau des entrées et des sorties ;
  - un diagramme mermaid ;
  - Functions (un tableau) ;
  - Rules to know.
- Prends exemple sur ce qui existe :
  - code : `src/Savers/physical_environment_saver.cpp` ;
  - tests : `tests/Savers/physical_environment_saver_unit_test.cpp` ;
  - explication : `explainations/Savers/physical_environment_saver.md` ;
  - script : `explainations/scripts/GIS/osm_to_graph.md`.
- Quand un composant est ajouté, mets à jour `architecture.md` : la liste des dossiers, le statut et les commandes en haut.

## Données

- `data/OSM/` : les fichiers `.pbf` (par exemple `kanto-261203.osm.pbf`).
- Les queries :
  - `data/query/osmtograph/` : celles de OSM -> Graph ;
  - `data/query/graphtope/` : celles de Graph -> physical environment.
- Ce que les scripts écrivent :
  - `data/regions/<grille>/<row>_<col>.json` : les tuiles du graph ;
  - `data/area/<experiment>_<region>.json` : les physical environments ;
  - `data/render/` : les images.
- `data/scripts/` : JSON protégés, à ne jamais toucher.

## Compiler (Windows)

Dans une console x64 (`vcvarsall.bat x64`, voir le haut d'`architecture.md`) :

```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVCPKG_TARGET_TRIPLET=x64-windows -DCMAKE_TOOLCHAIN_FILE=C:/libs/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build
build\main.exe tests all
```
