#ifndef TYPE_H
#define TYPE_H

#include <stdio.h>
#include <string.h>

/* ============================================================
   type.h — structures de base du réseau local
   Définit les adresses, équipements et le réseau lui-même.
   ============================================================ */

typedef struct {
    unsigned char octets[6]; // 6 octets pour l'adresse MAC : XX:XX:XX:XX:XX:XX
} adresse_mac;

typedef struct {
    unsigned char octets[4]; // 4 octets pour l'adresse IPv4 : X.X.X.X
} adresse_ipv4;

typedef struct {
    adresse_mac  mac; // adresse physique de la station
    adresse_ipv4 ip;  // adresse réseau de la station (sert uniquement à identifier)
} hote; // une station = un poste type ordinateur avec une adresse mac et une adresse ip

#define MAX_ENTREES_TABLE 64 // taille max de la table de commutation d'un switch

typedef struct {
    adresse_mac mac;    // adresse MAC de l'équipement connecté sur ce port
    int         port;   // numéro du port physique du switch
    int         valide; // 1 = entrée occupée, 0 = case libre
} entree_table;
/* une entrée dans la table de commutation :
   quand une trame passe, le switch note sur quel port
   il a vu cette adresse MAC pour la première fois */

typedef struct {
    entree_table entrees[MAX_ENTREES_TABLE]; // tableau des associations MAC→port
    int          nb_entrees;                 // nombre d'entrées actuellement remplies
} table_commutation;
// la table de commutation d'un switch : associe des adresses MAC à des ports

typedef struct {
    adresse_mac      mac;      // adresse physique du switch
    int              nbPorts;  // nombre de ports disponibles sur le switch
    int              priorite; // priorité utilisée par le protocole STP (plus bas = prioritaire)
    table_commutation table;   // table d'association MAC→port, vide au démarrage
} commutateur;
/* un switch : équipement réseau qui reçoit des trames et les redirige
   intelligemment grâce à sa table de commutation */

typedef struct {
    enum { TYPE_HOTE, TYPE_COMMUTATEUR } type; // distingue une station d'un switch
    union {
        hote        ht;  // utilisé si type == TYPE_HOTE
        commutateur com; // utilisé si type == TYPE_COMMUTATEUR
    };
} equipement;
/* un équipement est soit une station soit un switch
   on utilise une union pour éviter de gaspiller de la mémoire :
   un seul des deux champs est actif à la fois */

#define MAX_EQUIPEMENTS 32 // nombre maximum d'équipements dans un réseau local

typedef struct {
    char       nom[64];                        // nom du réseau (max 63 caractères + '\0')
    equipement equipements[MAX_EQUIPEMENTS];   // tableau de tous les équipements
    int        nb_equipements;                 // nombre d'équipements actuellement stockés
} reseau_local;
/* un réseau local : regroupe tous les équipements (stations et switchs) */

/* Création */
equipement   creer_hote(adresse_mac mac, adresse_ipv4 ip);
equipement   creer_commutateur(adresse_mac mac, int nb_ports, int priorite);
reseau_local creer_reseauLocal(const char *nom);

/* Affichage */
void afficher_mac(adresse_mac mac);               // ex : AA:BB:CC:DD:EE:FF
void afficher_ipv4(adresse_ipv4 ip);              // ex : 192.168.1.1
void afficher_table(const table_commutation *t);  // tableau MAC→port d'un switch
void afficher_hote(const hote *h);
void afficher_commutateur(const commutateur *c);
void afficher_equipement(const equipement *e);    // dispatch selon le type

#endif