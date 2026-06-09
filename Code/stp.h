#pragma once

#include "type.h"
#include "graphe.h"
#include <stdbool.h>
#include <stdint.h>

/* ============================================================
   ÉTAT D'UN PORT après STP
   D = Designated (désigné, ouvert)
   R = Root (port racine, ouvert)
   B = Blocked (bloqué)
   ? = inconnu (état initial)
   ============================================================ */
typedef enum {
    PORT_INCONNU   = '?',
    PORT_DESIGNE   = 'D',
    PORT_RACINE    = 'R',
    PORT_BLOQUE    = 'B'
} etat_port;

/* ============================================================
   TABLE DES PORTS D'UN COMMUTATEUR
   index = numéro de port (= indice dans le graphe du voisin)
   ============================================================ */
#define MAX_PORTS 32

typedef struct {
    sommet    voisin;       /* indice du voisin dans le tableau equipements */
    etat_port etat;
} port_stp;

/* ============================================================
   CONTEXTE STP D'UN COMMUTATEUR
   Stocké séparément pour ne pas modifier commutateur dans type.h
   ============================================================ */
typedef struct {
    sommet        index_eq;         /* indice dans equipements[]          */
    adresse_mac   mac_racine;       /* MAC du switch racine connu          */
    int           prio_racine;      /* priorité de la racine connue        */
    int           cout_vers_racine; /* coût cumulé depuis moi → racine     */
    sommet        port_racine;      /* index du port vers la racine        */
    port_stp      ports[MAX_PORTS];
    int           nb_ports;
} contexte_stp;

/* ============================================================
   TRAMES BPDU
   ============================================================ */

/* BPDU phase 1 : qui est la racine ? */
typedef struct {
    adresse_mac mac_racine;
    int         prio_racine;
    adresse_mac mac_emetteur;
    int         prio_emetteur;
} bpdu_racine;

/* BPDU phase 2 : quel est le meilleur chemin vers la racine ? */
typedef struct {
    adresse_mac mac_racine;
    int         cout_vers_racine;
    adresse_mac mac_emetteur;
    sommet      port_emetteur;
} bpdu_chemin;

/* ============================================================
   API PUBLIQUE
   ============================================================ */

/* Point d'entrée principal : lance le STP complet sur le réseau */
int lancer_stp(equipement *eq, size_t nb_eq, graphe *g, contexte_stp **out_ctx);

/* Affichage du résultat STP */
void afficher_stp(contexte_stp *ctx, size_t nb_switch, equipement *eq);