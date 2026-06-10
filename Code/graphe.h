#pragma once

#include <stdlib.h>
#include <stdbool.h>

/* ============================================================
   graphe.h — structure de graphe non orienté pondéré
   Un graphe représente la topologie du réseau :
   chaque sommet = un équipement, chaque arête = un câble.
   ============================================================ */

typedef size_t sommet; // un sommet est simplement son index dans le tableau

typedef struct arete {
    sommet s1;    // premier équipement du lien
    sommet s2;    // deuxième équipement du lien
    double poids; // coût du lien 
} arete;

typedef struct graphe {
    size_t  ordre;           // nombre de sommets (équipements)
    size_t  nb_aretes;       // nombre de liens actuellement stockés
    size_t  aretes_capacite; // capacité allouée du tableau (doublée si besoin)
    arete  *aretes;          // tableau dynamique des liens
} graphe;

static const size_t UNKNOWN_INDEX = -1; // valeur sentinelle = "non trouvé"

/* Création / destruction */
graphe init_graphe();                  // graphe vide, capacité initiale = 8
void   deinit_graphe(graphe *g);       // libère la mémoire allouée

/* Accesseurs */
size_t ordre(graphe const *g);         // nombre de sommets
size_t nb_aretes(graphe const *g);     // nombre d'arêtes

/* Sommets */
void   ajouter_sommet(graphe *g);      // incrémente le compteur de sommets
size_t index_sommet(graphe const *g, sommet s); // retourne s si valide, UNKNOWN_INDEX sinon

/* Arêtes */
arete  swap_sommets(arete a);          // retourne l'arête avec s1 et s2 inversés (utile pour normaliser)
bool   existe_arete(graphe const *g, arete a);   // (s1,s2) et (s2,s1) sont équivalents
bool   ajouter_arete(graphe *g, arete a);        // refuse les doublons, réalloue si nécessaire
size_t index_arete(graphe const *g, arete a);    // index dans le tableau, UNKNOWN_INDEX si absent
double poids_arete(graphe const *g, arete a);    // retourne le poids, 0.0 si arête inconnue
bool   set_poids_arete(graphe *g, arete a, double poids); // modifie le poids d'un lien existant

/* Voisinage */
size_t degre(graphe const *g, sommet s);         // nombre de voisins de s
size_t sommets_adjacents(graphe const *g, sommet s, sommet sa[]); // remplit sa[] avec les voisins de s

/* Connexité */
bool est_regulier(graphe const *g);              // true si tous les sommets ont le même degré
void visite_composante_connexe(graphe const *g, sommet s, bool *visite); // DFS depuis s
bool sont_connectes(graphe const *g, sommet s1, sommet s2); // true si s1 et s2 sont reliés

/* Algorithme de plus court chemin */
void dijkstra(graphe const *g, sommet source,
              double const *poids_arete,    // tableau des poids indexé par position d'arête
              double *distance_sommet);     // résultat : distance minimale depuis source vers chaque sommet