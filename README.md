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

3] Côner le dépôt "SAE 23 - Réseaux"  sur sa machine locale :

```sh
git clone https://git.unistra.fr/nathan.weiss/sae-23-reseaux.git
```

Si toutes les étapes ont été respectées, vous avez maintenant un dossier `sae-23-reseaux` sur votre machine qui contient tous les éléments du dépôt Git.

### Comment envoyer son travail ?

1] Pour commencer, il faut créer un fichier `.gitignore`

Un fichier `.gitignore` sert à indiquer à Git quels fichiers ou dossiers il ne doit pas prendre en compte.

Dans un projet Visual Studio, le dossier `.vs` contient des fichiers temporaires et des paramètres locaux qui ne doivent pas être envoyés sur GitHub.

On crée donc un fichier `.gitignore` pour éviter les erreurs et garder le dépôt propre :

```sh
echo .vs/ > .gitignore
echo bin/ >> .gitignore
echo built/ >> .gitignore
echo obj/ >> .gitignore
echo *.user >> .gitignore
```
On peut ensuite regarder le contenu du fichier `.gitignore` avec :

```sh
type .gitignore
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

3] Crée un commit (une sauvegarde de son travail à un instant donné) : 

```sh
git commit -m "nom_commit"
```

`-m "nom_commit"` permet d’ajouter un message pour décrire ce qui a été modifié, il n'est pas obligatoire.

4] Envoyer ses commits vers le dépôt distant pour le partager :

```sh
git push
```

###  Comment mettre à jour son clône ?

```sh
cd sae-23-reseaux
git pull origin main
```

Il est important de mettre à jour son dépôt à chaque fois que l'on souhaite modifier un fichier dans celui-ci pour obtenir les mises à jours des autres commits.

# Projet SAE 23 — Réseaux

> Simulation d'un réseau local en C : structures de données, commutation Ethernet et protocole STP.

Projet réalisé dans le cadre de la SAE2.3 du département informatique de l'IUT Robert Schuman (Université de Strasbourg).

---

## Objectifs

- Modéliser un réseau local à l'aide d'un graphe étiqueté
- Représenter les équipements réseau (stations, switchs) avec leurs propriétés
- Simuler la commutation de trames Ethernet
- Implémenter le protocole **Spanning Tree Protocol (STP)** par échange de BPDU

---

## Structure du projet

```
sae2.3-reseaux/
├── reseau.h       # Déclarations des structures et prototypes
├── reseau.c       # Implémentation des structures et fonctions
├── ethernet.h     # Structure d'une trame Ethernet
├── ethernet.c     # Commutation de trames (étape 3)
├── stp.h          # Protocole STP / BPDU
├── stp.c          # Algorithme STP (étape 4)
├── main.c         # Programme principal / démonstrations
├── reseau.conf    # Exemple de fichier de configuration
└── README.md
```

---

## Étapes du projet

### Étape 1 — Structures de données

Définition des types et structures représentant les équipements du réseau :

| Type | Champs |
|---|---|
| `AdresseMAC` | 6 octets (`uint8_t[6]`) |
| `AdresseIP` | 4 octets (`uint8_t[4]`) |
| `Station` | adresse MAC + adresse IP |
| `Switch` | adresse MAC, nombre de ports, priorité, table de commutation |
| `Reseau` | tableau d'équipements + tableau de liens (graphe étiqueté) |

Fonctions d'affichage fournies : adresse MAC en hexadécimal, adresse IP en notation décimale pointée, table de commutation, réseau complet.

### Étape 2 — Fichier de configuration

Chargement d'un réseau depuis un fichier texte au format suivant :

```
<nb_équipements> <nb_liens>
<type>;<mac>[;<ip> | ;<nb_ports>;<priorité>]
...
<src>;<dst>;<coût>
...
```

- Type `1` = station, type `2` = switch
- Les switchs apparaissent toujours en premier
- Coûts des liens selon le débit : 10 Mb/s → 100, 100 Mb/s → 19, 1 Gb/s → 4

**Exemple (`reseau.conf`) :**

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

### Étape 3 — Commutation de trames Ethernet

Simulation de l'échange de trames Ethernet dans le réseau local. La structure `Trame` respecte fidèlement le format réel :

| Champ | Taille |
|---|---|
| Préambule | 7 octets |
| SFD | 1 octet |
| Adresse destination | 6 octets |
| Adresse source | 6 octets |
| Type | 2 octets |
| Données (+ bourrage) | 46 à 1500 octets |
| FCS | 4 octets |

### Étape 4 — Spanning Tree Protocol (STP)

Implémentation du protocole STP par échange de BPDU entre les switchs jusqu'à convergence. À la fin de l'algorithme, chaque port est dans l'un des états suivants :

- **Racine** — port racine du switch (un par switch)
- **Désigné** — port ouvert à la transmission
- **Bloqué** — port coupé pour éliminer les cycles

---

## Compilation

```bash
gcc -Wall -Wextra -o sae main.c reseau.c ethernet.c stp.c
```

---

## Utilisation

```bash
# Lancer avec un fichier de configuration
./sae reseau.conf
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
