#include "trame.h"
#include <stdio.h>
#include <string.h>

/* ============================================================
   CRÉATION
   Remplit tous les champs conformément au format réel (PDF).
   Préambule et SFD sont initialisés automatiquement.
   Bourrage calculé automatiquement (données vides par défaut).
   FCS simulé à 0 (pas de CRC réel demandé).
   ============================================================ */

trame_ethernet creer_trame(adresse_mac src, adresse_mac dest)
{
    trame_ethernet t;

    /* Préambule : 7 octets 0xAA (10101010) */
    memset(t.preambule, 0xAA, 7);

    /* SFD : 1 octet 0xAB (10101011) */
    t.sfd = 0xAB;

    /* Adresses */
    t.destination = dest;
    t.source      = src;

    /* Type par défaut non défini */
    t.type = 0x0000;

    /* Données vides */
    memset(t.data, 0, sizeof(t.data));
    t.taille_data = 0;

    /* Bourrage maximal (données vides = 46 octets de bourrage) */
    memset(t.bourrage, 0, sizeof(t.bourrage));
    t.taille_bourrage = 46;

    /* FCS simulé */
    t.fcs = 0x00000000;

    return t;
}

/* ============================================================
   AFFICHAGE UTILISATEUR
   Présente chaque champ de façon lisible.
   ============================================================ */

void afficher_trame_utilisateur(const trame_ethernet *t)
{
    printf("========== TRAME ETHERNET ==========\n");

    printf("Preambule  : ");
    for (int i = 0; i < 7; i++) printf("%02X ", t->preambule[i]);
    printf("\n");

    printf("SFD        : %02X\n", t->sfd);

    printf("Source     : ");
    afficher_mac(t->source);
    printf("\n");

    printf("Destination: ");
    afficher_mac(t->destination);
    printf("\n");

    printf("Type       : 0x%04X", t->type);
    switch (t->type) {
        case ETHER_IPV4: printf(" (IPv4)"); break;
        case ETHER_ARP:  printf(" (ARP)");  break;
        case ETHER_IPV6: printf(" (IPv6)"); break;
        default: break;
    }
    printf("\n");

    printf("Donnees    : %d octet(s)\n", t->taille_data);
    printf("Bourrage   : %d octet(s)\n", t->taille_bourrage);
    printf("FCS        : 0x%08X (simule)\n", t->fcs);
    printf("=====================================\n");
}

/* ============================================================
   AFFICHAGE HEXADÉCIMAL BRUT
   Dump octet par octet dans l'ordre du câble.
   ============================================================ */

void afficher_trame_brut(const trame_ethernet *t)
{
    unsigned char buf[7 + 1 + 6 + 6 + 2 + 1500 + 46 + 4];
    int pos = 0;

    memcpy(buf + pos, t->preambule, 7);              pos += 7;
    buf[pos++] = t->sfd;
    memcpy(buf + pos, t->destination.octets, 6);     pos += 6;
    memcpy(buf + pos, t->source.octets, 6);          pos += 6;
    buf[pos++] = (t->type >> 8) & 0xFF;
    buf[pos++] =  t->type       & 0xFF;
    memcpy(buf + pos, t->data, t->taille_data);      pos += t->taille_data;
    memcpy(buf + pos, t->bourrage, t->taille_bourrage); pos += t->taille_bourrage;
    buf[pos++] =  t->fcs        & 0xFF;
    buf[pos++] = (t->fcs >>  8) & 0xFF;
    buf[pos++] = (t->fcs >> 16) & 0xFF;
    buf[pos++] = (t->fcs >> 24) & 0xFF;

    int total = pos;

    printf("Dump hexadecimal (%d octets) :\n", total);
    for (int i = 0; i < total; i++) {
        if (i % 16 == 0) printf("\n  %04X : ", i);
        printf("%02X ", buf[i]);
    }
    printf("\n");

    printf("\nLegende :\n");
    printf("  [0-6]    Preambule (7o : 0xAA)\n");
    printf("  [7]      SFD (1o : 0xAB)\n");
    printf("  [8-13]   Destination MAC (6o)\n");
    printf("  [14-19]  Source MAC (6o)\n");
    printf("  [20-21]  Type Ethernet (2o)\n");
    printf("  [22-..]  Donnees + bourrage\n");
    printf("  [fin]    FCS/CRC (4o)\n");
}

/* ============================================================
   ENVOI DE TRAME ENTRE DEUX STATIONS
   Suit les ports ouverts (D et R) après STP.
   Les ports bloqués (B) sont ignorés.
   ============================================================ */

/* Trouve l'index du contexte STP pour un switch donné */
static int ctx_index(contexte_stp *ctx, int nb_sw, size_t idx_eq)
{
    for (int i = 0; i < nb_sw; i++)
        if (ctx[i].index_eq == (sommet)idx_eq) return i;
    return -1;
}

/* Retourne l'état du port du switch vers un voisin donné */
static etat_port etat_vers(contexte_stp *ctx, int ci, size_t voisin_eq)
{
    for (int p = 0; p < ctx[ci].nb_ports; p++)
        if (ctx[ci].ports[p].voisin == (sommet)voisin_eq)
            return ctx[ci].ports[p].etat;
    return PORT_INCONNU;
}

/* Propagation récursive de la trame à travers les switchs */

/* ============================================================
   APPRENTISSAGE DE LA TABLE DE COMMUTATION
   Quand une trame passe par un switch, il note :
   "la MAC source vient du port idx_port_entree"
   Si la MAC est déjà connue, on met juste le port à jour.
   ============================================================ */

static void apprendre_mac(commutateur *sw,
                           adresse_mac mac_src,
                           int port_entree)
{
    table_commutation *t = &sw->table;

    /* Vérifier si la MAC est déjà dans la table */
    for (int i = 0; i < MAX_ENTREES_TABLE; i++) {
        if (t->entrees[i].valide &&
            memcmp(t->entrees[i].mac.octets, mac_src.octets, 6) == 0) {
            t->entrees[i].port = port_entree; /* mise à jour du port */
            return;
        }
    }

    /* Ajouter dans la première case libre */
    for (int i = 0; i < MAX_ENTREES_TABLE; i++) {
        if (!t->entrees[i].valide) {
            t->entrees[i].mac    = mac_src;
            t->entrees[i].port   = port_entree;
            t->entrees[i].valide = 1;
            t->nb_entrees++;
            return;
        }
    }
    /* Table pleine : on ignore (comportement réel = éviction LRU) */
}

static int propager(trame_ethernet *trame,
                    size_t idx_switch,
                    size_t idx_precedent,
                    equipement *eq, size_t nb_eq,
                    graphe *g,
                    contexte_stp *ctx, int nb_sw,
                    bool visited[], int prof)
{
    int ci = ctx_index(ctx, nb_sw, idx_switch);
    if (ci < 0 || visited[idx_switch]) return 0;
    visited[idx_switch] = true;

    /* Apprentissage : noter la MAC source et le port d'entrée */
    if (idx_precedent != (size_t)-1) {
        /* Trouver le numéro de port local correspondant à idx_precedent */
        int port_entree = -1;
        for (int p = 0; p < ctx[ci].nb_ports; p++) {
            if (ctx[ci].ports[p].voisin == (sommet)idx_precedent) {
                port_entree = p;
                break;
            }
        }
        if (port_entree >= 0)
            apprendre_mac(&eq[idx_switch].com, trame->source, port_entree);
    }

    printf("%*s[Switch ", prof * 2, "");
    afficher_mac(eq[idx_switch].com.mac);
    printf("]\n");

    sommet voisins[64];
    size_t nb_v = sommets_adjacents(g, (sommet)idx_switch, voisins);

    for (size_t p = 0; p < nb_v; p++)
    {
        sommet v = voisins[p];
        if (v == (sommet)idx_precedent) continue;

        etat_port ep = etat_vers(ctx, ci, (size_t)v);

        if (ep == PORT_BLOQUE) {
            printf("%*s  Port vers ", prof * 2, "");
            afficher_mac(eq[v].type == TYPE_COMMUTATEUR
                         ? eq[v].com.mac : eq[v].ht.mac);
            printf(" : BLOQUE (trame ignoree)\n");
            continue;
        }

        /* Destination directement connectée ? */
        if (eq[v].type == TYPE_HOTE &&
            memcmp(eq[v].ht.mac.octets, trame->destination.octets, 6) == 0)
        {
            printf("%*s  --> Trame livree a ", prof * 2, "");
            afficher_mac(eq[v].ht.mac);
            printf(" !\n");
            return 1;
        }

        /* Propager vers un switch voisin */
        if (eq[v].type == TYPE_COMMUTATEUR) {
            const char *label = (ep == PORT_DESIGNE) ? "D" :
                                (ep == PORT_RACINE)  ? "R" : "?";
            printf("%*s  Port %s --> switch ", prof * 2, "", label);
            afficher_mac(eq[v].com.mac);
            printf("\n");
            if (propager(trame, (size_t)v, idx_switch,
                         eq, nb_eq, g, ctx, nb_sw, visited, prof + 1))
                return 1;
        }
    }
    return 0;
}

void envoyer_trame(size_t idx_src, size_t idx_dest,
                   equipement *eq, size_t nb_eq,
                   graphe *g,
                   contexte_stp *ctx, int nb_sw)
{
    if (idx_src >= nb_eq || idx_dest >= nb_eq ||
        eq[idx_src].type  != TYPE_HOTE ||
        eq[idx_dest].type != TYPE_HOTE ||
        idx_src == idx_dest)
    {
        printf("Paramètres invalides.\n");
        return;
    }

    trame_ethernet trame = creer_trame(eq[idx_src].ht.mac,
                                       eq[idx_dest].ht.mac);

    printf("\n========== ENVOI DE TRAME ==========\n");
    afficher_trame_utilisateur(&trame);
    printf("\nTrajet :\n");
    printf("  [Station ");
    afficher_mac(eq[idx_src].ht.mac);
    printf("]\n");

    bool visited[nb_eq];
    for (size_t i = 0; i < nb_eq; i++) visited[i] = false;
    visited[idx_src] = true;

    sommet voisins[64];
    size_t nb_v = sommets_adjacents(g, (sommet)idx_src, voisins);

    int livre = 0;
    for (size_t p = 0; p < nb_v && !livre; p++) {
        sommet v = voisins[p];
        if (eq[v].type == TYPE_COMMUTATEUR)
            livre = propager(&trame, (size_t)v, idx_src,
                             eq, nb_eq, g, ctx, nb_sw,
                             visited, 1);
    }

    if (!livre)
        printf("  Trame non livree (chemin bloque ou destination injoignable).\n");

    printf("=====================================\n\n");
}