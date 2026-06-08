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

# Projet SAE 23 - Réseaux

> Simulation d'un réseau local en C : structures de données, commutation Ethernet et protocole STP.
---

## Objectifs

- Modéliser un réseau local à l'aide d'un graphe étiqueté
- Représenter les équipements réseau (stations, switchs) avec leurs propriétés
- Simuler la commutation de trames Ethernet
- Implémenter le protocole **Spanning Tree Protocol (STP)** par échange de BPDU

## Étapes du projet

### Étape 1 - Structures de données [En cours... Nathan WILHELM]

Définition des types et structures représentant les équipements du réseau :

| Type | Champs |
|---|---|
| `adresse_mac` | 6 octets (`uint8_t[6]`) |
| `adresse_ipv4` | 4 octets (`uint8_t[4]`) |
| `equipement` | type (TYPE_HOTE ou TYPE_COMMUTATEUR), union de hote et commutateur |
| `hote` | adresse MAC + adresse IP |
| `commutateur` | adresse MAC, nombre de ports, priorité, table de commutation |
| `table_commutation` | nb max d'entrées la table peut avoir |
| `reseau_local` | nom (max 64 caracteres) + nombre d'equipements + tableau d'equipement (avec max d'equipements) |
| `graphe` | ordre +  nb_aretes + aretes_capacite + tableau dynamique d'arêtes |
| `arrete` | 2 equipements + 1 poids (`double`) |

- Adresse MAC en hexadécimal
- Adresse IP en notation décimale pointée
- Equipement (hote OU commutateur)
- Table de commutation (int)
- Table de commutation -> liste de struct `adresse_mac` avec le numéro de port
- Réseau local (char nom[64 + int nb_eq])
- Graphe (repris des TPs de Math)
- Arrete (repris des TPs de Math)

### Étape 2 - Fichier de configuration [En cours... Nathan WEISS]

null

### Étape 3 - Commutation de trames Ethernet [En cours... Oscar MAGOULES]

null

### Étape 4 - Spanning Tree Protocol (STP)

null

## Compilation

```bash
 gcc -Wall -Wextra -o reseau.exe main.c lecture_fichier.c graphe.c type.c -lm
```

## Utilisation

```bash
# Lancer avec un fichier de configuration
.\reseau.exe ..\Configs\[nom config].txt
```

## Auteurs

Projet réalisé en trinôme :

- Nathan WEISS
- Nathan WILHELM
- Oscar MAGOULES

Superviseur :

- Mathieu ZIMMERMANN

IUT Robert Schuman, Département Informatique, Université de Strasbourg.
