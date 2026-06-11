# SAE 23 - Réseaux

## Pour commencer : comment utiliser Git ?

### Comment installer Git et clôner le dépôt sur sa machine locale ?

1] Installer Git sur sa machine puis taper dans l'invite de commande :

```sh
sudo apt install git
```

2] Configurer vos informations d'utilisateur :

```sh
git config --global user.name "[Prenom] [Nom]"
git config --global user.email "[login]@unistra.fr"
```

3] Clôner le dépôt "SAE 23 - Réseaux" sur sa machine locale :

```sh
git clone https://git.unistra.fr/nathan.weiss/sae-23-reseaux.git
```

Si toutes les étapes ont été respectées, vous avez maintenant un dossier `sae-23-reseaux` sur votre machine qui contient tous les éléments du dépôt Git.

### Comment envoyer son travail ?

1] Le fichier `.gitignore` (à la racine du dépôt) indique à Git quels fichiers ignorer. Dans un projet C, les fichiers compilés et les dossiers temporaires ne doivent pas être envoyés :

```
Code/bin/
Code/build/
Code/*.exe
Code/reseau
*.swp
```

2] Ajouter les fichiers modifiés à la zone de préparation :

```sh
cd sae-23-reseaux
git add .
git status
```

3] Créer un commit :

```sh
git commit -m "nom_commit"
```

4] Envoyer ses commits vers le dépôt distant :

```sh
git push
```

### Comment mettre à jour son clone ?

```sh
cd sae-23-reseaux
git pull origin main
```

Il est important de mettre à jour son dépôt avant de modifier un fichier pour obtenir les mises à jour des autres commits.

---

# Projet SAE 23 - Réseaux

> Simulation d'un réseau local en C : structures de données, commutation de trames Ethernet et protocole Spanning Tree (STP).

## Objectifs

- Modéliser un réseau local à l'aide d'un graphe étiqueté
- Représenter les équipements réseau (stations, switchs) avec leurs propriétés
- Simuler la commutation de trames Ethernet avec apprentissage des tables
- Implémenter le protocole **Spanning Tree Protocol (STP)** par échange de BPDU

---

## Architecture du code

Le projet est découpé en six modules, chacun avec son header (`.h`) et son implémentation (`.c`).

| Module | Rôle |
|---|---|
| `type` | Structures de base : adresses MAC/IP, hôte, commutateur, équipement, table de commutation |
| `graphe` | Graphe non orienté pondéré (sommets = équipements, arêtes = liens) |
| `lecture_fichier` | Chargement d'une architecture réseau depuis un fichier de configuration |
| `trame` | Trame Ethernet, propagation et apprentissage des tables de commutation |
| `stp` | Protocole Spanning Tree (élection racine, calcul des coûts, désignation des ports) |
| `reseaux` | Programme principal : shell interactif qui dispatche les commandes |

---

## Étapes du projet

### Étape 1 - Structures de données ✅ [Nathan WILHELM]

Définition des types et structures représentant les équipements du réseau, dans `type.h` et `type.c`.

| Type | Description |
|---|---|
| `adresse_mac` | 6 octets (`unsigned char[6]`) au format `XX:XX:XX:XX:XX:XX` |
| `adresse_ipv4` | 4 octets (`unsigned char[4]`) au format `X.X.X.X` |
| `hote` | Station : adresse MAC + adresse IP |
| `entree_table` | Entrée de la table de commutation : adresse MAC + numéro de port + flag `valide` |
| `table_commutation` | Tableau de 64 entrées max (`MAX_ENTREES_TABLE`) + compteur d'entrées |
| `commutateur` | Switch : adresse MAC, nombre de ports, priorité STP, table de commutation |
| `equipement` | Union typée : soit un `hote`, soit un `commutateur` (discriminé par `enum`) |
| `reseau_local` | Nom (max 64 caractères) + tableau de 32 équipements max (`MAX_EQUIPEMENTS`) |

Fonctions de création (`creer_hote`, `creer_commutateur`, `creer_reseauLocal`) et d'affichage (`afficher_mac`, `afficher_ipv4`, `afficher_table`, `afficher_hote`, `afficher_commutateur`, `afficher_equipement`).

Le graphe (`graphe.h` / `graphe.c`) est repris des TPs de mathématiques : il stocke les sommets (équipements) et les arêtes (liens entre équipements) avec leur poids.

---

### Étape 2 - Fichier de configuration ✅ [Nathan WEISS]

Chargement d'une architecture réseau depuis un fichier texte, dans `lecture_fichier.h` et `lecture_fichier.c`.

Format du fichier :

```
nb_equipements nb_liens
2;MAC;nb_ports;priorite       <- commutateur (type 2)
1;MAC;IP                      <- station (type 1)
...
s1;s2;poids                   <- lien entre equipement s1 et s2
...
```

Les commutateurs sont toujours listés en premier, suivis des stations. Les indices `s1` et `s2` des liens correspondent aux positions (0-based) dans la liste des équipements. Le poids encode le débit : `100` = 10 Mb/s, `19` = 100 Mb/s, `4` = 1 Gb/s.

Exemple (`Configs/config1.txt`) :

```
4 3
2;01:45:23:a6:f7:ab;8;1024
1;54:d6:a6:82:c5:23;130.79.80.21
1;c8:69:72:5e:43:af;130.79.80.27
1;77:ac:d6:82:12:23;130.79.80.42
0;1;4
0;2;19
0;3;4
```

Fonctions : `parser_mac`, `parser_ip`, `lire_entete`, `lire_equipement`, `lire_equipements`, `lire_lien`, `lire_liens`, et le point d'entrée `lire_fichier` qui orchestre les trois phases (en-tête, équipements, liens).

---

### Étape 3 - Commutation de trames Ethernet ✅ [Oscar MAGOULES]

Définie dans `trame.h` / `trame.c`. La structure `trame_ethernet` reproduit fidèlement le format de la norme : préambule, SFD, MAC destination/source, type, données, bourrage, FCS.

L'envoi d'une trame (`envoyer_trame`) simule un ping aller-retour entre deux stations. La trame est propagée récursivement de switch en switch ; chaque switch apprend la MAC source sur le port d'entrée (`apprendre_mac`). Les tables sont affichées avant/après pour visualiser l'apprentissage. Les ports bloqués par le STP stoppent la propagation, ce qui évite les boucles dans un réseau cyclique.

---

### Étape 4 - Spanning Tree Protocol (STP) ✅

Défini dans `stp.h` / `stp.c`. Le protocole se déroule en trois phases, par échange de BPDU entre switchs :

1. **Élection de la racine** : le switch de plus petite priorité (puis plus petite MAC en cas d'égalité) devient racine.
2. **Calcul du meilleur chemin** : chaque switch détermine son coût minimal vers la racine.
3. **Désignation des ports** : chaque port devient racine (R), désigné (D) ou bloqué (B).

Les ports bloqués coupent les cycles tout en gardant tous les équipements joignables.

---

## Compilation

Depuis le dossier `Code/`, dans un terminal MSYS2 (Windows) ou bash (Linux) :

```bash
make
```

L'exécutable est généré dans `bin/reseau`. Pour repartir de zéro :

```bash
make clean && make
```

---

## Utilisation

Le programme fonctionne en mode interactif. Lancer depuis le dossier `Code/` :

```bash
./bin/reseau
```

Commandes disponibles :

| Commande | Description |
|---|---|
| `charger <fichier>` | Charge un réseau depuis un fichier de configuration |
| `afficher_equipements` | Liste tous les équipements avec leur index |
| `afficher_table <index>` | Affiche la table de commutation d'un switch |
| `afficher_graphe` | Affiche les liens et leurs poids |
| `stp` | Lance le protocole STP |
| `afficher_stp` | Affiche le résultat du STP (voisin / port par switch) |
| `envoyer <src> <dest>` | Simule un ping aller-retour entre deux stations |
| `etat <index>` | Détail des états de ports STP d'un switch (R/D/B) |
| `aide` | Affiche la liste des commandes |
| `quitter` | Quitte le programme |

Note : la commande `envoyer` nécessite que le STP ait été lancé au préalable. Charger un nouveau réseau réinitialise le STP.

Exemple de session :

```
====== Simulateur de reseau local ======

Tapez 'aide' pour la liste des commandes

> charger ../Configs/config1.txt

Reseau charge : 3 equipement(s), 2 lien(s).

> stp

========== LANCEMENT DU PROTOCOLE STP ==========
  Phase 1 : election de la racine
  Phase 2 : calcul du meilleur chemin vers la racine
  Phase 3 : designation des ports

> envoyer 1 2

========== PING ALLER : 54:D6:A6:82:C5:01 --> 54:D6:A6:82:C5:02 ==========
  ...
  Station  54:D6:A6:82:C5:02  << LIVREE

> quitter

Au revoir.
```

---

## Tests mémoire

Le programme passe Valgrind sans fuite ni erreur :

```bash
valgrind --leak-check=full ./bin/reseau
```

```
All heap blocks were freed -- no leaks are possible
ERROR SUMMARY: 0 errors from 0 contexts
```

---

## Auteurs

Projet réalisé en trinôme :

- Nathan WEISS
- Nathan WILHELM
- Oscar MAGOULES

Superviseur :

- Mathieu ZIMMERMANN

IUT Robert Schuman, Département Informatique, Université de Strasbourg.