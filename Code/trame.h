#pragma once
#include "type.h"
#include "graphe.h"
#include "stp.h"

/* ============================================================
   TRAME ETHERNET — conforme au format réel (sujet PDF)
   préambule | SFD | @dest | @src | type | data | bourrage | FCS
   7o          1o    6o      6o     2o     0-1500o  0-46o     4o
   ============================================================ */

#define ETHER_IPV4  0x0800
#define ETHER_ARP   0x0806
#define ETHER_IPV6  0x86DD

typedef struct {
    unsigned char  preambule[7];    /* synchronisation     : 0xAA x 7    */
    unsigned char  sfd;             /* Start Frame Delimit : 0xAB         */
    adresse_mac    destination;     /* adresse MAC dest    : 6 octets     */
    adresse_mac    source;          /* adresse MAC source  : 6 octets     */
    unsigned short type;            /* protocole embarqué  : 2 octets     */
    unsigned char  data[1500];      /* données utiles      : 0-1500 o     */
    int            taille_data;     /* longueur réelle des données         */
    unsigned char  bourrage[46];    /* padding             : 0-46 octets  */
    int            taille_bourrage; /* longueur réelle du bourrage         */
    unsigned int   fcs;             /* Frame Check Sequence (CRC) : 4 o   */
} trame_ethernet;

/* Création */
trame_ethernet creer_trame(adresse_mac src, adresse_mac dest);

/* Affichage lisible "utilisateur" */
void afficher_trame_utilisateur(const trame_ethernet *t);

/* Affichage hexadécimal brut octet par octet */
void afficher_trame_brut(const trame_ethernet *t);

/* Envoi simulé d'une trame entre deux stations via le réseau (respecte STP) */
void envoyer_trame(size_t idx_src, size_t idx_dest,
                   equipement *eq, size_t nb_eq,
                   graphe *g,
                   contexte_stp *ctx, int nb_sw);