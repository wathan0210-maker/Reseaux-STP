#include "trame.h"
#include <stdio.h>
#include <string.h>

/* ============================================================
   trame.c — création, affichage et envoi de trames Ethernet
   ============================================================ */

/* ============================================================
   CRÉATION
   ============================================================ */

trame_ethernet creer_trame(adresse_mac src, adresse_mac dest)
{
    trame_ethernet t;

    memset(t.preambule, 0xAA, 7);
    t.sfd = 0xAB;

    t.destination = dest;
    t.source      = src;

    t.type = 0x0000;

    memset(t.data, 0, sizeof(t.data));
    t.taille_data = 0;

    memset(t.bourrage, 0, sizeof(t.bourrage));
    t.taille_bourrage = 46;

    t.fcs = 0x00000000;

    return t;
}

/* ============================================================
   AFFICHAGE UTILISATEUR
   ============================================================ */

void afficher_trame_utilisateur(const trame_ethernet *t)
{
    printf("  +-------------+-------------------------------------------+\n");
    printf("  | Preambule   | ");
    for (int i = 0; i < 7; i++) printf("%02X ", t->preambule[i]);
    printf("|\n");
    printf("  | SFD         | %02X                                        |\n", t->sfd);

    char buf[18];
    snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X",
             t->source.octets[0], t->source.octets[1], t->source.octets[2],
             t->source.octets[3], t->source.octets[4], t->source.octets[5]);
    printf("  | Source      | %-41s |\n", buf);

    snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X",
             t->destination.octets[0], t->destination.octets[1], t->destination.octets[2],
             t->destination.octets[3], t->destination.octets[4], t->destination.octets[5]);
    printf("  | Destination | %-41s |\n", buf);

    char type_str[32];
    switch (t->type) {
        case ETHER_IPV4: snprintf(type_str, sizeof(type_str), "0x%04X (IPv4)", t->type); break;
        case ETHER_ARP:  snprintf(type_str, sizeof(type_str), "0x%04X (ARP)",  t->type); break;
        case ETHER_IPV6: snprintf(type_str, sizeof(type_str), "0x%04X (IPv6)", t->type); break;
        default:         snprintf(type_str, sizeof(type_str), "0x%04X",        t->type); break;
    }
    printf("  | Type        | %-41s |\n", type_str);
    printf("  | Donnees     | %-41d |\n", t->taille_data);
    printf("  | Bourrage    | %-41d |\n", t->taille_bourrage);
    printf("  | FCS         | 0x%08X (simule)                    |\n", t->fcs);
    printf("  +-------------+-------------------------------------------+\n");
}

/* ============================================================
   AFFICHAGE HEXADÉCIMAL BRUT
   ============================================================ */

void afficher_trame_brut(const trame_ethernet *t)
{
    unsigned char buf[7 + 1 + 6 + 6 + 2 + 1500 + 46 + 4];
    int pos = 0;

    memcpy(buf + pos, t->preambule, 7);                 pos += 7;
    buf[pos++] = t->sfd;
    memcpy(buf + pos, t->destination.octets, 6);        pos += 6;
    memcpy(buf + pos, t->source.octets, 6);             pos += 6;
    buf[pos++] = (t->type >> 8) & 0xFF;
    buf[pos++] =  t->type       & 0xFF;
    memcpy(buf + pos, t->data, t->taille_data);         pos += t->taille_data;
    memcpy(buf + pos, t->bourrage, t->taille_bourrage); pos += t->taille_bourrage;
    buf[pos++] =  t->fcs        & 0xFF;
    buf[pos++] = (t->fcs >>  8) & 0xFF;
    buf[pos++] = (t->fcs >> 16) & 0xFF;
    buf[pos++] = (t->fcs >> 24) & 0xFF;

    printf("Dump hexadecimal (%d octets) :\n", pos);
    for (int i = 0; i < pos; i++) {
        if (i % 16 == 0) printf("\n  %04X : ", i);
        printf("%02X ", buf[i]);
    }
    printf("\n\nLegende :\n");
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

static int ctx_index(contexte_stp *ctx, int nb_sw, size_t idx_eq)
{
    for (int i = 0; i < nb_sw; i++)
        if (ctx[i].index_eq == (sommet)idx_eq) return i;
    return -1;
}

static etat_port etat_vers(contexte_stp *ctx, int ci, size_t voisin_eq)
{
    for (int p = 0; p < ctx[ci].nb_ports; p++)
        if (ctx[ci].ports[p].voisin == (sommet)voisin_eq)
            return ctx[ci].ports[p].etat;
    return PORT_INCONNU;
}

static void apprendre_mac(commutateur *sw, adresse_mac mac_src, int port_entree)
{
    table_commutation *t = &sw->table;

    for (int i = 0; i < MAX_ENTREES_TABLE; i++) {
        if (t->entrees[i].valide &&
            memcmp(t->entrees[i].mac.octets, mac_src.octets, 6) == 0) {
            t->entrees[i].port = port_entree;
            return;
        }
    }
    for (int i = 0; i < MAX_ENTREES_TABLE; i++) {
        if (!t->entrees[i].valide) {
            t->entrees[i].mac    = mac_src;
            t->entrees[i].port   = port_entree;
            t->entrees[i].valide = 1;
            t->nb_entrees++;
            return;
        }
    }
}

/* Formate une adresse MAC dans un buffer statique (pour printf inline) */
static void fmt_mac(char *buf, adresse_mac m)
{
    snprintf(buf, 18, "%02X:%02X:%02X:%02X:%02X:%02X",
             m.octets[0], m.octets[1], m.octets[2],
             m.octets[3], m.octets[4], m.octets[5]);
}

/* ============================================================
   PROPAGATION RÉCURSIVE DE LA TRAME
   Affichage vertical avec flèches :

     Station  AA:BB:CC:DD:EE:FF
         |
         v  [port D]
     Switch   11:22:33:44:55:66
         |
         v  [port R]
     Switch   ...
         |
         v
     Station  FF:EE:DD:CC:BB:AA  << LIVREE
   ============================================================ */

static int propager(trame_ethernet *trame,
                    size_t idx_switch,
                    size_t idx_precedent,
                    equipement *eq, size_t nb_eq,
                    graphe *g,
                    contexte_stp *ctx, int nb_sw,
                    bool visited[])
{
    int ci = ctx_index(ctx, nb_sw, idx_switch);
    if (ci < 0 || visited[idx_switch]) return 0;
    visited[idx_switch] = true;

    /* apprentissage */
    if (idx_precedent != (size_t)-1) {
        int port_entree = -1;
        for (int p = 0; p < ctx[ci].nb_ports; p++)
            if (ctx[ci].ports[p].voisin == (sommet)idx_precedent)
                { port_entree = p; break; }
        if (port_entree >= 0)
            apprendre_mac(&eq[idx_switch].com, trame->source, port_entree);
    }

    char mac[18];
    fmt_mac(mac, eq[idx_switch].com.mac);
    printf("  Switch   %s\n", mac);

    sommet voisins[64];
    size_t nb_v = sommets_adjacents(g, (sommet)idx_switch, voisins);

    for (size_t p = 0; p < nb_v; p++) {
        sommet v = voisins[p];
        if (v == (sommet)idx_precedent) continue;

        etat_port ep = etat_vers(ctx, ci, (size_t)v);

        if (ep == PORT_BLOQUE) {
            char mac_v[18];
            fmt_mac(mac_v, eq[v].type == TYPE_COMMUTATEUR
                           ? eq[v].com.mac : eq[v].ht.mac);
            printf("  ~~~~~~~~~~ port B bloque vers %s ~~~~~~~~~~\n", mac_v);
            continue;
        }

        /* destination directement connectée */
        if (eq[v].type == TYPE_HOTE &&
            memcmp(eq[v].ht.mac.octets, trame->destination.octets, 6) == 0) {
            char mac_dest[18];
            fmt_mac(mac_dest, eq[v].ht.mac);
            const char *label = (ep == PORT_DESIGNE) ? "D" :
                                (ep == PORT_RACINE)  ? "R" : "?";
            printf("      |\n");
            printf("      v  [port %s]\n", label);
            printf("  Station  %s  << LIVREE\n", mac_dest);
            return 1;
        }

        /* switch voisin */
        if (eq[v].type == TYPE_COMMUTATEUR) {
            const char *label = (ep == PORT_DESIGNE) ? "D" :
                                (ep == PORT_RACINE)  ? "R" : "?";
            printf("      |\n");
            printf("      v  [port %s]\n", label);
            if (propager(trame, (size_t)v, idx_switch,
                         eq, nb_eq, g, ctx, nb_sw, visited))
                return 1;
        }
    }
    return 0;
}

/* ============================================================
   ENVOI DE TRAME — POINT D'ENTRÉE
   ============================================================ */

void envoyer_trame(size_t idx_src, size_t idx_dest,
                   equipement *eq, size_t nb_eq,
                   graphe *g, contexte_stp *ctx, int nb_sw)
{
    if (idx_src >= nb_eq || idx_dest >= nb_eq ||
        eq[idx_src].type  != TYPE_HOTE ||
        eq[idx_dest].type != TYPE_HOTE ||
        idx_src == idx_dest) {
        printf("\nParametres invalides.\n\n");
        return;
    }

    char mac_src[18], mac_dest[18];
    fmt_mac(mac_src,  eq[idx_src].ht.mac);
    fmt_mac(mac_dest, eq[idx_dest].ht.mac);

    /* ── ALLER ─────────────────────────────────── */

    trame_ethernet trame_aller = creer_trame(eq[idx_src].ht.mac, eq[idx_dest].ht.mac);

    printf("\n========== PING ALLER : %s --> %s ==========\n\n", mac_src, mac_dest);
    afficher_trame_utilisateur(&trame_aller);

    printf("\nTrajet aller :\n\n");
    printf("  Station  %s\n", mac_src);
    printf("      |\n");
    printf("      v\n");

    bool visited_aller[nb_eq];
    for (size_t i = 0; i < nb_eq; i++) visited_aller[i] = false;
    visited_aller[idx_src] = true;

    sommet voisins[64];
    size_t nb_v = sommets_adjacents(g, (sommet)idx_src, voisins);

    int livre_aller = 0;
    for (size_t p = 0; p < nb_v && !livre_aller; p++) {
        sommet v = voisins[p];
        if (eq[v].type == TYPE_COMMUTATEUR)
            livre_aller = propager(&trame_aller, (size_t)v, idx_src,
                                   eq, nb_eq, g, ctx, nb_sw, visited_aller);
    }

    if (!livre_aller) {
        printf("  Trame non livree (chemin bloque ou destination injoignable).\n");
        printf("\n=================================================\n\n");
        return;
    }

    /* tables après l'aller */
    printf("\nTables de commutation apres l'aller :\n");
    for (size_t i = 0; i < nb_eq; i++) {
        if (eq[i].type != TYPE_COMMUTATEUR) continue;
        if (eq[i].com.table.nb_entrees == 0) continue;
        char sw_mac[18];
        fmt_mac(sw_mac, eq[i].com.mac);
        printf("\n  Switch [%u] %s :\n", (unsigned)i, sw_mac);
        afficher_table(&eq[i].com.table);
    }

    /* ── RETOUR ────────────────────────────────── */

    trame_ethernet trame_retour = creer_trame(eq[idx_dest].ht.mac, eq[idx_src].ht.mac);

    printf("\n========== PING RETOUR : %s --> %s ==========\n\n", mac_dest, mac_src);
    afficher_trame_utilisateur(&trame_retour);

    printf("\nTrajet retour :\n\n");
    printf("  Station  %s\n", mac_dest);
    printf("      |\n");
    printf("      v\n");

    bool visited_retour[nb_eq];
    for (size_t i = 0; i < nb_eq; i++) visited_retour[i] = false;
    visited_retour[idx_dest] = true;

    sommet voisins_dest[64];
    size_t nb_v_dest = sommets_adjacents(g, (sommet)idx_dest, voisins_dest);

    int livre_retour = 0;
    for (size_t p = 0; p < nb_v_dest && !livre_retour; p++) {
        sommet v = voisins_dest[p];
        if (eq[v].type == TYPE_COMMUTATEUR)
            livre_retour = propager(&trame_retour, (size_t)v, idx_dest,
                                    eq, nb_eq, g, ctx, nb_sw, visited_retour);
    }

    if (!livre_retour)
        printf("  Trame retour non livree.\n");

    /* tables après le retour */
    printf("\nTables de commutation apres le retour :\n");
    for (size_t i = 0; i < nb_eq; i++) {
        if (eq[i].type != TYPE_COMMUTATEUR) continue;
        if (eq[i].com.table.nb_entrees == 0) continue;
        char sw_mac[18];
        fmt_mac(sw_mac, eq[i].com.mac);
        printf("\n  Switch [%u] %s :\n", (unsigned)i, sw_mac);
        afficher_table(&eq[i].com.table);
    }

    printf("\n=================================================\n\n");
}