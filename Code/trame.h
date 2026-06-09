#pragma once
#include "type.h"
#include "graphe.h"
#include "stp.h"

/* ============================================================
   TRAME ETHERNET 
   préambule | SFD | @dest | @src | type | data | bourrage | FCS
   7o          1o    6o      6o     2o     0-1500o  0-46o     4o
   ============================================================ */

#define ETHER_IPV4  0x0800
#define ETHER_ARP   0x0806
#define ETHER_IPV6  0x86DD

typedef struct {
    unsigned char  preambule[7];    /* synchronisation 7 octets 10101010  fais un peu comme une horloge  */
    unsigned char  sfd;             /* début de l’info utile 1 octet 10101011  */
    //sert à délimiter formellement le début des champs d’adresse et des données


    adresse_mac    destination;     /* adresse MAC dest    : 6 octets     */
    adresse_mac    source;          /* adresse MAC source  : 6 octets     */
    unsigned short type;            /*  indique quel protocole est concerné par le message  : 2 octets     */
    unsigned char  data[1500];      /* données utiles      : 0-1500 o     */
    int            taille_data;     /* longueur réelle des données    */
    unsigned char  bourrage[46];    /* completion / padding pour combler si reste des octets "vides": 0-46 octets  */
    int            taille_bourrage; /* longueur réelle du bourrage  */
    unsigned int   fcs;             /*  code polynomial détecteur d’erreurs : 4 octets  */
    /*permet au récepteur de détecter des erreurs de transmission. 
    Si le FCS reçu ne correspond pas au calcul effectué sur les données reçues, 
    la trame est considérée corrompue et peut être ignorée ou demandée 
    à être retransmise selon le protocole supérieur
    */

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