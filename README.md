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

1] Pour commencer, il faut créer un fichier `.gitignore`

Un fichier `.gitignore` sert à indiquer à Git quels fichiers ou dossiers il ne doit pas prendre en compte.

Dans un projet C, les fichiers compilés et les dossiers temporaires ne doivent pas être envoyés sur le dépôt.

On crée donc un fichier `.gitignore` pour éviter les erreurs et garder le dépôt propre :

```sh
echo bin/ > .gitignore
echo build/ >> .gitignore
echo *.exe >> .gitignore
echo *.o >> .gitignore
echo *.d >> .gitignore
```

On peut ensuite regarder le contenu du fichier `.gitignore` avec :

```sh
cat .gitignore
```

2] Ajouter tous les fichiers modifiés à la zone de préparation :

```sh
cd sae-23-reseaux
git add .
```

On peut vérifier les dossiers/fichiers modifiés/ajoutés avec :

```sh
git status
```

3] Créer un commit (une sauvegarde de son travail à un instant donné) :

```sh
git commit -m "nom_commit"
```

`-m "nom_commit"` permet d'ajouter un message pour décrire ce qui a été modifié.

4] Envoyer ses commits vers le dépôt distant pour le partager :

```sh
git push
```

### Comment mettre à jour son clone ?

```sh
cd sae-23-reseaux
git pull origin main
```

Il est important de mettre à jour son dépôt à chaque fois que l'on souhaite modifier un fichier dans celui-ci pour obtenir les mises à jour des autres commits.

---

# Projet SAE 23 - Réseaux

> Simulation d'un réseau local en C : structures de données, commutation Ethernet et protocole STP.

## Objectifs

- Modéliser un réseau local à l'aide d'un graphe étiqueté
- Représenter les équipements réseau (stations, switchs) avec leurs propriétés
- Simuler la commutation de trames Ethernet
- Implémenter le protocole **Spanning Tree Protocol (STP)** par échange de BPDU

---

## Étapes du projet

### Étape 1 - Structures de données ✅ [Nathan WILHELM]

Définition des types et structures représentant les équipements du réseau, dans `type.h` et `type.c`.

#### Types et structures définis

| Type | Fichier | Description |
|---|---|---|
| `adresse_mac` | `type.h` | 6 octets (`unsigned char[6]`) au format `XX:XX:XX:XX:XX:XX` |
| `adresse_ipv4` | `type.h` | 4 octets (`unsigned char[4]`) au format `X.X.X.X` |
| `hote` | `type.h` | Station : adresse MAC + adresse IP |
| `entree_table` | `type.h` | Entrée de la table de commutation : adresse MAC + numéro de port + flag `valide` |
| `table_commutation` | `type.h` | Tableau de 64 entrées max (`MAX_ENTREES_TABLE`) + compteur d'entrées |
| `commutateur` | `type.h` | Switch : adresse MAC, nombre de ports, priorité STP, table de commutation |
| `equipement` | `type.h` | Union typée : soit un `hote`, soit un `commutateur` (discriminé par `enum`) |
| `reseau_local` | `type.h` | Nom (max 64 caractères) + tableau de 32 équipements max (`MAX_EQUIPEMENTS`) |

#### Fonctions de création (dans `type.c`)

| Fonction | Description |
|---|---|
| `creer_hote(mac, ip)` | Crée un équipement de type `TYPE_HOTE` avec sa MAC et son IP |
| `creer_commutateur(mac, nb_ports, priorite)` | Crée un équipement de type `TYPE_COMMUTATEUR`, table de commutation initialisée vide |
| `creer_reseauLocal(nom)` | Crée un réseau local avec un nom, 0 équipements au départ |

#### Fonctions d'affichage (dans `type.c`)

| Fonction | Exemple de sortie |
|---|---|
| `afficher_mac(mac)` | `01:45:23:A6:F7:AB` |
| `afficher_ipv4(ip)` | `130.79.80.21` |
| `afficher_table(t)` | Tableau formaté MAC → port, ou `(table vide)` |
| `afficher_hote(h)` | `[STATION]` + MAC + IP |
| `afficher_commutateur(c)` | `[COMMUTATEUR]` + MAC + ports + priorité + table |
| `afficher_equipement(e)` | Appelle `afficher_hote` ou `afficher_commutateur` selon le type |

Le graphe (`graphe.h` / `graphe.c`) est repris des TPs de mathématiques : il stocke les sommets (équipements) et les arêtes (liens entre équipements) avec leur poids.

---

### Étape 2 - Fichier de configuration ✅ [Nathan WEISS]

Chargement d'une architecture réseau depuis un fichier texte, dans `lecture_fichier.h` et `lecture_fichier.c`.

#### Format du fichier de configuration

```
nb_equipements nb_liens
2;MAC;nb_ports;priorite       ← commutateur (type 2)
1;MAC;IP                      ← station (type 1)
...
s1;s2;poids                   ← lien entre équipement s1 et s2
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

#### Fonctions implémentées

| Fonction | Description |
|---|---|
| `parser_mac(chaine)` | Convertit `"AA:BB:CC:DD:EE:FF"` en `adresse_mac` |
| `parser_ip(chaine)` | Convertit `"130.79.80.1"` en `adresse_ipv4` |
| `lire_entete(f, nb_eq, nb_liens)` | Lit la première ligne et avance le curseur après le `\n` |
| `lire_equipement(ligne, eq, g)` | Parse une ligne d'équipement et ajoute le sommet au graphe |
| `lire_equipements(f, nb_eq, eq, g)` | Alloue le tableau et lit tous les équipements |
| `lire_lien(ligne, g)` | Parse une ligne de lien et l'ajoute au graphe |
| `lire_liens(f, nb_liens, g)` | Lit tous les liens |
| `lire_fichier(chemin, eq, g)` | Point d'entrée : ouvre le fichier, orchestre les trois phases, retourne le nombre d'équipements |

---

### Étape 3 - Commutation de trames Ethernet [En cours... Oscar MAGOULES]

---

### Étape 4 - Spanning Tree Protocol (STP)

---

## Compilation

Depuis le dossier `Code/`, dans un terminal MSYS2 (Windows) ou bash (Linux) :

```bash
make
```

L'exécutable est généré dans `bin/reseau`.

Pour recompiler from scratch :

```bash
make clean && make
```

---

## Utilisation

Le programme fonctionne en mode interactif. Lancer depuis le dossier `Code/` :

```bash
./bin/reseau
```

Une fois lancé, les commandes disponibles sont :

| Commande | Description |
|---|---|
| `charger <fichier>` | Charge un réseau depuis un fichier de configuration |
| `afficher_equipements` | Affiche tous les équipements du réseau chargé |
| `afficher_table <index>` | Affiche la table de commutation du commutateur à l'index donné |
| `afficher_graphe` | Affiche les liens et poids du graphe |
| `aide` | Affiche la liste des commandes |
| `quitter` | Quitte le programme |

Exemple de session :

```
=== Simulateur de reseau local ===
Tapez 'aide' pour la liste des commandes.

> charger ../Configs/config1.txt
Reseau charge : 4 equipement(s), 3 lien(s).

> afficher_equipements
[0]   [COMMUTATEUR]
  MAC      : 01:45:23:A6:F7:AB
  Ports    : 8
  Priorite : 1024
  Table de commutation (0 entree(s)) :
  +--------------------------+--------+
  | (table vide)             |        |
  +--------------------------+--------+

[1]   [STATION]
  MAC : 54:D6:A6:82:C5:23
  IP  : 130.79.80.21
...

> afficher_table 0
Table de commutation du commutateur 0 :
  +--------------------------+--------+
  | (table vide)             |        |
  +--------------------------+--------+

> afficher_graphe
Graphe : 4 sommet(s), 3 arete(s)
  0 -- 1  (poids 4)
  0 -- 2  (poids 19)
  0 -- 3  (poids 4)

> quitter
Au revoir.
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