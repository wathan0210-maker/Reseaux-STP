#include "trame.h"
#include <stdio.h>
#include <string.h>

/* ============================================================
   trame.c — création, affichage et envoi de trames Ethernet
   ============================================================ */

/* ============================================================
   CRÉATION
   Initialise tous les champs de la trame.
   Le préambule et le SFD sont des valeurs fixes définies par la norme.
   ============================================================ */

trame_ethernet creer_trame(adresse_mac src, adresse_mac dest)
{
    trame_ethernet t;

    memset(t.preambule, 0xAA, 7); // 7 octets 0xAA = 10101010 (synchronisation)
    t.sfd = 0xAB;                 // 1 octet 0xAB = 10101011 (début des données)

    t.destination = dest;
    t.source      = src;

    t.type = 0x0000; // type non défini par défaut (on ne transporte pas de vraies données)

    memset(t.data, 0, sizeof(t.data)); // données vides
    t.taille_data = 0;

    memset(t.bourrage, 0, sizeof(t.bourrage));
    t.taille_bourrage = 46; // données vides → bourrage maximal pour atteindre 64 octets min

    t.fcs = 0x00000000; // CRC simulé à 0 (pas de vrai calcul demandé)

    return t;
}

/* ============================================================
   AFFICHAGE UTILISATEUR
   Présente chaque champ de façon lisible pour la démonstration.
   ============================================================ */

void afficher_trame_utilisateur(const trame_ethernet *t)
{
    printf("========== TRAME ETHERNET ==========\n");

    printf("Preambule  : ");
    for (int i = 0; i < 7; i++) printf("%02X ", t->preambule[i]); // 7 fois 0xAA
    printf("\n");

    printf("SFD        : %02X\n", t->sfd); // doit afficher AB

    printf("Source     : ");
    afficher_mac(t->source);
    printf("\n");

    printf("Destination: ");
    afficher_mac(t->destination);
    printf("\n");

    printf("Type       : 0x%04X", t->type); // affiche le protocole en hexadécimal
    switch (t->type) {
        case ETHER_IPV4: printf(" (IPv4)"); break;
        case ETHER_ARP:  printf(" (ARP)");  break;
        case ETHER_IPV6: printf(" (IPv6)"); break;
        default: break; // type inconnu ou non défini
    }
    printf("\n");

    printf("Donnees    : %d octet(s)\n", t->taille_data);
    printf("Bourrage   : %d octet(s)\n", t->taille_bourrage);
    printf("FCS        : 0x%08X (simule)\n", t->fcs);
    printf("=====================================\n");
}

/* ============================================================
   AFFICHAGE HEXADÉCIMAL BRUT
   Assemble la trame dans l'ordre du câble et l'affiche
   octet par octet, 16 par ligne avec une légende.
   ============================================================ */

void afficher_trame_brut(const trame_ethernet *t)
{
    unsigned char buf[7 + 1 + 6 + 6 + 2 + 1500 + 46 + 4]; // taille max d'une trame
    int pos = 0;

    /* assemblage dans l'ordre exact du câble */
    memcpy(buf + pos, t->preambule, 7);               pos += 7;
    buf[pos++] = t->sfd;
    memcpy(buf + pos, t->destination.octets, 6);      pos += 6;
    memcpy(buf + pos, t->source.octets, 6);           pos += 6;
    buf[pos++] = (t->type >> 8) & 0xFF; // octet de poids fort du type
    buf[pos++] =  t->type       & 0xFF; // octet de poids faible du type
    memcpy(buf + pos, t->data, t->taille_data);       pos += t->taille_data;
    memcpy(buf + pos, t->bourrage, t->taille_bourrage); pos += t->taille_bourrage;
    buf[pos++] =  t->fcs        & 0xFF; // FCS en little-endian
    buf[pos++] = (t->fcs >>  8) & 0xFF;
    buf[pos++] = (t->fcs >> 16) & 0xFF;
    buf[pos++] = (t->fcs >> 24) & 0xFF;

    printf("Dump hexadecimal (%d octets) :\n", pos);
    for (int i = 0; i < pos; i++) {
        if (i % 16 == 0) printf("\n  %04X : ", i); // offset en début de ligne
        printf("%02X ", buf[i]);
    }
    printf("\n");

    /* légende pour retrouver chaque champ */
    printf("\nLegende :\n");
    printf("  [0-6]    Preambule (7o : 0xAA x7)\n");
    printf("  [7]      SFD (1o : 0xAB)\n");
    printf("  [8-13]   Destination MAC (6o)\n");
    printf("  [14-19]  Source MAC (6o)\n");
    printf("  [20-21]  Type Ethernet (2o)\n");
    printf("  [22-..]  Donnees + bourrage\n");
    printf("  [fin]    FCS/CRC (4o)\n");
}

/* ============================================================
   ENVOI DE TRAME — FONCTIONS INTERNES
   ============================================================ */

/* Retourne l'index dans ctx[] du switch à l'index idx_eq dans equipements[].
   Retourne -1 si ce n'est pas un switch ou s'il n'est pas trouvé */
static int ctx_index(contexte_stp *ctx, int nb_sw, size_t idx_eq)
{
    for (int i = 0; i < nb_sw; i++)
        if (ctx[i].index_eq == (sommet)idx_eq) return i;
    return -1;
}

/* Retourne l'état STP du port du switch (ctx[ci]) vers le voisin voisin_eq.
   Retourne PORT_INCONNU si le port n'est pas trouvé */
static etat_port etat_vers(contexte_stp *ctx, int ci, size_t voisin_eq)
{
    for (int p = 0; p < ctx[ci].nb_ports; p++)
        if (ctx[ci].ports[p].voisin == (sommet)voisin_eq)
            return ctx[ci].ports[p].etat;
    return PORT_INCONNU;
}

/* ============================================================
   APPRENTISSAGE DE LA TABLE DE COMMUTATION
   Quand une trame entre dans un switch par le port port_entree,
   le switch note : "la MAC source est accessible via ce port".
   Si la MAC est déjà connue, on met simplement le port à jour.
   ============================================================ */

static void apprendre_mac(commutateur *sw, adresse_mac mac_src, int port_entree)
{
    table_commutation *t = &sw->table;

    /* vérifier si la MAC est déjà dans la table */
    for (int i = 0; i < MAX_ENTREES_TABLE; i++) {
        if (t->entrees[i].valide &&
            memcmp(t->entrees[i].mac.octets, mac_src.octets, 6) == 0) {
            t->entrees[i].port = port_entree; // mise à jour du port
            return;
        }
    }

    /* sinon, ajouter dans la première case libre */
    for (int i = 0; i < MAX_ENTREES_TABLE; i++) {
        if (!t->entrees[i].valide) {
            t->entrees[i].mac    = mac_src;
            t->entrees[i].port   = port_entree;
            t->entrees[i].valide = 1; // marquer la case comme occupée
            t->nb_entrees++;
            return;
        }
    }
    /* si la table est pleine, on ignore (dans un vrai switch : éviction LRU) */
}

/* ============================================================
   PROPAGATION RÉCURSIVE DE LA TRAME
   La trame avance de switch en switch en suivant les ports ouverts.
   Un port bloqué (B) stoppe la propagation dans cette direction.
   visited[] évite de repasser deux fois par le même switch.
   ============================================================ */

static int propager(trame_ethernet *trame,
                    size_t idx_switch,    // switch actuel
                    size_t idx_precedent, // switch d'où on vient (pour ne pas rebrousser)
                    equipement *eq, size_t nb_eq,
                    graphe *g,
                    contexte_stp *ctx, int nb_sw,
                    bool visited[], int prof) // prof = profondeur pour l'indentation
{
    int ci = ctx_index(ctx, nb_sw, idx_switch);
    if (ci < 0 || visited[idx_switch]) return 0; // switch inconnu ou déjà visité
    visited[idx_switch] = true;

    /* apprentissage : ce switch apprend d'où vient la MAC source */
    if (idx_precedent != (size_t)-1) {
        int port_entree = -1;
        for (int p = 0; p < ctx[ci].nb_ports; p++)
            if (ctx[ci].ports[p].voisin == (sommet)idx_precedent)
                { port_entree = p; break; }
        if (port_entree >= 0)
            apprendre_mac(&eq[idx_switch].com, trame->source, port_entree);
    }

    printf("%*s[Switch ", prof * 2, ""); // indentation pour visualiser la profondeur
    afficher_mac(eq[idx_switch].com.mac);
    printf("]\n");

    sommet voisins[64];
    size_t nb_v = sommets_adjacents(g, (sommet)idx_switch, voisins);

    for (size_t p = 0; p < nb_v; p++) {
        sommet v = voisins[p];
        if (v == (sommet)idx_precedent) continue; // ne pas rebrousser chemin

        etat_port ep = etat_vers(ctx, ci, (size_t)v);

        if (ep == PORT_BLOQUE) {
            /* port bloqué par le STP : la trame ne passe pas */
            printf("%*s  Port vers ", prof * 2, "");
            afficher_mac(eq[v].type == TYPE_COMMUTATEUR ? eq[v].com.mac : eq[v].ht.mac);
            printf(" : BLOQUE (trame ignoree)\n");
            continue;
        }

        /* la destination est directement connectée à ce switch ? */
        if (eq[v].type == TYPE_HOTE &&
            memcmp(eq[v].ht.mac.octets, trame->destination.octets, 6) == 0) {
            printf("%*s  --> Trame livree a ", prof * 2, "");
            afficher_mac(eq[v].ht.mac);
            printf(" !\n");
            return 1; // succès : la trame est arrivée
        }

        /* propager vers le switch voisin */
        if (eq[v].type == TYPE_COMMUTATEUR) {
            const char *label = (ep == PORT_DESIGNE) ? "D" :
                                (ep == PORT_RACINE)  ? "R" : "?";
            printf("%*s  Port %s --> switch ", prof * 2, "", label);
            afficher_mac(eq[v].com.mac);
            printf("\n");
            if (propager(trame, (size_t)v, idx_switch,
                         eq, nb_eq, g, ctx, nb_sw, visited, prof + 1))
                return 1; // la trame a été livrée plus loin dans la récursion
        }
    }
    return 0; // trame non livrée par ce chemin
}

/* ============================================================
   ENVOI DE TRAME — POINT D'ENTRÉE
   ============================================================ */

/* Simule l'envoi d'une trame de la station idx_src vers idx_dest.
   Vérifie que les deux index sont bien des stations.
   Affiche le trajet complet de la trame. */
void envoyer_trame(size_t idx_src, size_t idx_dest,
                   equipement *eq, size_t nb_eq,
                   graphe *g, contexte_stp *ctx, int nb_sw)
{
    /* vérifications de base */
    if (idx_src >= nb_eq || idx_dest >= nb_eq ||
        eq[idx_src].type  != TYPE_HOTE ||
        eq[idx_dest].type != TYPE_HOTE ||
        idx_src == idx_dest) {
        printf("Parametres invalides.\n");
        return;
    }

    /* création de la trame avec les bonnes adresses MAC */
    trame_ethernet trame = creer_trame(eq[idx_src].ht.mac, eq[idx_dest].ht.mac);

    printf("\n========== ENVOI DE TRAME ==========\n");
    afficher_trame_utilisateur(&trame); // afficher la trame avant envoi

    printf("\nTrajet :\n");
    printf("  [Station ");
    afficher_mac(eq[idx_src].ht.mac);
    printf("]\n");

    /* tableau anti-boucle : un switch ne sera traversé qu'une seule fois */
    bool visited[nb_eq];
    for (size_t i = 0; i < nb_eq; i++) visited[i] = false;
    visited[idx_src] = true; // la source est déjà "visitée"

    /* trouver les switchs directement connectés à la station source */
    sommet voisins[64];
    size_t nb_v = sommets_adjacents(g, (sommet)idx_src, voisins);

    int livre = 0;
    for (size_t p = 0; p < nb_v && !livre; p++) {
        sommet v = voisins[p];
        if (eq[v].type == TYPE_COMMUTATEUR) // on entre dans le réseau par ce switch
            livre = propager(&trame, (size_t)v, idx_src,
                             eq, nb_eq, g, ctx, nb_sw, visited, 1);
    }

    if (!livre)
        printf("  Trame non livree (chemin bloque ou destination injoignable).\n");

    printf("=====================================\n\n");
}