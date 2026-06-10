#pragma once
#include "type.h"
#include "graphe.h"
#include "stp.h"

/* ============================================================
   trame.h — structure et fonctions de la trame Ethernet
   Format réel (norme 802.3) :
   préambule | SFD | @dest | @src | type | data | bourrage | FCS
   7o          1o    6o      6o     2o     0-1500o  0-46o     4o
   ============================================================ */

/* Types Ethernet courants (valeur du champ 'type' sur 2 octets) */
#define ETHER_IPV4  0x0800 // le contenu est un paquet IPv4
#define ETHER_ARP   0x0806 // le contenu est une requête ARP
#define ETHER_IPV6  0x86DD // le contenu est un paquet IPv6

typedef struct {
    unsigned char  preambule[7];    // 7 octets 0xAA : synchronisation de l'horloge du récepteur
    unsigned char  sfd;             // 1 octet 0xAB : Start Frame Delimiter, marque le début des données utiles

    adresse_mac    destination;     // 6 octets : MAC de l'équipement destinataire
    adresse_mac    source;          // 6 octets : MAC de l'équipement source

    unsigned short type;            // 2 octets : indique quel protocole est transporté (IPv4, ARP...)

    unsigned char  data[1500];      // 0 à 1500 octets de données utiles
    int            taille_data;     // longueur réelle des données (pour l'affichage)

    unsigned char  bourrage[46];    // padding : complète si data < 46 octets (taille min Ethernet = 64o)
    int            taille_bourrage; // longueur réelle du bourrage

    unsigned int   fcs;             // 4 octets : Frame Check Sequence, CRC détecteur d'erreurs
    /* le FCS permet au récepteur de vérifier que la trame n'a pas été corrompue pendant le transit
       ici on le simule à 0 (pas de vrai calcul de CRC demandé) */
} trame_ethernet;

/* Crée une trame avec src et dest, initialise tous les autres champs */
trame_ethernet creer_trame(adresse_mac src, adresse_mac dest);

/* Affiche les champs de la trame de façon lisible (pour la démo) */
void afficher_trame_utilisateur(const trame_ethernet *t);

/* Affiche le contenu brut de la trame en hexadécimal, octet par octet */
void afficher_trame_brut(const trame_ethernet *t);

/* Simule l'envoi d'une trame de idx_src vers idx_dest à travers le réseau.
   Respecte les ports STP : ne passe jamais par un port B (bloqué).
   Met à jour automatiquement les tables de commutation des switchs traversés */
void envoyer_trame(size_t idx_src, size_t idx_dest,
                   equipement *eq, size_t nb_eq,
                   graphe *g,
                   contexte_stp *ctx, int nb_sw);