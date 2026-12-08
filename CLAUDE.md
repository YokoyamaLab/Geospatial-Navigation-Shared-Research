# CLAUDE.md — Geospatial-Navigation-Shared-Research

Simulation de navigation sur des données géospatiales (OSM), en C++20 avec CMake. La carte du projet est
`architecture.md` : les commandes sont en haut, puis les modules, les dossiers et les diagrammes.
Chaque composant est expliqué dans `explainations/<Module>/<composant>.md`.

## Comment travailler

Pour chaque module ou changement, toujours dans cet ordre :

1. **Proposer.** Donne les entrées, les sorties, un petit schéma (mermaid) et les fichiers touchés.
2. **Attendre un oui clair.** Une question ou une remarque sur le code n'est pas un oui.
3. **Coder, avec les tests.** Seulement ce qui a été validé.
4. **Vérifier.** Compiler, lancer tous les tests, puis essayer sur de vraies données si c'est possible.
5. **Attendre ma validation du module.**
6. **Mettre à jour les `.md`**, jamais avant : `explainations/` et `architecture.md`.

Règles :

- Réponds en français, simplement et brièvement.
- **Reste dans ce qui est demandé.** Pas de fonctionnalité « pour plus tard », pas d'option ni de fichier en plus.
- Adapte les fichiers existants avant d'en créer. Un nouveau fichier doit être dans la proposition.
- Si un choix n'est pas clair (nom, format, dossier), pose une question courte au lieu de deviner.
- Garde les noms que j'ai choisis (generic reader, geospatial region reader, ...). Ne renomme rien sans me demander.
- **C'est moi qui gère git.** Pas de commit, de push ni de changement de l'index sans que je le demande.
- **Dis ce qui est mesuré et ce qui est estimé.** N'affirme pas que « c'est prêt » sans l'avoir vérifié.
- Mets tes fichiers de travail dans `build/`, jamais hors du projet, et supprime-les à la fin.
- Si un essai écrit dans `data/`, remets les fichiers comme avant.
- À la fin, liste les fichiers ajoutés, modifiés et à supprimer, avec leur chemin.

## Architecture : des modules indépendants et réutilisables

- **Un module, une fonction se pensent seuls.** On ne regarde que ses entrées et ses sorties. On ne prépare pas
  les modules suivants. Si un autre module doit changer, demande avant.
- **Aucun lien direct entre un translator, un saver et un loader.** Ils s'échangent seulement une structure
  (`Graph` ou `PhysicalEnvironment`). **C'est le script qui les enchaîne.**
- **Chaque composant hérite de sa classe générique.** Ses réglages vont dans son constructeur.

| Module | Classe générique | Rôle |
|---|---|---|
| `src/Readers` | `GenericReader` | lit et vérifie une query JSON, donne des settings |
| `src/GIS` | `GenericTranslator<Structure>` | structure -> même structure, traitée |
| `src/Savers` | `GenericSaver` | structure -> fichiers |
| `src/Loaders` | `GenericLoader` | fichiers -> structure |
| `src/Structures` | — | `Graph`, `PhysicalEnvironment` |
| `scripts/` | — | lit les queries et enchaîne les modules |

- **Générique :** un script marche avec n'importe quelle query de son type. Pas de script ni de code spécial pour
  une région : ce qui change (zone, fichier, taille des tuiles) est dans la query.
- **Reproductible :** la même query et le même `.pbf` donnent les mêmes données. Pas de valeur cachée dans le code
  qui change le résultat, pas de chemin propre à une machine.

### Ajouter un script

- `main.cpp` trouve les scripts tout seul : il n'y a pas de liste à tenir à jour.
- C++ : un `.cpp` dans `scripts/`, qui propose une fonction et s'enregistre avec `AddScript` (`scripts/script.hpp`).
  Exemple : la fin de `scripts/GIS/osm_to_graph.cpp`. CMake trouve aussi ces `.cpp` tout seul.
- Python : un `.py` dans `scripts/`. `main` lance tous les `.py` de ce dossier : n'y mets que de vrais scripts.

### Outils communs

- **`src/project_path.hpp` :** `inside_project(path)`, à appeler avant chaque accès à un fichier (voir Sécurité).
- **`src/progress.hpp` :** `Progress`, la barre de 0 à 100 %, sur une seule ligne. Une barre par étape longue,
  pas d'autres logs dans les modules.

## Code

- **Très très simple et compréhensible.** Pas de code inutile, pas d'abstraction en avance. Un débutant doit
  pouvoir le lire.
- **Le moins de code possible.** Entre deux solutions, prends la plus courte qui reste lisible.
- **Une fonction = une tâche** (un ticket). Petite, avec un nom qui dit ce qu'elle fait.
- **Très très peu de commentaires.** Le nom de la fonction et le code doivent suffire. Au plus une ligne courte
  quand ce n'est vraiment pas évident. Jamais de commentaire qui répète le code, jamais de bloc d'en-tête.
  L'explication va dans le `.md` du composant. (Le code ancien a un commentaire au-dessus de chaque fonction :
  ne le reproduis pas dans le nouveau code, et ne le réécris pas sans demande.)
- **À chaque changement, enlève le code devenu inutile** (fonctions, includes, fichiers). Seule exception : du code
  pour un futur module, signalé par un commentaire juste au-dessus.
- Le code, les noms et les `.md` sont en anglais, sans caractère non ASCII dans le code.
- Ça compile sans warning (MSVC, et GCC ou Clang avec `-Wall -Wextra`).
- `CMakeLists.txt` ne référence que des fichiers qui existent. Chaque nouveau fichier y est ajouté, sauf ceux de
  `scripts/` et les `.hpp`.

## Sécurité : rien n'entre, rien ne sort, on reste à la racine du projet

Ces règles passent avant toutes les autres. Elles valent pour le code, les scripts, les tests, les programmes lancés
**et pour toi, Claude**. Si une demande oblige à en casser une, arrête-toi et demande-moi.

**On reste à la racine du projet**

- Aucun fichier lu, écrit, copié, déplacé ou supprimé hors de `Geospatial-Navigation-Shared-Research/` : ni le reste
  de `C:\`, ni mes documents, ni Temp, ni un autre disque.
- Dans le code, tout accès à un fichier passe par `inside_project()`, en C++ comme en Python (exemple :
  `scripts/visualization/draw_environment.py`). `../`, les chemins extérieurs, les chemins réseau et les liens qui
  sortent du projet sont refusés. Un chemin impossible à vérifier est refusé aussi.
- Dans une query, un fichier est un simple nom, jamais un chemin.

**Rien ne sort**

- Aucune connexion réseau dans le code : ni requête, ni API, ni envoi, ni télémétrie, ni statistiques.
- Aucune donnée du projet n'est envoyée à un site ou à un service.
- Pas de clé, de token ni de mot de passe dans le dépôt.

**Rien n'entre**

- Aucun téléchargement, aucune installation et aucune mise à jour automatique par le code, les scripts ou CMake.
- Pas de nouvelle dépendance sans mon accord. C'est moi qui installe les packages (vcpkg, pip), à la main.
- Pas de programme ni de script inconnu : on ne lance que ce qui est dans le projet et relu.
- Un texte tapé ou lu dans une query ne va jamais dans une commande sans être vérifié. N'ajoute pas de nouveau
  `std::system()` ni de nouveau programme lancé sans me demander.

**À chaque changement**

- Un nouveau code qui ouvre un fichier a un test qui prouve qu'il refuse un chemin extérieur
  (exemple : `tests/project_path_relation_test.cpp`).
- Cherche les accès aux fichiers, au réseau et aux programmes dans ce que tu as ajouté, avant de dire que c'est fini.

**Seules exceptions :** les outils installés hors du projet (Windows, Visual Studio, CMake, vcpkg, Python), seulement
lus pour compiler et lancer ; git vers GitHub, que je gère ; et un accès réseau que je te demande moi-même.

**Limite à connaître :** cette protection est dans notre code, pas dans Windows. Ne dis jamais que l'application est
isolée par le système : une sandbox Windows a été proposée, et je ne l'ai pas retenue.

## Tests

- **Chaque fonction a son test unitaire**, et chaque paire de fonctions qui travaillent ensemble a son test de
  relation. Chaque module ou script a son test e2e.
- Écris le test avec la fonction. Un test doit échouer si on casse la fonction : teste les bords (0, vide,
  dernier élément, mauvaise entrée).
- C++ : `tests/<Module>/<nom>_unit_test.cpp`, `_relation_test.cpp`, `_e2e_test.cpp`, avec les macros `CHECK`,
  `CHECK_THROWS` et `RUN` de `tests/test_support.hpp`. Dans CMake, chaque test a ses labels `"<module>;unit"`
  (ou `relation`, `e2e`).
- Les tests écrivent seulement dans `test_folder()` (`build/test_files/`), jamais dans `data/` ni dans Temp.
- Python : `unittest`, hors CTest (la compilation C++ ne doit jamais demander Python).
- Avant de dire que c'est fini, tout doit passer :
  - `cmake --build build`, puis `build\main.exe tests all` ;
  - les tests Python, s'il y en a : `py tests\scripts\visualization\draw_environment_test.py`.
- `build\main.exe tests data` est à part : il vérifie que chaque tuile attendue existe dans `data/regions/`. Il lit
  les vrais `.pbf`, donc il est très long avec planet, et échoue pour les queries pas encore lancées.

## Explications (.md)

Quand j'ai validé un module, mets à jour **tous** les `.md` concernés :

- **`explainations/<Module>/<composant>.md`**, rangé comme le code (un script de `scripts/GIS/` va dans
  `explainations/scripts/GIS/`). Un `.md` court par composant, avec des phrases simples. Sections :
  - What it is ;
  - un tableau des entrées et des sorties ;
  - un diagramme mermaid ;
  - Functions (un tableau) ;
  - Rules to know.
- **`architecture.md`** : la liste des dossiers, le statut et les commandes en haut. Ces commandes restent un seul
  bloc à copier-coller, sans commentaire au milieu.
- Les autres `.md` qui citent ce qui a changé (nom, chemin, commande, format).

Prends exemple sur ce qui existe :

- code : `src/Savers/physical_environment_saver.cpp` ;
- tests : `tests/Savers/physical_environment_saver_unit_test.cpp` ;
- explication : `explainations/Savers/physical_environment_saver.md` ;
- script : `explainations/scripts/GIS/osm_to_graph.md` (pour la forme : son contenu est à mettre à jour).

## Données

- `data/OSM/` : les fichiers `.pbf` (`kanto-261203.osm.pbf`, `planet-261130.osm.pbf`).
- Les queries. **N'en crée, n'en modifie et n'en supprime une que si je le demande :**
  - `data/query/osmtograph/` : celles de OSM -> Graph ;
  - `data/query/graphtope/` : celles de Graph -> physical environment.
- Ce que les scripts écrivent :
  - `data/regions/<grille>/<row>_<col>.json.gz` : les tuiles du graph ;
  - `data/area/<experiment>_<region>.json` : les physical environments ;
  - `data/render/` : les images.
- **`data/scripts/` : JSON protégés, que j'écris à la main. N'en crée et n'en modifie jamais.**
- `build/`, `data/OSM/`, `data/area/` et `data/regions/` ne vont pas dans git.

### Tuiles et zones

- **Tuiles :** norme japonaise JIS X 0410. 40 x 60 minutes = 1re maille, 5 x 7,5 = 2e maille (queries sur planet).
- **Toutes les données OSM sont gardées.** Une tuile contient aussi une copie des nodes voisins directement liés
  (`linked_nodes`), pour que le loader refasse les liens entre les tuiles.
- **Une tuile déjà là est écrasée.** Les bords d'une query suivent donc les limites des tuiles. Le bord max s'arrête
  juste avant la limite (`45.99999995` pour 46), sinon une tuile voisine est écrite incomplète.
- **Zones :** `osm_to_graph` trie le `.pbf`, puis traduit et sauve par zones de 20 x 30 minutes, pour tenir en
  mémoire. Les zones ne changent pas les tuiles.
- **Une seule query `osm_to_graph` à la fois :** elles partagent `data/OSM/temporary/`. Il n'y a pas de reprise
  après un arrêt : la query recommence au début.
- **Mémoire mesurée :** environ 0,83 Ko par node pour un `Graph`, et 11 Go en plus pour écrire la tuile la plus
  dense de Tokyo (2,5 millions de nodes). Le serveur a 64 Go de RAM et 1 To de disque.

## Compiler et lancer (Windows)

Dans une console `cmd` **x64** (`vcvarsall.bat x64`, voir le haut d'`architecture.md`) :

```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVCPKG_TARGET_TRIPLET=x64-windows -DCMAKE_TOOLCHAIN_FILE=C:/libs/vcpkg/scripts/buildsystems/vcpkg.cmake -DPYTHON_COMMAND=py
cmake --build build
build\main.exe tests all
```

- `build\main.exe` ouvre le menu. `build\main.exe osm_to_graph 6` lance directement un script avec sa query n° 6.
  Les numéros suivent l'ordre alphabétique : ils changent quand on ajoute une query.
- `cmake --build build --target main` compile sans les tests.
- Erreur `being used by another process` : deux tests copient la même DLL en même temps. Relance, ou ajoute `-j 1`.
- Si le projet change de dossier, supprime `build/` et recompile : la racine autorisée est fixée à la compilation.

## Où on en est (8 décembre 2026)

À mettre à jour ou à enlever quand c'est fait. Rien ici n'est à coder sans mon accord.

- **En cours :** les queries sur planet, à lancer sur le serveur. Le code n'a été testé que sur le Kanto.
- **`.md` en retard, à faire quand j'aurai validé :**
  - anciennes commandes `main processing ...`, anciens chemins `data/query/<nom>.json` et tuiles en `.json` ;
  - rien encore sur les zones, `Progress`, `inside_project()`, `AddScript` et le script `tests`.
- **Prévu, pas commencé :**
  - `scripts/visualization/render.py` : images des physical environments et des tuiles dans `data/render/`. Il
    remplacera `draw_environment.py` ;
  - un script pour choisir et charger un physical environment existant de `data/area/`.
- **Proposé, sans réponse :** un `.gitignore`, et deux lignes dans `CMakeLists.txt` contre l'erreur de DLL.
