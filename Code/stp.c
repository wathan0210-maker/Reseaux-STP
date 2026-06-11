#include "stp.h"
#include "graphe.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ============================================================
   stp.c — implémentation du protocole Spanning Tree (802.1d)

   Le STP se déroule en 3 phases :
   1. Élection de la racine : le switch avec la plus petite MAC
      (ou priorité) devient la racine de l'arbre.
   2. Calcul du meilleur chemin : chaque switch calcule son coût
      minimal pour atteindre la racine.
   3. Désignation des ports : chaque port reçoit son rôle final
      (R=racine, D=désigné, B=bloqué).
   ============================================================ */

/* ============================================================
   UTILITAIRES
   ============================================================ */

/* Compare deux adresses MAC octet par octet.
   Retourne <0 si a<b, 0 si a==b, >0 si a>b
   (même convention que memcmp) */
static int comparer_mac(const adresse_mac *a, const adresse_mac *b)
{
    return memcmp(a->octets, b->octets, 6);
}

/* Cherche le contexte STP du switch dont l'index dans equipements[] est s.
   Retourne NULL si non trouvé */
static contexte_stp *ctx_par_sommet(contexte_stp *ctx, int nb, sommet s)
{
    for (int i = 0; i < nb; i++)
        if (ctx[i].index_eq == s) return &ctx[i];
    return NULL;
}

/* ============================================================
   INITIALISATION
   Crée un contexte STP pour chaque switch.
   Au départ, chaque switch se croit lui-même la racine.
   ============================================================ */

static int init_contextes(contexte_stp **out, equipement *eq,
                           size_t nb_eq, graphe *g)
{
    /* compter le nombre de switchs */
    int nb_sw = 0;
    for (size_t i = 0; i < nb_eq; i++)
        if (eq[i].type == TYPE_COMMUTATEUR) nb_sw++;

    *out = malloc(nb_sw * sizeof(contexte_stp));
    if (!*out) return 0;

    int idx = 0;
    for (size_t i = 0; i < nb_eq; i++) {
        if (eq[i].type != TYPE_COMMUTATEUR) continue;

        contexte_stp *c = &(*out)[idx++];
        c->index_eq         = (sommet)i;
        c->mac_racine       = eq[i].com.mac;    // se considère lui-même comme racine
        c->prio_racine      = eq[i].com.priorite;
        c->cout_vers_racine = 999999;            // sera mis à jour en phase 2
        c->port_racine      = (sommet)-1;        // inconnu avant phase 2

        /* remplir les ports depuis le graphe (voisins du switch) */
        sommet voisins[MAX_PORTS];
        size_t nb_v = sommets_adjacents(g, (sommet)i, voisins);
        c->nb_ports = (int)nb_v;
        for (size_t p = 0; p < nb_v && p < MAX_PORTS; p++) {
            c->ports[p].voisin = voisins[p];
            c->ports[p].etat   = PORT_INCONNU; // état initial : inconnu
        }
    }
    return nb_sw;
}

/* ============================================================
   PHASE 1 — ÉLECTION DE LA RACINE
   Chaque switch envoie un BPDU qui dit "je me crois racine".
   Quand un switch reçoit un BPDU avec une meilleure racine
   (priorité plus basse, ou à égalité MAC plus petite), il
   adopte cette racine et re-diffuse aux autres.
   visited[] empêche les boucles infinies sur les réseaux cycliques.
   ============================================================ */

/* Déclaration anticipée (nécessaire car envoyer et recevoir s'appellent mutuellement) */
static void phase1_recevoir(contexte_stp *ctx, int nb_sw,
                             equipement *eq, graphe *g,
                             contexte_stp *recepteur,
                             bpdu_racine bpdu, bool visited[]);

/* Envoie un BPDU de phase 1 à tous les voisins switch de l'émetteur
   (sauf le port d'où on vient = port_exclus) */
static void phase1_envoyer(contexte_stp *ctx, int nb_sw,
                            equipement *eq, graphe *g,
                            contexte_stp *emetteur,
                            sommet port_exclus, bool visited[])
{
    bpdu_racine bpdu;
    bpdu.mac_racine    = emetteur->mac_racine;           // racine connue par l'émetteur
    bpdu.prio_racine   = emetteur->prio_racine;
    bpdu.mac_emetteur  = eq[emetteur->index_eq].com.mac; // qui envoie ce BPDU
    bpdu.prio_emetteur = eq[emetteur->index_eq].com.priorite;

    for (int p = 0; p < emetteur->nb_ports; p++) {
        sommet v = emetteur->ports[p].voisin;
        if (v == port_exclus) continue;              // ne pas renvoyer par où on a reçu
        if (eq[v].type != TYPE_COMMUTATEUR) continue; // les stations n'utilisent pas le STP

        contexte_stp *vctx = ctx_par_sommet(ctx, nb_sw, v);
        if (!vctx) continue;
        phase1_recevoir(ctx, nb_sw, eq, g, vctx, bpdu, visited);
    }
}

/* Traite un BPDU de phase 1 reçu par le switch recepteur */
static void phase1_recevoir(contexte_stp *ctx, int nb_sw,
                             equipement *eq, graphe *g,
                             contexte_stp *recepteur,
                             bpdu_racine bpdu, bool visited[])
{
    int idx = (int)(recepteur - ctx);
    if (visited[idx]) return; // déjà traité dans cette vague
    visited[idx] = true;

    /* la racine proposée est-elle meilleure que celle que je connais ?
       règle : priorité plus basse = meilleur, ou à égalité MAC plus petite */
    bool meilleure =
        bpdu.prio_racine < recepteur->prio_racine ||
        (bpdu.prio_racine == recepteur->prio_racine &&
         comparer_mac(&bpdu.mac_racine, &recepteur->mac_racine) < 0);

    if (meilleure) {
        recepteur->mac_racine  = bpdu.mac_racine;  // adopter la nouvelle racine
        recepteur->prio_racine = bpdu.prio_racine;
        phase1_envoyer(ctx, nb_sw, eq, g, recepteur, (sommet)-1, visited); // propager
    }
}

/* Lance la phase 1 : chaque switch diffuse son BPDU initial */
static void phase1_election_racine(contexte_stp *ctx, int nb_sw,
                                    equipement *eq, graphe *g)
{
    printf("  Phase 1 : election de la racine\n");

    for (int i = 0; i < nb_sw; i++) {
        bool visited[nb_sw];
        for (int j = 0; j < nb_sw; j++) visited[j] = false;
        visited[i] = true; // l'émetteur ne se reçoit pas lui-même
        phase1_envoyer(ctx, nb_sw, eq, g, &ctx[i], (sommet)-1, visited);
    }

    /* affichage du résultat : quelle racine chaque switch a-t-il élue ? */
    for (int i = 0; i < nb_sw; i++) {
        printf("    Switch ");
        afficher_mac(eq[ctx[i].index_eq].com.mac);
        printf(" -> racine : ");
        afficher_mac(ctx[i].mac_racine);
        printf(" (prio %d)\n", ctx[i].prio_racine);
    }
}

/* ============================================================
   PHASE 2 — MEILLEUR CHEMIN VERS LA RACINE
   La racine diffuse un BPDU avec coût = 0.
   Chaque switch additionne le poids du lien reçu et garde
   le port par lequel il obtient le coût total le plus faible.
   Ce port deviendra son "port racine" (R).
   ============================================================ */

static void phase2_recevoir(contexte_stp *ctx, int nb_sw,
                             equipement *eq, graphe *g,
                             contexte_stp *recepteur,
                             bpdu_chemin bpdu,
                             sommet port_reception, bool visited[]);

/* Envoie un BPDU de phase 2 à tous les voisins switch */
static void phase2_envoyer(contexte_stp *ctx, int nb_sw,
                            equipement *eq, graphe *g,
                            contexte_stp *emetteur,
                            sommet port_exclus, bool visited[])
{
    bpdu_chemin bpdu;
    bpdu.mac_racine       = emetteur->mac_racine;
    bpdu.cout_vers_racine = emetteur->cout_vers_racine; // coût depuis moi vers la racine
    bpdu.mac_emetteur     = eq[emetteur->index_eq].com.mac;
    bpdu.port_emetteur    = emetteur->port_racine;

    for (int p = 0; p < emetteur->nb_ports; p++) {
        sommet v = emetteur->ports[p].voisin;
        if (v == port_exclus) continue;
        if (eq[v].type != TYPE_COMMUTATEUR) continue;

        contexte_stp *vctx = ctx_par_sommet(ctx, nb_sw, v);
        if (!vctx) continue;
        phase2_recevoir(ctx, nb_sw, eq, g, vctx, bpdu,
                        (sommet)emetteur->index_eq, visited);
    }
}

/* Traite un BPDU de phase 2 reçu sur port_reception */
static void phase2_recevoir(contexte_stp *ctx, int nb_sw,
                             equipement *eq, graphe *g,
                             contexte_stp *recepteur,
                             bpdu_chemin bpdu,
                             sommet port_reception, bool visited[])
{
    int idx = (int)(recepteur - ctx);
    if (visited[idx]) return;
    visited[idx] = true;

    /* calcul du coût total : coût du BPDU reçu + poids du lien qui relie les deux switchs */
    arete  a      = { .s1 = recepteur->index_eq, .s2 = port_reception, .poids = 0 };
    double poids  = poids_arete(g, a);
    int cout_total = bpdu.cout_vers_racine + (int)poids;

    /* comparaison selon les 3 critères du PDF (R, C, T) :
       R = Root ID (MAC de la racine)
       C = Cost (coût vers la racine)
       T = Transmitting ID (MAC de l'émetteur) */
    int cmp_racine = comparer_mac(&bpdu.mac_racine, &recepteur->mac_racine);
    bool meilleur =
        cmp_racine < 0 || // racine plus petite (meilleure)
        (cmp_racine == 0 && cout_total < recepteur->cout_vers_racine) || // même racine, coût plus bas
        (cmp_racine == 0 && cout_total == recepteur->cout_vers_racine && // même coût, émetteur plus petit
         comparer_mac(&bpdu.mac_emetteur, &eq[recepteur->index_eq].com.mac) < 0);

    if (meilleur) {
        recepteur->mac_racine       = bpdu.mac_racine;
        recepteur->cout_vers_racine = cout_total;
        recepteur->port_racine      = port_reception; // ce port devient le port racine candidat
        phase2_envoyer(ctx, nb_sw, eq, g, recepteur, port_reception, visited);
    }
}

/* Lance la phase 2 : seule la vraie racine initie la diffusion avec coût 0 */
static void phase2_chemin_racine(contexte_stp *ctx, int nb_sw,
                                  equipement *eq, graphe *g)
{
    printf("  Phase 2 : calcul du meilleur chemin vers la racine\n");

    /* la vraie racine a cout = 0, pas 999999 */
    for (int i = 0; i < nb_sw; i++)
        if (comparer_mac(&eq[ctx[i].index_eq].com.mac, &ctx[i].mac_racine) == 0)
            ctx[i].cout_vers_racine = 0;

    for (int i = 0; i < nb_sw; i++) {
        if (comparer_mac(&eq[ctx[i].index_eq].com.mac, &ctx[i].mac_racine) != 0)
            continue; // seule la racine initie

        bool visited[nb_sw];
        for (int j = 0; j < nb_sw; j++) visited[j] = false;
        visited[i] = true;
        phase2_envoyer(ctx, nb_sw, eq, g, &ctx[i], (sommet)-1, visited);
    }
}

/* ============================================================
   PHASE 3 — DÉSIGNATION DES PORTS (D / R / B)
   Règles :
   - ports vers des stations → toujours D (jamais bloqués)
   - port par lequel on atteint la racine → R (un seul par switch)
   - sur un lien switch↔switch : le switch avec le plus petit coût
     vers la racine (ou la plus petite MAC à coût égal) → D,
     l'autre côté du lien → B (bloqué pour couper la boucle)
   ============================================================ */

static void phase3_designer_ports(contexte_stp *ctx, int nb_sw, equipement *eq)
{
    printf("  Phase 3 : designation des ports\n");

    /* 3a : tous les ports vers des stations deviennent D */
    for (int i = 0; i < nb_sw; i++)
        for (int p = 0; p < ctx[i].nb_ports; p++)
            if (eq[ctx[i].ports[p].voisin].type == TYPE_HOTE)
                ctx[i].ports[p].etat = PORT_DESIGNE;

    /* 3b : le port qui mène à la racine devient R */
    for (int i = 0; i < nb_sw; i++) {
        sommet pr = ctx[i].port_racine;
        if (pr == (sommet)-1) continue; // la racine n'a pas de port racine
        for (int p = 0; p < ctx[i].nb_ports; p++)
            if (ctx[i].ports[p].voisin == pr)
                { ctx[i].ports[p].etat = PORT_RACINE; break; }
    }

    /* 3c : pour chaque lien switch↔switch encore inconnu,
       décider qui est D et qui est B selon les critères R→C→T */
    for (int i = 0; i < nb_sw; i++) {
        for (int p = 0; p < ctx[i].nb_ports; p++) {
            if (ctx[i].ports[p].etat != PORT_INCONNU) continue; // déjà décidé

            sommet v = ctx[i].ports[p].voisin;
            if (eq[v].type != TYPE_COMMUTATEUR) continue; // déjà géré en 3a

            contexte_stp *autre = ctx_par_sommet(ctx, nb_sw, v);
            if (!autre) continue;

            /* qui a la meilleure position pour être désigné ?
               critères dans l'ordre : R (MAC racine), C (coût), T (MAC émetteur) */
            bool je_gagne;
            int cmp_r = comparer_mac(&ctx[i].mac_racine, &autre->mac_racine);
            if (cmp_r != 0)
                je_gagne = cmp_r < 0; // celui qui connaît la plus petite racine gagne
            else if (ctx[i].cout_vers_racine != autre->cout_vers_racine)
                je_gagne = ctx[i].cout_vers_racine < autre->cout_vers_racine; // coût plus bas gagne
            else
                je_gagne = comparer_mac(&eq[ctx[i].index_eq].com.mac,
                                        &eq[autre->index_eq].com.mac) < 0; // plus petite MAC gagne

            ctx[i].ports[p].etat = je_gagne ? PORT_DESIGNE : PORT_BLOQUE;

            /* on met à jour aussi le port symétrique chez le voisin */
            for (int q = 0; q < autre->nb_ports; q++)
                if (autre->ports[q].voisin == ctx[i].index_eq) {
                    if (autre->ports[q].etat == PORT_INCONNU) // ne pas écraser un R déjà attribué
                        autre->ports[q].etat = je_gagne ? PORT_BLOQUE : PORT_DESIGNE;
                    break;
                }
        }
    }
}

/* ============================================================
   AFFICHAGE DU RÉSULTAT STP
   ============================================================ */

/* Affiche le résultat STP résumé : pour chaque switch, ses ports numérotés */
void afficher_stp(contexte_stp *ctx, size_t nb_sw, equipement *eq)
{
    printf("\n========== RESULTAT STP ==========\n");
    
    for (size_t i = 0; i < nb_sw; i++) {
        
        adresse_mac *mac_sw = &eq[ctx[i].index_eq].com.mac;
        bool est_racine = comparer_mac(mac_sw, &ctx[i].mac_racine) == 0;

        char buf_sw[18];
        snprintf(buf_sw, sizeof(buf_sw), "%02X:%02X:%02X:%02X:%02X:%02X",
                 mac_sw->octets[0], mac_sw->octets[1], mac_sw->octets[2],
                 mac_sw->octets[3], mac_sw->octets[4], mac_sw->octets[5]);

        char buf_racine[18];
        adresse_mac r = ctx[i].mac_racine;
        snprintf(buf_racine, sizeof(buf_racine), "%02X:%02X:%02X:%02X:%02X:%02X",
                 r.octets[0], r.octets[1], r.octets[2],
                 r.octets[3], r.octets[4], r.octets[5]);

        printf("\nSwitch [%u] %s%s\n",
               (unsigned)ctx[i].index_eq, buf_sw,
               est_racine ? " [RACINE]" : "");
        printf("\n  Racine : %s  (cout %d)\n", buf_racine, ctx[i].cout_vers_racine);

        printf("\n  +-------------------+--------+\n");
        printf("  | Voisin (MAC)      |  Port  |\n");
        printf("  +-------------------+--------+\n");

        for (int p = 0; p < ctx[i].nb_ports; p++) {
            sommet v = ctx[i].ports[p].voisin;
            adresse_mac mv = (eq[v].type == TYPE_COMMUTATEUR)
                             ? eq[v].com.mac : eq[v].ht.mac;
            char buf_v[18];
            snprintf(buf_v, sizeof(buf_v), "%02X:%02X:%02X:%02X:%02X:%02X",
                     mv.octets[0], mv.octets[1], mv.octets[2],
                     mv.octets[3], mv.octets[4], mv.octets[5]);
            printf("  | %-17s | %6d |\n", buf_v, p);
        }
        printf("  +-------------------+--------+\n");
    }
    printf("\n(utilisez 'etat <index>' pour le detail d'un equipement)\n\n");
}

/* Affiche le détail des ports STP d'un switch donné par son index dans equipements[].
   Utilisé par la commande interactive 'etat <index>' */
void afficher_etat_ports(contexte_stp *ctx, size_t nb_sw,
                          equipement *eq, size_t idx_eq)
{
    contexte_stp *c = NULL;
    for (size_t i = 0; i < nb_sw; i++)
        if (ctx[i].index_eq == (sommet)idx_eq) { c = &ctx[i]; break; }

    if (!c) {
        printf("L'equipement %u n'est pas un switch ou n'a pas de contexte STP.\n",
               (unsigned)idx_eq);
        return;
    }

    adresse_mac *mac_sw = &eq[idx_eq].com.mac;
    bool est_racine = comparer_mac(mac_sw, &c->mac_racine) == 0;

    char buf_sw[18];
    snprintf(buf_sw, sizeof(buf_sw), "%02X:%02X:%02X:%02X:%02X:%02X",
             mac_sw->octets[0], mac_sw->octets[1], mac_sw->octets[2],
             mac_sw->octets[3], mac_sw->octets[4], mac_sw->octets[5]);

    char buf_racine[18];
    adresse_mac r = c->mac_racine;
    snprintf(buf_racine, sizeof(buf_racine), "%02X:%02X:%02X:%02X:%02X:%02X",
             r.octets[0], r.octets[1], r.octets[2],
             r.octets[3], r.octets[4], r.octets[5]);

    printf("\n=== Etat des ports du switch [%u] %s%s ===\n",
           (unsigned)idx_eq, buf_sw, est_racine ? " [RACINE]" : "");
    printf("  Racine connue : %s  (cout %d)\n\n", buf_racine, c->cout_vers_racine);

    printf("  +--------------+--------+\n");
    printf("  |     Etat     |  Port  |\n");
    printf("  +--------------+--------+\n");

    for (int p = 0; p < c->nb_ports; p++) {
        
        const char *label;
        
        switch (c->ports[p].etat) {
            case PORT_DESIGNE: label = "D (designe)  "; break;
            case PORT_RACINE:  label = "R (racine)   "; break;
            case PORT_BLOQUE:  label = "B (bloque)   "; break;
            default:           label = "? (inconnu)  "; break;
        }
        
        printf("  | %s | %6d |\n", label, p);
    }
    printf("  +--------------+--------+\n");
}

/* ============================================================
   POINT D'ENTRÉE PRINCIPAL
   ============================================================ */

/* Lance les 3 phases STP sur le réseau, remplit *out_ctx.
   Retourne le nombre de switchs (0 si aucun ou erreur) */
int lancer_stp(equipement *eq, size_t nb_eq, graphe *g, contexte_stp **out_ctx)
{
    printf("========== LANCEMENT DU PROTOCOLE STP ==========\n\n");

    contexte_stp *ctx = NULL;
    int nb_sw = init_contextes(&ctx, eq, nb_eq, g);
    if (nb_sw == 0) { printf("Aucun commutateur.\n"); return 0; }

    phase1_election_racine(ctx, nb_sw, eq, g); // élire la racine
    printf("\n");
    phase2_chemin_racine(ctx, nb_sw, eq, g);   // calculer les coûts
    printf("\n");
    phase3_designer_ports(ctx, nb_sw, eq);     // attribuer les rôles aux ports

    *out_ctx = ctx; // on garde le contexte en mémoire pour l'affichage et l'envoi de trames
    return nb_sw;
}