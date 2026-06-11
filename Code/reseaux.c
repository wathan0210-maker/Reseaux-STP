#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "type.h"
#include "graphe.h"
#include "lecture_fichier.h"
#include "stp.h"
#include "trame.h"

/* ============================================================
   reseaux.c — simulateur de réseau local en mode interactif
   L'utilisateur tape des commandes dans un shell minimaliste.
   Toutes les données du réseau sont stockées dans des variables
   globales statiques (visibles seulement dans ce fichier).
   ============================================================ */

/* --- État global ----------------------------------------- */

static graphe        g;
static equipement   *eq     = NULL;
static size_t        nb_eq  = 0;
static int reseau_charge     = 0;

static contexte_stp *ctx_stp  = NULL;
static int           nb_sw    = 0;
static int           stp_lance = 0;

/* --- Utilitaires ----------------------------------------- */

int verifier_charge(void)
{
    if (!reseau_charge)
    {
        printf("\nAucun reseau charge. Utilisez : charger <fichier>\n\n");
        return 0;
    }
    return 1;
}

int tokeniser(char *ligne, char *tokens[], int max)
{
    int n = 0;
    char *tok = strtok(ligne, " \t\n");
    while (tok && n < max) {
        tokens[n++] = tok;
        tok = strtok(NULL, " \t\n");
    }
    return n;
}

int verifier_stp(void) {
    if (!stp_lance) {
        printf("\nSTP non lance. Utilisez : 'stp'\n\n");
        return 0;
    }
    return 1;
}

/* --- Commandes ------------------------------------------- */

void cmd_charger(int argc, char *argv[])
{
    if (argc < 1)
    {
        printf("\nUsage : charger <fichier.cfg>\n\n");
        return;
    }

    if (reseau_charge)
    {
        free(eq);
        deinit_graphe(&g);
    }

    /* réinitialiser le STP : il ne correspond plus au nouveau réseau */
    if (stp_lance)
    {
        free(ctx_stp);
        ctx_stp   = NULL;
        nb_sw     = 0;
        stp_lance = 0;
    }

    g     = init_graphe();
    eq    = NULL;
    nb_eq = lire_fichier(argv[0], &eq, &g);

    if (nb_eq == 0)
    {
        printf("\nErreur : fichier vide ou introuvable.\n\n");
        reseau_charge = 0;
        return;
    }
    reseau_charge = 1;
    printf("\nReseau charge : %u equipement(s), %u lien(s).\n\n",
           (unsigned)nb_eq, (unsigned)g.nb_aretes);
}

void cmd_afficher_equipements(void)
{
    if (!verifier_charge()) return;
    printf("\n");
    for (size_t i = 0; i < nb_eq; i++)
    {
        printf("[%u] ", (unsigned)i);
        afficher_equipement(&eq[i]);
        printf("\n");
    }
    printf("\n");
}

void cmd_afficher_table(int argc, char *argv[])
{
    if (!verifier_charge()) return;
    if (argc < 1) { printf("\nUsage : afficher_table <index>\n\n"); return; }

    size_t idx = (size_t)atoi(argv[0]);
    if (idx >= nb_eq) { printf("\nIndex invalide (max : %u).\n\n", (unsigned)(nb_eq-1)); return; }
    if (eq[idx].type != TYPE_COMMUTATEUR) {
        printf("\nL'equipement %u n'est pas un commutateur.\n\n", (unsigned)idx);
        return;
    }
    printf("\nTable de commutation du commutateur %u :\n", (unsigned)idx);
    afficher_table(&eq[idx].com.table);
    printf("\n");
}

void cmd_afficher_graphe(void)
{
    if (!verifier_charge()) return;
    printf("\nGraphe : %u sommet(s), %u arete(s)\n",
           (unsigned)g.ordre, (unsigned)g.nb_aretes);
    for (size_t i = 0; i < g.nb_aretes; i++) {
        arete a = g.aretes[i];
        printf("  %u -- %u  (poids %.0f)\n",
               (unsigned)a.s1, (unsigned)a.s2, a.poids);
    }
    printf("\n");
}

void cmd_stp(void)
{
    if (!verifier_charge()) return;
    if (stp_lance) { free(ctx_stp); ctx_stp = NULL; nb_sw = 0; stp_lance = 0; }

    nb_sw = lancer_stp(eq, nb_eq, &g, &ctx_stp);
    if (nb_sw == 0) { printf("\nAucun commutateur dans le reseau.\n\n"); return; }
    stp_lance = 1;
    printf("\n");
}

void cmd_afficher_stp(void)
{
    if (!verifier_charge()) return;
    if (!verifier_stp()) return;
    afficher_stp(ctx_stp, (size_t)nb_sw, eq);
    printf("\n");
}

void cmd_envoyer(int argc, char *argv[])
{
    if (!verifier_charge()) return;
    if (!verifier_stp()) return;
    if (argc < 2) {
        printf("\nUsage : envoyer <index_source> <index_destination>\n");
        printf("  (utilisez afficher_equipements pour voir les index)\n\n");
        return;
    }

    size_t idx_src  = (size_t)atoi(argv[0]);
    size_t idx_dest = (size_t)atoi(argv[1]);

    if (idx_src >= nb_eq || idx_dest >= nb_eq) {
        printf("\nIndex invalide (max : %u).\n\n", (unsigned)(nb_eq - 1));
        return;
    }
    if (eq[idx_src].type != TYPE_HOTE) {
        printf("\nL'equipement %u n'est pas une station.\n\n", (unsigned)idx_src);
        return;
    }
    if (eq[idx_dest].type != TYPE_HOTE) {
        printf("\nL'equipement %u n'est pas une station.\n\n", (unsigned)idx_dest);
        return;
    }

    envoyer_trame(idx_src, idx_dest, eq, nb_eq, &g, ctx_stp, nb_sw);
}

void cmd_etat(int argc, char *argv[])
{
    if (!verifier_charge()) return;
    if (!verifier_stp()) return;
    if (argc < 1) {
        printf("\nUsage : etat <index>\n");
        printf("  (utilisez afficher_equipements pour voir les index)\n\n");
        return;
    }

    size_t idx = (size_t)atoi(argv[0]);
    if (idx >= nb_eq) {
        printf("\nIndex invalide (max : %u).\n\n", (unsigned)(nb_eq - 1));
        return;
    }
    if (eq[idx].type != TYPE_COMMUTATEUR) {
        printf("\nL'equipement %u n'est pas un switch.\n\n", (unsigned)idx);
        return;
    }

    afficher_etat_ports(ctx_stp, (size_t)nb_sw, eq, idx);
    printf("\n");
}

void cmd_aide(void)
{
    printf("\nCommandes disponibles :\n");
    printf("  charger <fichier>            Charge un reseau depuis un fichier .cfg\n");
    printf("  afficher_equipements         Liste tous les equipements avec leur index\n");
    printf("  afficher_table <index>       Table de commutation d'un switch\n");
    printf("  afficher_graphe              Liste les liens et leurs poids\n");
    printf("  stp                          Lance le protocole STP\n");
    printf("  afficher_stp                 Affiche le resultat du STP\n");
    printf("  envoyer <src> <dest>         Simule l'envoi d'une trame entre deux stations\n");
    printf("  etat <index>                 Detail des ports STP d'un switch\n");
    printf("  aide                         Affiche cette aide\n");
    printf("  quitter                      Quitte le programme\n\n");
}

/* ============================================================
   BOUCLE INTERACTIVE
   ============================================================ */

void boucle_interactive(void)
{
    char  ligne[256];
    char *tokens[16];

    printf("\n====== Simulateur de reseau local ======\n\n");
    printf("Tapez 'aide' pour la liste des commandes\n\n");

    while (1) {
        printf("> ");
        fflush(stdout);

        if (!fgets(ligne, sizeof(ligne), stdin)) break;
        if (ligne[0] == '\n') continue;

        int argc = tokeniser(ligne, tokens, 16);
        if (argc == 0) continue;

        char *cmd = tokens[0];

        if      (strcmp(cmd, "charger")              == 0) cmd_charger(argc-1, tokens+1);
        else if (strcmp(cmd, "afficher_equipements") == 0) cmd_afficher_equipements();
        else if (strcmp(cmd, "afficher_table")       == 0) cmd_afficher_table(argc-1, tokens+1);
        else if (strcmp(cmd, "afficher_graphe")      == 0) cmd_afficher_graphe();
        else if (strcmp(cmd, "stp")                  == 0) cmd_stp();
        else if (strcmp(cmd, "afficher_stp")         == 0) cmd_afficher_stp();
        else if (strcmp(cmd, "envoyer")              == 0) cmd_envoyer(argc-1, tokens+1);
        else if (strcmp(cmd, "etat")                 == 0) cmd_etat(argc-1, tokens+1);
        else if (strcmp(cmd, "aide")                 == 0) cmd_aide();
        else if (strcmp(cmd, "quitter")              == 0) break;
        else printf("\nCommande inconnue : '%s'. Tapez 'aide'.\n\n", cmd);
    }

    printf("\nBye Bye...\n");
}

/* ============================================================
   POINT D'ENTREE
   ============================================================ */

int main(void) {

    boucle_interactive();

    if (reseau_charge)
    {
        free(eq);
        deinit_graphe(&g);
    }

    /* réinitialiser le STP : il ne correspond plus au nouveau réseau */
    if (stp_lance)
    {
        free(ctx_stp);
        ctx_stp   = NULL;
        nb_sw     = 0;
        stp_lance = 0;
    }

    return 0;
}