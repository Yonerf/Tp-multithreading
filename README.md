# TP Multithreading

## Objectif

Répartir des tâches de calcul entre plusieurs programmes avec le module Python `multiprocessing`. Le `Boss` envoie des tâches, des `Minion` les exécutent et renvoient les résultats.

## Installation

Prérequis : `uv` et Python 3.12 ou plus.

```powershell
uv sync
```

## Utilisation

Depuis le dossier du projet, lancer ces commandes dans quatre terminaux séparés, dans cet ordre :

| Terminal | Commande |

| 1 | `uv run ./manager.py` |
| 2 | `uv run ./minion.py` |
| 3 | `uv run ./minion.py` |
| 4 | `uv run ./boss.py` |

## task.py

**Objectif :** représenter une tâche, ici la résolution d'un système linéaire `a x = b`.

**Fonctionnement :** `work()` calcule la solution `x` et enregistre la durée du calcul en secondes dans `time`. La taille est tirée au hasard entre 300 et 2999 si elle n'est pas précisée.

**Résultat obtenu (Windows, via un Minion) :** par exemple, une tâche de taille 693 a été résolue en 2,665 s, avec une solution vérifiée par le Boss.

## test_task.py

**Objectif :** vérifier que la solution calculée respecte `a x ≈ b`.

**Utilisation :**

```powershell
uv run python -m unittest -v
```

**Résultat obtenu (Windows) :** 2 tests exécutés, statut `OK`.

## manager.py

**Objectif :** partager une file de tâches (`task_queue`) et une file de résultats (`result_queue`) avec les clients, grâce à la classe `QueueManager`.

**Utilisation :**

```powershell
uv run ./manager.py
```

Le serveur écoute sur `127.0.0.1:50000` et reste actif en attendant les connexions.

**Résultat obtenu (Windows) :** le serveur démarre et permet l'échange de tâches et de résultats entre le Boss et les Minions.

## queue_client.py

**Objectif :** fournir au `Boss` et aux `Minion` la classe commune `QueueClient` pour se connecter au serveur.

**Fonctionnement :** à sa création, un `QueueClient` se connecte au serveur et garde les proxys des deux files dans `self.task_queue` et `self.result_queue`.

**Test de connexion**, avec le serveur lancé :

```powershell
uv run ./queue_client.py
```

**Résultat obtenu (Windows) :** `Connexion réussie`.

## minion.py

**Objectif :** exécuter les tâches.

**Fonctionnement :** `Minion` hérite de `QueueClient`. En boucle, il prend une tâche, appelle `work()`, puis renvoie la tâche terminée. Quand la file est vide, il attend.

**Utilisation :**

```powershell
uv run ./minion.py
```

**Résultat obtenu (Windows) :** deux Minions lancés en parallèle ont chacun traité des tâches et affiché leur temps de calcul.

## boss.py

**Objectif :** distribuer 10 tâches et vérifier les résultats.

**Fonctionnement :** `Boss` hérite de `QueueClient`. Il envoie 10 tâches, puis attend 10 résultats. Pour chacun, il vérifie que `a x ≈ b` et affiche l'identifiant, la taille, le temps de calcul et le statut.

**Utilisation :**

```powershell
uv run ./boss.py
```

**Résultat obtenu (Windows) :** les 10 tâches ont été envoyées. Les résultats observés sont `OK` ; la réception complète des 10 résultats d'un même lancement reste à confirmer.

## TP 3 : sérialisation JSON

### Objectif

Convertir une `Task` en JSON, un format texte qui sert notamment à l'échange de données entre C++ et Python, puis la reconstruire sans perdre d'informations. Cette partie porte sur le côté Python.

### Méthodes ajoutées à `Task`

| Méthode | Rôle |

| `to_json()` | Convertit la tâche en texte JSON. Les tableaux NumPy sont transformés en listes. |
| `from_json(text)` | Reconstruit une tâche à partir du texte JSON, avec des tableaux NumPy. |
| `__eq__(other)` | Compare les attributs de deux tâches avec `==`. |

### Test

Le test `test_json` crée une tâche, la convertit en JSON, la reconstruit, puis vérifie que les deux tâches sont égales.

```powershell
uv run python -m unittest -v
```

### Résultat obtenu (Windows)

Les 2 tests (`test_json` et `test_solve_system`) passent avec le statut `OK`.

## TP 4 : performances

### Objectif

Mesurer où passe le temps : comparer le calcul en C++ (Eigen) et en Python (NumPy), comparer les méthodes de résolution d'Eigen, tester l'effet du nombre de threads, puis détailler chaque étape de la chaîne complète.

### Conditions de mesure

Le C++ tourne dans une VM Ubuntu (VirtualBox, 8 cœurs), compilé en `Release`. Le Python tourne sous Windows (20 cœurs). Ce n'est pas la même machine, la comparaison n'est donc pas parfaite.

### Mode `test` de `low_level`

Le mode `test` mesure le calcul sans passer par le réseau. Il résout des systèmes de taille 500, 1000, 2000 et 3000 et affiche le temps et l'erreur `(a*x - b).norm()`.

```bash
./build/low_level test
```

### C++ ou Python

Comparaison avec 1 seul thread des deux côtés : avec tous les threads, les temps Python varient trop d'un lancement à l'autre.

| Taille | Python | C++ |
|---|---|---|
| 500 | 0,003 s | 0,011 s |
| 1000 | 0,018 s | 0,057 s |
| 2000 | 0,129 s | 0,367 s |
| 3000 | 0,40 s | 1,28 s |

**Résultat obtenu :** Python est environ 3 fois plus rapide. NumPy ne calcule pas en Python : il utilise une bibliothèque en C très optimisée. Le C++ tourne aussi dans une VM, ce qui le ralentit.

### Méthodes de résolution d'Eigen

Chaque méthode est testée en changeant la ligne de résolution dans `work()`.

| Méthode | Taille 1000 | Taille 3000 |
|---|---|---|
| `partialPivLu()` | 0,088 s | 0,57 s |
| `householderQr()` | 0,099 s | 2,46 s |
| `fullPivLu()` | 0,215 s | 12,0 s |
| `colPivHouseholderQr()` | 0,223 s | 10,25 s |

**Résultat obtenu :** `partialPivLu()` est la plus rapide. Les autres sont un peu plus précises, mais l'erreur reste minuscule pour toutes (moins de 1e-10). `partialPivLu()` est donc conservée ; c'est aussi la méthode utilisée par NumPy.

### Nombre de threads

Le nombre de threads se choisit avec la variable `OMP_NUM_THREADS` :

```bash
OMP_NUM_THREADS=1 ./build/low_level test
```

| Threads | Taille 500 | Taille 3000 |
|---|---|---|
| 1 | 0,011 s | 1,28 s |
| 2 | 0,009 s | 0,81 s |
| 3 | 0,012 s | 0,68 s |
| 8 | 0,036 s | 0,57 s |

**Résultat obtenu :** sur les grandes matrices, 8 threads rendent le calcul 2 fois plus rapide. Sur les petites, c'est plus lent : répartir le travail entre les threads prend plus de temps que le calcul lui-même.

### Détail de la chaîne complète

Chaque étape est chronométrée dans le minion C++, avec le manager, le proxy et le boss lancés.

| Étape | Taille 2551 | Taille 320 |
|---|---|---|
| Recevoir la tâche (`GET`) | 4,32 s | 0,103 s |
| Lire le JSON | 1,50 s | 0,021 s |
| Calcul (`work()`) | 0,57 s | 0,020 s |
| Écrire le JSON | 0,69 s | 0,010 s |
| Renvoyer le résultat (`POST`) | 4,30 s | 0,099 s |
| **Total** | **11,4 s** | **0,25 s** |

**Résultat obtenu :** pour une grosse tâche, le calcul ne représente que 5 % du temps. Le reste sert à convertir la matrice en texte (JSON) et à l'envoyer : une matrice de 2500 × 2500 contient plus de 6 millions de nombres.

### Conclusion

- NumPy est déjà très rapide : le C++ n'apporte rien de plus sur le calcul.
- Dans Eigen, `partialPivLu()` est la meilleure méthode.
- Plusieurs threads ne sont utiles que pour les grandes matrices.
- Ce qui ralentit la chaîne, c'est le JSON. Pour aller plus vite, il faudrait changer de format d'échange plutôt qu'optimiser le calcul.

## Utilisation de l'IA

Une IA (Claude) a servi d'assistant pendant les TP 3 et 4 : explication des étapes de l'énoncé, aide à l'installation de l'environnement (uv, VM Ubuntu, CMake, réseau VirtualBox) et aide à la compréhension des erreurs de compilation. Elle a aussi fourni des exemples de code C++ (classe `Task`, lecture et écriture du JSON, minion avec cpr, mode `test`), qui ont ensuite été comparés, corrigés et testés. Elle a enfin aidé à corriger la mise en forme du code (pre-commit), à adapter le `proxy.py` du prof, à refaire les mesures Python avec 1 thread et à rédiger la partie TP 4 du README à partir des mesures.
