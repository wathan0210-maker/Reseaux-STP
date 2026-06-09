#pragma once

#include <stdlib.h>
#include <stdbool.h>

typedef size_t sommet;

typedef struct arete
{
    sommet s1;
    sommet s2;
    double poids;
} arete;

typedef struct graphe {
    size_t  ordre;              // nombre de sommets
    size_t  nb_aretes;          // arêtes actuellement stockées
    size_t  aretes_capacite;    // capacité allouée du tableau
    arete  *aretes;             // tableau dynamique
} graphe;

static const size_t UNKNOWN_INDEX = -1;

graphe init_graphe();

void deinit_graphe(graphe *g);

size_t ordre(graphe const *g);

size_t nb_aretes(graphe const *g);

void ajouter_sommet(graphe *g);

size_t index_sommet(graphe const *g, sommet s);

arete swap_sommets(arete a);

bool existe_arete(graphe const *g, arete a);

size_t degre(graphe const *g, sommet s);

bool est_regulier(graphe const *g);

void visite_composante_connexe(graphe const *g, sommet s, bool *visite);

bool sont_connectes(graphe const *g, sommet s1, sommet s2);

bool ajouter_arete(graphe *g, arete a);

size_t index_arete(graphe const *g, arete a);

size_t sommets_adjacents(graphe const *g, sommet s, sommet sa[]);

void dijkstra(graphe const *g, sommet source, double const *poids_arete, double *distance_sommet);
/* Fonctions manquantes dans la déclaration originale */
double poids_arete(graphe const *g, arete a);
bool   set_poids_arete(graphe *g, arete a, double poids);