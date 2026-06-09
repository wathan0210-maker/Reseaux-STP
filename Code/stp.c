#include "stp.h"
#include "graphe.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ============================================================
   UTILITAIRES
   ============================================================ */


   // permet de designer le switch qui sera racine parmis les switchs ayant la meme priorité
   // l'adresse MAC la plus petite l'emporte alors

static int comparer_mac(const adresse_mac *a, const adresse_mac *b)
{
    return memcmp(a->octets, b->octets, 6);
}

    //  Chaque switch possède une structure contexte_stp contenant toutes les informations STP le concernant.
 
    //Retourne :
    //  - un pointeur vers le contexte trouvé
    //  - NULL si aucun contexte ne correspond
static contexte_stp *ctx_par_sommet(contexte_stp *ctx, int nb, sommet s)
{
    for (int i = 0; i < nb; i++)
        if (ctx[i].index_eq == s) return &ctx[i];
    return NULL;
}

/* ============================================================
   INITIALISATION
   Un contexte par commutateur. Chacun se croit racine au départ.
   ============================================================ */

   /* * Au démarrage, chaque switch :
 *   - se considère comme racine
 *   - connaît uniquement ses voisins
 *   - ne connaît aucun chemin vers une autre racine
 * */

static int init_contextes(contexte_stp **out, equipement *eq,
                           size_t nb_eq, graphe *g)
{
    int nb_sw = 0;
    for (size_t i = 0; i < nb_eq; i++)
        if (eq[i].type == TYPE_COMMUTATEUR) nb_sw++;

    *out = malloc(nb_sw * sizeof(contexte_stp));
    if (!*out) return 0;

    int idx = 0;
    for (size_t i = 0; i < nb_eq; i++)
    {
        if (eq[i].type != TYPE_COMMUTATEUR) continue;

        contexte_stp *c     = &(*out)[idx++];
        c->index_eq         = (sommet)i;
        c->mac_racine       = eq[i].com.mac;   /* se croit racine */
        c->prio_racine      = eq[i].com.priorite;
        c->cout_vers_racine = 999999; /* sera mis à jour en phase 2 */
        c->port_racine      = (sommet)-1;       /* inconnu */

        // Récupération des voisins
        sommet voisins[MAX_PORTS];
        size_t nb_v = sommets_adjacents(g, (sommet)i, voisins);
        c->nb_ports = (int)nb_v;
        for (size_t p = 0; p < nb_v && p < MAX_PORTS; p++)
        {
            c->ports[p].voisin = voisins[p];
            c->ports[p].etat   = PORT_INCONNU;
        }
    }
    return nb_sw;
}

/* ============================================================
   PHASE 1 — ÉLECTION DE LA RACINE
   Propagation par diffusion récursive avec visited[] anti-boucle.
   ============================================================ */

/* Déclaration anticipée */
static void phase1_recevoir(contexte_stp *ctx, int nb_sw,
                             equipement *eq, graphe *g,
                             contexte_stp *recepteur,
                             bpdu_racine bpdu,
                             bool visited[]);

static void phase1_envoyer(contexte_stp *ctx, int nb_sw,
                            equipement *eq, graphe *g,
                            contexte_stp *emetteur,
                            sommet port_exclus,
                            bool visited[])
{
    /* Construction du BPDU contenant l'information racine */
    bpdu_racine bpdu;
    bpdu.mac_racine    = emetteur->mac_racine;
    bpdu.prio_racine   = emetteur->prio_racine;
    bpdu.mac_emetteur  = eq[emetteur->index_eq].com.mac;
    bpdu.prio_emetteur = eq[emetteur->index_eq].com.priorite;
    /* Envoi vers tous les voisins */
    for (int p = 0; p < emetteur->nb_ports; p++)
    {
        sommet v = emetteur->ports[p].voisin;
        if (v == port_exclus) continue;
        if (eq[v].type != TYPE_COMMUTATEUR) continue;

        contexte_stp *vctx = ctx_par_sommet(ctx, nb_sw, v);
        if (!vctx) continue;
        phase1_recevoir(ctx, nb_sw, eq, g, vctx, bpdu, visited);
    }
}

static void phase1_recevoir(contexte_stp *ctx, int nb_sw,
                             equipement *eq, graphe *g,
                             contexte_stp *recepteur,
                             bpdu_racine bpdu,
                             bool visited[])
{
    int idx = (int)(recepteur - ctx);
    if (visited[idx]) return;
    visited[idx] = true;

    /* Meilleure racine : priorité plus basse, ou à égalité MAC plus petite */
    bool meilleure =
        bpdu.prio_racine < recepteur->prio_racine ||
        (bpdu.prio_racine == recepteur->prio_racine &&
         comparer_mac(&bpdu.mac_racine, &recepteur->mac_racine) < 0);

    if (meilleure)
    {
        recepteur->mac_racine  = bpdu.mac_racine;
        recepteur->prio_racine = bpdu.prio_racine;
        phase1_envoyer(ctx, nb_sw, eq, g, recepteur, (sommet)-1, visited);
    }
}

static void phase1_election_racine(contexte_stp *ctx, int nb_sw,
                                    equipement *eq, graphe *g)
{
    printf("  Phase 1 : election de la racine\n");

    for (int i = 0; i < nb_sw; i++)
    {
        bool visited[nb_sw];
        for (int j = 0; j < nb_sw; j++) visited[j] = false;
        visited[i] = true;
        phase1_envoyer(ctx, nb_sw, eq, g, &ctx[i], (sommet)-1, visited);
    }

    for (int i = 0; i < nb_sw; i++)
    {
        printf("    Switch ");
        afficher_mac(eq[ctx[i].index_eq].com.mac);
        printf(" -> racine : ");
        afficher_mac(ctx[i].mac_racine);
        printf(" (prio %d)\n", ctx[i].prio_racine);
    }
}

/* ============================================================
   PHASE 2 — MEILLEUR CHEMIN VERS LA RACINE
   La racine diffuse coût 0 ; chaque switch cumule le poids du lien.
   ============================================================ */

static void phase2_recevoir(contexte_stp *ctx, int nb_sw,
                             equipement *eq, graphe *g,
                             contexte_stp *recepteur,
                             bpdu_chemin bpdu,
                             sommet port_reception,
                             bool visited[]);

static void phase2_envoyer(contexte_stp *ctx, int nb_sw,
                            equipement *eq, graphe *g,
                            contexte_stp *emetteur,
                            sommet port_exclus,
                            bool visited[])
{
    bpdu_chemin bpdu;
    bpdu.mac_racine       = emetteur->mac_racine;
    bpdu.cout_vers_racine = emetteur->cout_vers_racine;
    bpdu.mac_emetteur     = eq[emetteur->index_eq].com.mac;
    bpdu.port_emetteur    = emetteur->port_racine;

    for (int p = 0; p < emetteur->nb_ports; p++)
    {
        sommet v = emetteur->ports[p].voisin;
        if (v == port_exclus) continue;
        if (eq[v].type != TYPE_COMMUTATEUR) continue;

        contexte_stp *vctx = ctx_par_sommet(ctx, nb_sw, v);
        if (!vctx) continue;
        phase2_recevoir(ctx, nb_sw, eq, g, vctx, bpdu,
                        (sommet)emetteur->index_eq, visited);
    }
}

static void phase2_recevoir(contexte_stp *ctx, int nb_sw,
                             equipement *eq, graphe *g,
                             contexte_stp *recepteur,
                             bpdu_chemin bpdu,
                             sommet port_reception,
                             bool visited[])
{
    int idx = (int)(recepteur - ctx);
    if (visited[idx]) return;
    visited[idx] = true;

    /* Poids du lien entre récepteur et émetteur */
    arete a = { .s1 = recepteur->index_eq, .s2 = port_reception, .poids = 0 };
    double poids = poids_arete(g, a);
    int cout_total = bpdu.cout_vers_racine + (int)poids;

    bool meilleur =
        comparer_mac(&bpdu.mac_racine, &recepteur->mac_racine) < 0 ||
        (comparer_mac(&bpdu.mac_racine, &recepteur->mac_racine) == 0 &&
         cout_total < recepteur->cout_vers_racine);

    if (meilleur)
    {
        recepteur->mac_racine       = bpdu.mac_racine;
        recepteur->cout_vers_racine = cout_total;
        recepteur->port_racine      = port_reception;
        phase2_envoyer(ctx, nb_sw, eq, g, recepteur, port_reception, visited);
    }
}

static void phase2_chemin_racine(contexte_stp *ctx, int nb_sw,
                                  equipement *eq, graphe *g)
{
    printf("  Phase 2 : calcul du meilleur chemin vers la racine\n");

    /* Remettre le cout de la vraie racine a 0 */
    for (int i = 0; i < nb_sw; i++)
        if (comparer_mac(&eq[ctx[i].index_eq].com.mac, &ctx[i].mac_racine) == 0)
            ctx[i].cout_vers_racine = 0;

    for (int i = 0; i < nb_sw; i++)
    {
        /* Seule la vraie racine initie */
        if (comparer_mac(&eq[ctx[i].index_eq].com.mac,
                         &ctx[i].mac_racine) != 0) continue;

        bool visited[nb_sw];
        for (int j = 0; j < nb_sw; j++) visited[j] = false;
        visited[i] = true;
        phase2_envoyer(ctx, nb_sw, eq, g, &ctx[i], (sommet)-1, visited);
    }
}

/* ============================================================
   PHASE 3 — DÉSIGNATION DES PORTS (D / R / B)
   - Ports vers stations          → toujours D
   - port_racine de chaque switch → R
   - Liens switch↔switch restants : le switch avec le plus petit
     coût vers la racine (ou MAC plus petite) → D, l'autre → B
   ============================================================ */

static void phase3_designer_ports(contexte_stp *ctx, int nb_sw,
                                   equipement *eq)
{
    printf("  Phase 3 : designation des ports\n");

    /* 3a : ports vers stations → D */
    for (int i = 0; i < nb_sw; i++)
        for (int p = 0; p < ctx[i].nb_ports; p++)
            if (eq[ctx[i].ports[p].voisin].type == TYPE_HOTE)
                ctx[i].ports[p].etat = PORT_DESIGNE;

    /* 3b : port_racine → R */
    for (int i = 0; i < nb_sw; i++)
    {
        sommet pr = ctx[i].port_racine;
        if (pr == (sommet)-1) continue;
        for (int p = 0; p < ctx[i].nb_ports; p++)
            if (ctx[i].ports[p].voisin == pr)
                { ctx[i].ports[p].etat = PORT_RACINE; break; }
    }

    /* 3c : liens switch↔switch encore inconnus */
    for (int i = 0; i < nb_sw; i++)
    {
        for (int p = 0; p < ctx[i].nb_ports; p++)
        {
            if (ctx[i].ports[p].etat != PORT_INCONNU) continue;

            sommet v = ctx[i].ports[p].voisin;
            if (eq[v].type != TYPE_COMMUTATEUR) continue;

            contexte_stp *autre = ctx_par_sommet(ctx, nb_sw, v);
            if (!autre) continue;

            bool je_gagne;
            if (ctx[i].cout_vers_racine != autre->cout_vers_racine)
                je_gagne = ctx[i].cout_vers_racine < autre->cout_vers_racine;
            else if (ctx[i].prio_racine != autre->prio_racine)
                je_gagne = ctx[i].prio_racine < autre->prio_racine;
            else
                je_gagne = comparer_mac(&eq[ctx[i].index_eq].com.mac,
                                        &eq[autre->index_eq].com.mac) < 0;

            ctx[i].ports[p].etat = je_gagne ? PORT_DESIGNE : PORT_BLOQUE;

            /* Marquer le port symétrique chez le voisin */
            for (int q = 0; q < autre->nb_ports; q++)
                if (autre->ports[q].voisin == ctx[i].index_eq)
                {
                    if (autre->ports[q].etat == PORT_INCONNU)
                        autre->ports[q].etat = je_gagne ? PORT_BLOQUE : PORT_DESIGNE;
                    break;
                }
        }
    }
}

/* ============================================================
   AFFICHAGE
   ============================================================ */

void afficher_stp(contexte_stp *ctx, size_t nb_sw, equipement *eq)
{
    printf("\n========== RESULTAT STP ==========\n");
    for (size_t i = 0; i < nb_sw; i++)
    {
        adresse_mac *mac_sw = &eq[ctx[i].index_eq].com.mac;
        bool est_racine = comparer_mac(mac_sw, &ctx[i].mac_racine) == 0;

        printf("\nSwitch ");
        afficher_mac(*mac_sw);
        if (est_racine) printf(" [RACINE]");
        printf("\n  Racine : ");
        afficher_mac(ctx[i].mac_racine);
        printf("  cout=%d\n", ctx[i].cout_vers_racine);

        printf("  +---------------------------+-----------+\n");
        printf("  | Voisin                    | Etat port |\n");
        printf("  +---------------------------+-----------+\n");

        for (int p = 0; p < ctx[i].nb_ports; p++)
        {
            sommet v = ctx[i].ports[p].voisin;
            printf("  | ");
            if (eq[v].type == TYPE_COMMUTATEUR)
                afficher_mac(eq[v].com.mac);
            else
                afficher_mac(eq[v].ht.mac);

            const char *label;
            switch (ctx[i].ports[p].etat) {
                case PORT_DESIGNE: label = "D (designe)"; break;
                case PORT_RACINE:  label = "R (racine) "; break;
                case PORT_BLOQUE:  label = "B (bloque) "; break;
                default:           label = "? (inconnu)"; break;
            }
            printf(" | %s |\n", label);
        }
        printf("  +---------------------------+-----------+\n");
    }
}

/* ============================================================
   POINT D'ENTRÉE
   ============================================================ */

int lancer_stp(equipement *eq, size_t nb_eq, graphe *g, contexte_stp **out_ctx)
{
    printf("========== LANCEMENT DU PROTOCOLE STP ==========\n\n");

    contexte_stp *ctx = NULL;
    int nb_sw = init_contextes(&ctx, eq, nb_eq, g);
    if (nb_sw == 0) { printf("Aucun commutateur.\n"); return 0; }

    phase1_election_racine(ctx, nb_sw, eq, g);
    printf("\n");
    phase2_chemin_racine(ctx, nb_sw, eq, g);
    printf("\n");
    phase3_designer_ports(ctx, nb_sw, eq);

    *out_ctx = ctx;
    return nb_sw;
}