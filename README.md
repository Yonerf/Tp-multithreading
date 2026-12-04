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
