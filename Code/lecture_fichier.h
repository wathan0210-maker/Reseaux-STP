#pragma once
#include <stddef.h>
#include "type.h"
#include "graphe.h"

adresse_mac parser_mac(const char *chaine);
adresse_ipv4 parser_ip(const char *chaine);

void lire_entete(FILE *f, size_t *nb_eq, size_t *nb_liens);
void lire_equipement(const char *ligne, equipement *eq, graphe *g);
int  lire_equipements(FILE *f, size_t nb_eq, equipement **eq, graphe *g);
void lire_lien(const char *ligne, graphe *g);
void lire_liens(FILE *f, size_t nb_liens, graphe *g);
size_t lire_fichier(const char *chemin, equipement **eq, graphe *g);