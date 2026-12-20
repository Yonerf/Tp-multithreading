# TP Multithreading

## Présentation du projet

Ce projet répartit des calculs entre plusieurs programmes qui tournent en même temps. Chaque calcul est une **tâche** : résoudre un système linéaire `a x = b`, avec une matrice `a` tirée au hasard (de taille 300 à 3000).

Un programme, le **Boss**, crée les tâches. D'autres programmes, les **Minions**, les résolvent puis renvoient le résultat. On peut lancer autant de Minions qu'on veut pour aller plus vite.

Le projet sert à pratiquer :

- le partage de données entre plusieurs processus Python (`multiprocessing`) ;
- l'échange de données entre Python et C++ avec le format JSON ;
- le calcul en C++ avec Eigen et le multithreading (OpenMP) ;
- la mesure et la comparaison des performances.

## Architecture

Le projet est organisé autour d'un serveur central, le Manager, qui garde deux files : une file de tâches à faire et une file de tâches terminées. Le Boss, les Minions Python et le proxy se connectent tous à ce Manager pour déposer ou récupérer des tâches. Le Minion C++ ne se connecte pas directement au Manager : il passe par le proxy, avec des requêtes HTTP et des données au format JSON.

| Programme | Langage | Rôle |
|---|---|---|
| `manager.py` | Python | Serveur qui garde les deux files : `task_queue` (tâches à faire) et `result_queue` (tâches finies). |
| `boss.py` | Python | Met 10 tâches dans `task_queue`, puis récupère les résultats et vérifie qu'ils sont justes. |
| `minion.py` | Python | Prend une tâche, la résout avec NumPy, la remet dans `result_queue`. |
| `proxy.py` | Python | Serveur HTTP qui fait le lien entre les files Python et le C++. |
| `low_level.cpp` | C++ | Minion en C++ : récupère une tâche par HTTP, la résout avec Eigen et la renvoie. |
| `task.py` | Python | Classe `Task` : la matrice, le vecteur, la solution et le temps de calcul. |
| `queue_client.py` | Python | Classe commune au Boss, aux Minions et au proxy pour se connecter au Manager. |

## Comment ça marche

1. Le **Manager** démarre et attend les connexions sur `127.0.0.1:50000`.
2. Le **Boss** crée 10 tâches et les met dans `task_queue`.
3. Un **Minion Python** prend une tâche dans `task_queue`, calcule `x`, puis la met dans `result_queue`.
4. Pour le **Minion C++**, le passage se fait par le **proxy** :
   - le Minion C++ envoie un `GET` au proxy, qui prend une tâche dans `task_queue` et la renvoie en JSON ;
   - le Minion C++ calcule `x` avec Eigen ;
   - il renvoie la tâche en JSON avec un `POST`, et le proxy la met dans `result_queue`.
5. Le **Boss** récupère les 10 résultats et vérifie pour chacun que `a x ≈ b` (`OK` ou `ERREUR`).

Le proxy est nécessaire car les files de `multiprocessing` ne sont utilisables qu'en Python. Le C++ passe donc par HTTP et JSON, qu'il sait lire et écrire.

## Installation

### Partie Python

Prérequis : `uv` et Python 3.12 ou plus.

```powershell
uv sync
```

### Partie C++

Le C++ a été compilé dans une VM Ubuntu (VirtualBox). Outils nécessaires :

```bash
sudo apt install build-essential cmake git meson ninja-build
```

Le `CMakeLists.txt` télécharge tout seul les bibliothèques utilisées : nlohmann/json (JSON), cpr (requêtes HTTP) et Eigen (calcul matriciel). `meson` et `ninja-build` servent à compiler une dépendance de cpr.

```bash
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

**Réseau VirtualBox :** depuis la VM, Windows est joignable à l'adresse `10.0.2.2`. VirtualBox 7 bloque cet accès par défaut ; il faut l'autoriser une fois, VM éteinte :

```powershell
& "C:\Program Files\Oracle\VirtualBox\VBoxManage.exe" modifyvm <nom_de_la_vm> --nat-localhostreachable1 on
```

## Utilisation

### Avec des Minions Python

Lancer chaque commande dans un terminal séparé, dans cet ordre :

| Terminal | Commande |
|---|---|
| 1 | `uv run ./manager.py` |
| 2 | `uv run ./minion.py` |
| 3 | `uv run ./minion.py` |
| 4 | `uv run ./boss.py` |

### Avec le Minion C++

| Terminal | Où | Commande |
|---|---|---|
| 1 | Windows | `uv run ./manager.py` |
| 2 | Windows | `uv run ./proxy.py` |
| 3 | VM | `./build/low_level` |
| 4 | Windows | `uv run ./boss.py` |

Le Boss doit afficher `OK` pour les 10 tâches.

## Partie Python

### task.py

**Objectif :** représenter une tâche, ici la résolution d'un système linéaire `a x = b`.

**Fonctionnement :** `work()` calcule la solution `x` et enregistre la durée du calcul en secondes dans `time`. La taille est tirée au hasard entre 300 et 2999 si elle n'est pas précisée.

**Résultat obtenu (Windows, via un Minion) :** par exemple, une tâche de taille 693 a été résolue en 2,665 s, avec une solution vérifiée par le Boss.

### test_task.py

**Objectif :** vérifier que la solution calculée respecte `a x ≈ b`, et que la conversion en JSON ne perd pas d'informations.

**Utilisation :**

```powershell
uv run python -m unittest -v
```

**Résultat obtenu (Windows) :** 2 tests exécutés, statut `OK`.

### manager.py

**Objectif :** partager une file de tâches (`task_queue`) et une file de résultats (`result_queue`) avec les clients, grâce à la classe `QueueManager`.

**Utilisation :**

```powershell
uv run ./manager.py
```

Le serveur écoute sur `127.0.0.1:50000` et reste actif en attendant les connexions.

**Résultat obtenu (Windows) :** le serveur démarre et permet l'échange de tâches et de résultats entre le Boss et les Minions.

### queue_client.py

**Objectif :** fournir au `Boss`, aux `Minion` et au proxy la classe commune `QueueClient` pour se connecter au serveur.

**Fonctionnement :** à sa création, un `QueueClient` se connecte au serveur et garde les proxys des deux files dans `self.task_queue` et `self.result_queue`.

**Test de connexion**, avec le serveur lancé :

```powershell
uv run ./queue_client.py
```

**Résultat obtenu (Windows) :** `Connexion réussie`.

### minion.py

**Objectif :** exécuter les tâches.

**Fonctionnement :** `Minion` hérite de `QueueClient`. En boucle, il prend une tâche, appelle `work()`, puis renvoie la tâche terminée. Quand la file est vide, il attend.

**Utilisation :**

```powershell
uv run ./minion.py
```

**Résultat obtenu (Windows) :** deux Minions lancés en parallèle ont chacun traité des tâches et affiché leur temps de calcul.

### boss.py

**Objectif :** distribuer 10 tâches et vérifier les résultats.

**Fonctionnement :** `Boss` hérite de `QueueClient`. Il envoie 10 tâches, puis attend 10 résultats. Pour chacun, il vérifie que `a x ≈ b` et affiche l'identifiant, la taille, le temps de calcul et le statut.

**Utilisation :**

```powershell
uv run ./boss.py
```

**Résultat obtenu (Windows) :** les 10 tâches ont été envoyées. Les résultats observés sont `OK` ; la réception complète des 10 résultats d'un même lancement reste à confirmer.

### proxy.py

**Objectif :** permettre au Minion C++ d'accéder aux files du Manager, qui ne sont utilisables qu'en Python.

**Fonctionnement :** serveur HTTP sur le port 8000, repris du code du prof. Un `GET` prend une tâche dans `task_queue` et la renvoie en JSON. Un `POST` reçoit une tâche en JSON, la reconstruit avec `Task.from_json()` et la met dans `result_queue`.

**Utilisation :**

```powershell
uv run ./proxy.py
```

**Test**, avec le Manager et le Boss lancés :

```powershell
curl.exe http://localhost:8000
```

**Résultat obtenu (Windows) :** le proxy renvoie une tâche au format JSON.

## Partie C++

### low_level.cpp

**Objectif :** refaire la classe `Task` en C++ et l'utiliser comme Minion.

**Fonctionnement :**

| Élément | Rôle |
|---|---|
| `Task(identifiant, size)` | Crée une tâche avec une matrice et un vecteur aléatoires (`Eigen::MatrixXd::Random`). |
| `Task(texte)` | Reconstruit une tâche à partir du JSON envoyé par Python (nlohmann/json). |
| `to_json()` | Convertit la tâche en JSON, avec les mêmes clés que la version Python. |
| `work()` | Résout `a x = b` avec `partialPivLu()` et mesure le temps avec `std::chrono`. |
| `main` | En boucle : `GET` d'une tâche au proxy, `work()`, puis `POST` du résultat (cpr). |
| mode `test` | `./build/low_level test` mesure le calcul seul, sans réseau, pour des tailles de 500 à 3000. |

L'adresse du proxy est dans la constante `PROXY_URL` (`http://10.0.2.2:8000` depuis la VM).

**Résultat obtenu (VM Ubuntu) :** avec le Manager, le proxy et le Boss lancés sous Windows, le Minion C++ traite les 10 tâches et affiche le temps de chaque étape.

### CMakeLists.txt

**Objectif :** compiler `low_level.cpp` avec ses bibliothèques.

**Fonctionnement :** repris du code du prof. Il télécharge nlohmann/json, cpr et Eigen avec `FetchContent`, active OpenMP pour le multithreading d'Eigen, puis crée l'exécutable `low_level`.

## TP 3 : sérialisation JSON

### Objectif

Convertir une `Task` en JSON, un format texte qui sert notamment à l'échange de données entre C++ et Python, puis la reconstruire sans perdre d'informations. Cette partie porte sur le côté Python.

### Méthodes ajoutées à `Task`

| Méthode | Rôle |
|---|---|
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
