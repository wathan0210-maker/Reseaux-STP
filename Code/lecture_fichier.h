#pragma once
#include <stddef.h>
#include "type.h"
#include "graphe.h"

/* ============================================================
   lecture_fichier.h — chargement d'un réseau depuis un fichier
   Format attendu :
     ligne 1  : nb_equipements nb_liens
     suivantes: type;mac;... (2=switch, 1=station)
     suivantes: idx1;idx2;poids (liens entre équipements)
   ============================================================ */

/* Convertit la chaîne "AA:BB:CC:DD:EE:FF" en struct adresse_mac */
adresse_mac  parser_mac(const char *chaine);

/* Convertit la chaîne "192.168.1.1" en struct adresse_ipv4 */
adresse_ipv4 parser_ip(const char *chaine);

/* Lit la première ligne du fichier : nb équipements et nb liens */
void lire_entete(FILE *f, size_t *nb_eq, size_t *nb_liens);

/* Lit une ligne d'équipement et remplit la structure correspondante */
void lire_equipement(const char *ligne, equipement *eq, graphe *g);

/* Lit toutes les lignes d'équipements et alloue le tableau eq[] */
int lire_equipements(FILE *f, size_t nb_eq, equipement **eq, graphe *g);

/* Lit une ligne de lien et l'ajoute au graphe */
void lire_lien(const char *ligne, graphe *g);

/* Lit toutes les lignes de liens */
void lire_liens(FILE *f, size_t nb_liens, graphe *g);

/* Fonction principale : ouvre le fichier, lit tout, retourne nb équipements */
size_t lire_fichier(const char *chemin, equipement **eq, graphe *g);