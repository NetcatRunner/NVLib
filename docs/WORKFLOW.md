# Workflow de NVLib : de la première issue à la v1.0

Ce guide décrit comment NVLib est développé, du choix d'une tâche jusqu'à la publication d'une version.
Il suit les pratiques des bibliothèques C++ open source (fmt, spdlog, Catch2…), simplifiées pour un projet tenu par une ou deux personnes.

---

## 1. Vue d'ensemble

### Les six objets et leurs liens

| Objet | Ce que c'est | Exemple |
|---|---|---|
| **Milestone** | Une version planifiée : la liste de ce qu'elle contiendra | `NVLib v0.2.0` |
| **Issue** | Une tâche précise : un bug, une fonction, un réglage | #12 « Add String::split() » |
| **Branche** | L'endroit où l'on code une issue, sans toucher à `main` | `feat/string/split` |
| **Pull request (PR)** | La demande d'intégrer la branche dans `main`, vérifiée par la CI | « feat(string): add split() » |
| **Tag** | Une étiquette fixe sur un commit de `main` : « ce commit est la version X » | `v0.2.0` |
| **Release** | La page GitHub publiée à partir d'un tag, avec les notes de version | « NVLib 0.2.0 » |

Ils s'enchaînent toujours dans le même ordre :

```
Milestone v0.2.0
 ├── Issue #12 ──► branche feat/string/split      ──► PR #13 ──► squash merge dans main
 ├── Issue #14 ──► branche fix/string/join-empty  ──► PR #15 ──► squash merge dans main
 └── Issue #16 ──► ...
                                                   │
                     milestone à 100 % ────────────┘
                                                   ▼
                     PR « chore(release): v0.2.0 » ──► tag v0.2.0 ──► Release GitHub
```

### Les règles d'or

1. **`main` est toujours vert et livrable.** On ne pousse jamais directement dessus, tout passe par une PR.
2. **Une issue = une branche = une PR.** Une PR fait une seule chose, et elle est petite.
3. **Tout ce qu'on fera existe sous forme d'issue.** Une idée sans issue est une idée oubliée.
4. **La PR est fusionnée en squash.** Son titre en Conventional Commit devient l'unique commit sur `main`.
5. **Chaque changement visible par un utilisateur a sa ligne dans `CHANGELOG.md`**, sous `## [Unreleased]`.
6. **Un tag ne bouge jamais.** Une version publiée est définitive : une erreur se corrige avec la version suivante.

---

## 2. Planifier la route vers la v1.0

### Ce que veut dire 1.0

Avant `1.0.0`, l'API peut changer à chaque version mineure. À partir de `1.0.0`, tu promets aux utilisateurs que leur code continuera de compiler jusqu'à la `2.0.0`.
**La v1.0 n'est donc pas « quand il y a beaucoup de fonctions », mais « quand l'API est assez réfléchie pour être figée ».**

### Découper en milestones

Chaque version `0.x` apporte un thème cohérent. Par exemple :

| Milestone | Objectif |
|---|---|
| `v0.1.0` | Module String de base (join, split, trim, case) + première release |
| `v0.2.0` | Un deuxième module (ex. Maths) |
| `v0.3.0` | Un troisième module |
| `v0.x.0` | … |
| `v1.0.0` | Revue complète de l'API, documentation, plateformes testées : on fige |

**Ne crée que les milestones de l'étape en cours**, jusqu'à la prochaine version majeure : la suite reste dans [ROADMAP.md](ROADMAP.md). Le titre est toujours `NVLib vX.Y.Z`.

```bash
gh api repos/NetcatRunner/NVLib/milestones \
  -f title="NVLib v0.1.0" \
  -f description="String module (join, split, trim, case) + first release" \
  -f due_on="2026-12-31T23:59:59Z"
```

Mets une date réaliste. Si tu es en retard, il vaut mieux repousser la date ou sortir une fonction du milestone que de retarder la release indéfiniment.

---

## 3. Écrire une issue

Une bonne issue est assez précise pour qu'on sache quand elle est terminée.

```markdown
Titre : Add String::split()

## Besoin
Découper une chaîne selon un séparateur, sans copier les morceaux.

## API proposée
std::vector<std::string_view> split(std::string_view text, std::string_view separator);

## Critères d'acceptation
- [ ] split("a,b,c", ",") donne {"a", "b", "c"}
- [ ] Une chaîne vide donne un vecteur vide
- [ ] Séparateur vide : comportement documenté
- [ ] Tests + entrée dans le CHANGELOG
```

```bash
gh issue create --title "Add String::split()" \
  --label enhancement --label module:string --milestone "NVLib v0.1.0"
```

**Taille idéale :** entre une demi-journée et deux jours de travail. Au-delà, découpe-la en plusieurs issues.

---

## 4. Le cycle quotidien : de l'issue au merge

### Étape 1 : partir d'un `main` à jour

```bash
git switch main
git pull --ff-only
git fetch --prune            # nettoie les branches supprimées sur GitHub
```

### Étape 2 : créer la branche

Le nom suit le format **`<type>/<module>/<sujet>`**, tout en minuscules, avec des tirets entre les mots :

- **`<type>`** est le même que celui du commit : `feat`, `fix`, `refactor`, `test`, `docs`, `build`, `ci`, `chore`.
- **`<module>`** est le même que le *scope* du titre de la PR : `feat/string/split` donne `feat(string): add split()`.
- **`<sujet>`** décrit en deux ou trois mots ce que fait la branche.

**Les modules possibles :**

| `<module>` | Ce qu'il couvre |
|---|---|
| `string`, `maths`, `hash`, `system`, `filesystem`, `utility`, `memory`, `encoding`, `uuid`, `unicode`, … | Un module de la lib : son dossier `modules/<Module>/` (headers, sources, tests, exemples, `CMakeLists.txt`, `README.md`) |
| `core` | Le module Core (`Version`), dont dépend chaque module |
| `cmake` | Le `CMakeLists.txt` racine, `modules/CMakeLists.txt` (la liste des modules), `cmake/`, `CMakePresets.json`, `vcpkg.json` |
| `github` | `.github/` : CI, templates |
| `repo` | Docs et fichiers à la racine : README, CONTRIBUTING, `docs/`, `.clang-*` |
| `release` | Les PR de release uniquement |

**Exemples :**

| Type | Usage | Exemple de branche | Titre de la PR |
|---|---|---|---|
| `feat` | Nouvelle fonctionnalité | `feat/string/split` | `feat(string): add split()` |
| `fix` | Correction de bug | `fix/string/join-empty-separator` | `fix(string): handle an empty separator in join()` |
| `refactor` | Restructuration sans changement de comportement | `refactor/string/join-ranges` | `refactor(string): accept any range in join()` |
| `test` | Tests uniquement | `test/core/version` | `test(core): cover buildDescription()` |
| `docs` | Documentation | `docs/repo/readme-install` | `docs(repo): explain find_package install` |
| `build` | CMake, presets, vcpkg | `build/cmake/clang-preset` | `build(cmake): add clang presets` |
| `ci` | GitHub Actions | `ci/github/codeql` | `ci(github): add CodeQL analysis` |
| `chore` | Maintenance, releases | `chore/release/v0.1.0` | `chore(release): v0.1.0` |

> ⚠️ **Ne crée jamais de branche qui porte le nom d'un dossier**, comme `feat/string` seul. Git range les branches comme des fichiers : si `feat/string` existe, `feat/string/split` devient impossible (`fatal: cannot lock ref`), et inversement.
> Il n'y a de toute façon pas de branche par module : chaque fonction va directement dans `main` par sa propre PR, et c'est le milestone qui regroupe le travail d'une version.

```bash
git switch -c feat/string/split
```

### Étape 3 : coder

- Le header va dans `modules/String/include/NVLib/String/`, l'implémentation dans `modules/String/src/`, les tests dans `modules/String/tests/`, et un exemple dans `modules/String/examples/`. Un nouveau header s'ajoute au header du module, `String.hpp`. Chaque nouveau `.cpp` s'ajoute, dans l'ordre alphabétique, au `CMakeLists.txt` de son dossier : la source à `src/CMakeLists.txt`, le test à `tests/CMakeLists.txt`, l'exemple à `examples/CMakeLists.txt`.
- Commite aussi souvent que tu veux : ces commits seront fusionnés en un seul au merge. Ils peuvent donc être des étapes (`wip`, `add tests`…).
- Ajoute la ligne dans le CHANGELOG :
  ```markdown
  ## [Unreleased]

  ### Added

  - `NVLib::String::split()`: splits a string on a separator, without copies.
  ```
  Les catégories de *Keep a Changelog* : `Added`, `Changed`, `Deprecated`, `Removed`, `Fixed`, `Security`.

### Étape 4 : vérifier en local

```bash
cmake --workflow --preset debug     # toujours
cmake --workflow --preset shared    # si tu as ajouté une fonction publique (vérifie NVLIB_<MODULE>_API)
cmake --workflow --preset asan      # si tu manipules mémoire, pointeurs, indices
```

### Étape 5 : pousser et ouvrir la PR

```bash
git push -u origin feat/string/split
gh pr create --title "feat(string): add split()" --body "Closes #12"
```

Ou plus simplement `gh pr create`, puis remplis le template.

- **Le titre suit Conventional Commits :** `type(module): description à l'impératif`, en anglais et sans point final. Il devient le commit sur `main`.
- **`Closes #12` dans la description** fermera l'issue automatiquement au merge.
- **Si la PR n'est pas finie,** ouvre-la avec `gh pr create --draft` : la CI tourne, mais le merge est impossible.

### Étape 6 : CI et relecture

1. Attends que tous les jobs soient verts (`gh pr checks --watch`) : les 4 `Build & Test (preset)` que le ruleset de `main` exige, puis `Consumers (static|shared)` (un projet client via `find_package` et FetchContent).
2. **Relis ton propre diff sur GitHub** (onglet *Files changed*). On y repère des oublis qu'on ne voit pas dans l'éditeur : un debug resté en place, un fichier ajouté par erreur, une doc qui manque.
3. Coche la checklist du template.

### Étape 7 : merger et nettoyer

```bash
gh pr merge --squash --delete-branch
git switch main && git pull --ff-only
```

Le résultat :
- un commit `feat(string): add split() (#13)` sur `main` ;
- l'issue #12 fermée ;
- la branche supprimée ;
- le milestone qui avance.

---

## 5. Les cas particuliers

### `main` a avancé pendant que tu codais

```bash
git fetch origin
git rebase origin/main
cmake --workflow --preset debug
git push --force-with-lease     # sur TA branche uniquement : jamais sur main
```

### Une PR qui casse l'API (breaking change)

- Ajoute le label `breaking-change`.
- Mets un `!` dans le titre : `feat(string)!: return string_view from split()`.
- Dans le CHANGELOG, ajoute la ligne sous `### Changed` ou `### Removed`, et explique comment migrer.
- Avant 1.0, c'est permis dans une version mineure. Après 1.0, il faut une version majeure.

### Un bug urgent dans une version publiée

1. Crée une issue avec le label `bug`, et un milestone de patch (`v0.2.1`).
2. Fais une branche `fix/<module>/<sujet>` depuis `main`, une PR, puis le merge, comme d'habitude.
3. Publie tout de suite la release de patch (section 6), sans attendre le milestone suivant.

### Abandonner une piste

Ferme la PR avec un commentaire qui explique pourquoi, et supprime la branche. L'issue reste ouverte, ou se ferme avec le label `wontfix`.

---

## 6. Publier une version : tag et release

On publie **quand toutes les issues du milestone sont fermées**. Les issues non terminées passent au milestone suivant : on ne retarde pas une release pour une fonction.

### Étape 1 : la PR de release

```bash
git switch main && git pull --ff-only
git switch -c chore/release/v0.1.0
```

Modifie ces fichiers :

1. **`CMakeLists.txt` :** `VERSION 0.1.0` dans `project()`.
2. **`vcpkg.json` :** `"version-semver": "0.1.0"`.
3. **`CHANGELOG.md` :** renomme `## [Unreleased]` en version datée, et recrée une section vide au-dessus :
   ```markdown
   ## [Unreleased]

   ## [0.1.0] - 2026-12-20

   ### Added
   - ...
   ```
   Ajoute aussi le lien de la version, tout en bas du fichier.
4. **Le numéro de version dans les docs :** `README.md` (`GIT_TAG`, `find_package`), `docs/ROADMAP.md` (tableau « Released »), `modules/Core/README.md`, `modules/String/examples/JoinExample.cpp` et `tests/FetchContent/CMakeLists.txt`.

```bash
git commit -am "chore(release): v0.1.0"
git push -u origin chore/release/v0.1.0
gh pr create --title "chore(release): v0.1.0" --body "Release of the v0.1.0 milestone."
# CI verte, puis :
gh pr merge --squash --delete-branch
```

### Étape 2 : le tag

Le tag se pose sur le commit de release, **une fois qu'il est dans `main`** :

```bash
git switch main && git pull --ff-only
git log --oneline -1                     # doit afficher "chore(release): v0.1.0 (#NN)"
git tag -a v0.1.0 -m "NVLib 0.1.0"
git push origin v0.1.0
```

Utilise toujours un tag **annoté** (`-a`) : il garde l'auteur, la date et un message. Le nom est toujours `v` suivi de la version.

### Étape 3 : la release GitHub

```bash
gh release create v0.1.0 --title "NVLib 0.1.0" --generate-notes
```

`--generate-notes` liste les PR fusionnées depuis la version précédente. Ajoute en haut, dans l'interface GitHub, un résumé de deux ou trois lignes et un lien vers le CHANGELOG.

### Étape 4 : fermer le milestone et ouvrir le suivant

```bash
gh api repos/NetcatRunner/NVLib/milestones --jq '.[] | "\(.number) \(.title)"'   # trouver son numéro
gh api -X PATCH repos/NetcatRunner/NVLib/milestones/<numéro> -f state=closed
```

Ensuite, crée le milestone suivant s'il n'existe pas encore.

---

## 7. Choisir le numéro de version (SemVer)

Le format est `MAJEUR.MINEUR.CORRECTIF`.

| Changement | Avant 1.0 | Après 1.0 |
|---|---|---|
| Correction de bug, sans changement d'API | `0.3.0` → `0.3.1` | `1.2.0` → `1.2.1` |
| Nouvelle fonction, compatible | `0.3.1` → `0.4.0` | `1.2.1` → `1.3.0` |
| API modifiée ou supprimée (breaking) | `0.4.0` → `0.5.0` | `1.3.0` → `2.0.0` |

Pour une bibliothèque, l'**ABI** compte aussi en build partagé. Changer la taille d'une classe publique ou la signature d'une fonction exportée oblige les utilisateurs à recompiler : c'est un changement cassant, même si leur code compile toujours.

---

## 8. Passer en v1.0

### La checklist du milestone `v1.0.0`

C'est un milestone comme les autres, mais ses issues portent sur la qualité, pas sur des fonctions :

- [ ] **Revue de l'API, module par module :** noms cohérents, `[[nodiscard]]`, `noexcept`, `NVLIB_<MODULE>_API`, pas de détail d'implémentation exposé.
- [ ] Chaque fonction publique a un commentaire `///` et au moins un test.
- [ ] Des exemples dans chaque module, `modules/<Module>/examples/`, et son `README.md` à jour.
- [ ] La CI couvre les plateformes annoncées dans le README (ajouter Clang, et Windows/MSVC si tu l'annonces).
- [ ] Les fonctions qu'on regrette sont supprimées maintenant : après 1.0, ce sera trop tard.
- [ ] README et CONTRIBUTING à jour, `SECURITY.md` qui dit « 1.0 and later: the latest release ».

### Les release candidates

Avant une version majeure, les pros publient des versions de test :

```bash
# Après la PR de release (VERSION 1.0.0, CHANGELOG à jour), sur le commit de main :
git tag -a v1.0.0-rc.1 -m "NVLib 1.0.0 release candidate 1"
git push origin v1.0.0-rc.1
gh release create v1.0.0-rc.1 --title "NVLib 1.0.0-rc.1" --prerelease --generate-notes
```

- **Si un problème apparaît,** fais une PR de correction puis publie `v1.0.0-rc.2`.
- **Après quelques jours sans problème,** pose `v1.0.0` sur le même commit (ou sur le dernier correctif) et publie la release finale, sans `--prerelease`.

### Après la v1.0

- **Pas de changement cassant avant la 2.0.** Pour remplacer une fonction, marque l'ancienne `[[deprecated("use X instead")]]` dans une version mineure, et supprime-la à la version majeure suivante.
- **N'ouvre une branche de maintenance `release/1.x` que le jour où tu commences la 2.0** et qu'un correctif doit encore partir en 1.x. Jusque-là, `main` suffit.

---

## 9. Le rythme

| Quand | Quoi |
|---|---|
| **Chaque session** | `git pull` → une issue → branche → code + tests + CHANGELOG → PR → merge |
| **Chaque semaine** | Trier les nouvelles issues (label, milestone ou pas), regarder l'avancement du milestone |
| **Fin de milestone** | PR de release → tag → release GitHub → fermer le milestone → planifier le suivant |
| **Avant la 1.0** | Milestone qualité, puis release candidates, puis `v1.0.0` |

---

## 10. Antisèche

```bash
# Démarrer une tâche
git switch main && git pull --ff-only && git fetch --prune
git switch -c <type>/<module>/<sujet>

# Vérifier
cmake --workflow --preset debug

# Proposer
git push -u origin <type>/<module>/<sujet>
gh pr create --title "<type>(<module>): <description>" --body "Closes #<n>"
gh pr checks --watch

# Intégrer
gh pr merge --squash --delete-branch
git switch main && git pull --ff-only

# Publier (après la PR "chore(release): vX.Y.Z")
git tag -a vX.Y.Z -m "NVLib X.Y.Z" && git push origin vX.Y.Z
gh release create vX.Y.Z --title "NVLib X.Y.Z" --generate-notes

# Voir où on en est
gh issue list --milestone "NVLib vX.Y.Z"
gh pr list
```
