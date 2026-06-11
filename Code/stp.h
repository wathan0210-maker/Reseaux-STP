#pragma once

#include "type.h"
#include "graphe.h"
#include <stdbool.h>
#include <stdint.h>

/* ============================================================
   stp.h — protocole Spanning Tree (STP / 802.1d)
   Le STP supprime les boucles dans le réseau en bloquant
   certains ports, tout en garantissant que tous les équipements
   restent accessibles.
   ============================================================ */

/* --- États possibles d'un port après convergence STP ----- */
typedef enum {
    PORT_INCONNU = '?', // état initial avant le STP
    PORT_DESIGNE = 'D', // port ouvert, retransmet les trames
    PORT_RACINE  = 'R', // port ouvert, chemin le plus court vers la racine
    PORT_BLOQUE  = 'B'  // port fermé, bloqué pour éviter les boucles
} etat_port;

#define MAX_PORTS 32 // nombre maximum de ports par switch dans le contexte STP

/* Un port vu par le STP : son voisin et son état */
typedef struct {
    sommet      voisin;   // index de l'équipement connecté à ce port
    etat_port   etat;     // D, R ou B après convergence
} port_stp;

/* Contexte STP d'un switch : tout ce qu'il sait sur lui-même et la racine.
   Stocké séparément de la struct commutateur pour ne pas modifier type.h */
typedef struct {
    sommet      index_eq;         // index de ce switch dans le tableau equipements[]
    adresse_mac mac_racine;       // MAC du switch qu'il considère comme racine
    int         prio_racine;      // priorité de cette racine
    int         cout_vers_racine; // coût cumulé pour atteindre la racine (somme des poids des liens)
    sommet      port_racine;      // index du voisin par lequel on atteint la racine
    port_stp    ports[MAX_PORTS]; // état de chaque port après STP
    int         nb_ports;         // nombre de ports réels de ce switch
} contexte_stp;

/* --- Trames BPDU (Bridge Protocol Data Unit) ------------- */
/* Les switchs s'échangent ces messages pour se synchroniser */

/* BPDU de phase 1 : "qui est la racine ?" */
typedef struct {
    adresse_mac mac_racine;    // MAC du switch racine selon l'émetteur
    int         prio_racine;   // priorité de cette racine
    adresse_mac mac_emetteur;  // MAC du switch qui envoie ce BPDU
    int         prio_emetteur; // priorité de l'émetteur
} bpdu_racine;

/* BPDU de phase 2 : "quel est le coût pour atteindre la racine ?" */
typedef struct {
    adresse_mac mac_racine;       // MAC de la racine connue
    int         cout_vers_racine; // coût cumulé depuis l'émetteur jusqu'à la racine
    adresse_mac mac_emetteur;     // MAC du switch émetteur (= Transmitting ID du PDF)
    sommet      port_emetteur;    // port racine de l'émetteur
} bpdu_chemin;

/* --- API publique ----------------------------------------- */

/* Lance le protocole STP complet (3 phases) sur le réseau.
   Retourne le nombre de switchs, remplit *out_ctx avec les résultats */
int lancer_stp(equipement *eq, size_t nb_eq, graphe *g, contexte_stp **out_ctx);

/* Affiche le résultat STP : pour chaque switch, l'état de chaque port */
void afficher_stp(contexte_stp *ctx, size_t nb_sw, equipement *eq);

/* Affiche le détail des ports STP d'un équipement (commande 'etat <index>') */
void afficher_etat_ports(contexte_stp *ctx, size_t nb_sw,
                          equipement *eq, size_t idx_eq);