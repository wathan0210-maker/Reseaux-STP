# Simulateur de réseau local et Spanning Tree Protocol

Un programme en C qui simule un petit réseau d'entreprise (ordinateurs et switchs), fait circuler des trames Ethernet entre les machines, et implémente le **Spanning Tree Protocol (STP)**, le mécanisme qui évite qu'un réseau avec des boucles ne s'effondre.

Projet de 2ᵉ année de BUT Informatique (SAÉ 2.3 « Réseaux »), réalisé à trois. Langage : **C**, sans bibliothèque externe.

## Le problème que le projet illustre

Dans un réseau local, des **switchs** relient des machines entre eux. Pour qu'une panne de câble ne coupe pas tout, on ajoute volontairement des liens redondants. Mais une boucle physique est dangereuse : une trame envoyée en diffusion tourne indéfiniment entre les switchs, se multiplie, et sature le réseau en quelques secondes.

Le STP résout ça : les switchs se parlent entre eux, élisent un chef (le *pont racine*), calculent le meilleur chemin vers lui, puis **bloquent** quelques ports pour casser les boucles. Si un lien tombe, un port bloqué peut être réactivé.

Ce projet reconstruit ce mécanisme de zéro, pour le comprendre de l'intérieur.

## Ce que fait le programme

On décrit un réseau dans un fichier texte (équipements et liens), on le charge dans un petit shell interactif, puis on peut :

- afficher les équipements, les liens et les tables de commutation ;
- **lancer le STP** et voir, pour chaque switch, quel port est racine (R), désigné (D) ou bloqué (B) ;
- **envoyer une trame** d'une machine à une autre (un ping aller-retour) et regarder les switchs apprendre peu à peu où se trouve chaque machine.

Extrait d'une session :

```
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
```

## Comment ça marche

### Le réseau est un graphe
Chaque équipement (machine ou switch) est un sommet, chaque câble une arête pondérée. Le poids reflète le débit du lien : plus le lien est lent, plus il « coûte » cher, comme dans le vrai protocole.

### Les trames et l'apprentissage
Un switch ne connaît pas d'avance ses voisins. Quand une trame arrive sur un de ses ports, il note « la machine X est derrière ce port » dans sa **table de commutation**. Si la destination est connue, il envoie la trame sur le bon port seulement ; sinon, il la diffuse partout. Après quelques échanges, le réseau « sait » où est chacun. La structure de trame suit le format Ethernet réel (préambule, adresses MAC source et destination, type, données, bourrage, contrôle d'erreur).

### Le STP en trois temps
Les switchs échangent des messages appelés **BPDU**. Le protocole se déroule en trois phases :

1. **Élection de la racine** : le switch qui a la plus petite priorité devient la racine (en cas d'égalité, la plus petite adresse MAC).
2. **Calcul du meilleur chemin** : chaque switch calcule son coût minimal pour atteindre la racine.
3. **Désignation des ports** : chaque port devient *racine* (le meilleur chemin vers la racine), *désigné* (le meilleur côté pour un lien donné) ou *bloqué* (il coupe la boucle).

Les ports bloqués n'envoient plus de trames de données, mais toutes les machines restent joignables.

### Le fichier de configuration
Un réseau tient en quelques lignes :

```
4 3                              nombre d'équipements, nombre de liens
2;01:45:23:a6:f7:ab;8;1024       un switch : MAC, nombre de ports, priorité
1;54:d6:a6:82:c5:23;130.79.80.21 une machine : MAC, adresse IP
...
0;1;4                            un lien entre l'équipement 0 et l'équipement 1, de poids 4
```

Le dossier `Configs/` contient plusieurs réseaux d'exemple, dont un en arbre et un en carré (qui contient une boucle, donc un vrai cas pour le STP).

## Organisation du code

| Fichier | Rôle |
|---|---|
| `type` | Les structures de base : adresses MAC et IP, machine, switch, table de commutation |
| `graphe` | Le graphe pondéré qui représente le réseau |
| `lecture_fichier` | Lit un réseau depuis un fichier de configuration |
| `trame` | Trame Ethernet, propagation de switch en switch, apprentissage des tables |
| `stp` | Le protocole STP : racine, coûts, états des ports |
| `reseaux` | Le programme principal : le shell interactif |

## Ce que j'ai fait

Le projet a été découpé en étapes, réparties dans l'équipe. En regardant l'historique du dépôt, c'est moi qui ai écrit la plus grande partie du code final. Concrètement :

- **la lecture du fichier de configuration** : lecture des adresses MAC et IP, des équipements et des liens ;
- **le graphe** et son utilisation pour représenter le réseau ;
- **l'implémentation du STP** : élection de la racine, calcul des coûts, désignation des ports racine, désignés et bloqués ;
- la **vérification mémoire** : le programme passe Valgrind sans fuite ni erreur.

Mes coéquipiers ont écrit les structures de données de départ et la commutation des trames Ethernet.

**Ce que j'en retiens :** manipuler des structures C imbriquées (unions, tableaux de taille fixe, allocation dynamique), transformer une spécification de protocole en algorithme, et débugger de la propagation récursive avec Valgrind.

## Compiler et lancer

Il faut un compilateur C et `make` (Linux, ou MSYS2 sur Windows).

```bash
cd Code
make
./bin/reseau
```

Dans le programme, `aide` liste les commandes. Une session type : `charger ../Configs/config1.txt`, puis `stp`, puis `envoyer 1 2`. Il faut lancer `stp` avant `envoyer`.

## Limites

- Le réseau est limité à 32 équipements et 64 entrées par table de commutation.
- C'est une simulation pédagogique : pas de temporisation réelle, pas de reconvergence automatique après une panne.

## Équipe

Projet réalisé à trois, avec Nathan Wilhelm et Oscar Magoules.
