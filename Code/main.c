#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "type.h"
#include "graphe.h"
#include "lecture_fichier.h"
#include "stp.h"
#include "trame.h"

/* ============================================================
   main.c — simulateur de réseau local en mode interactif
   L'utilisateur tape des commandes dans un shell minimaliste.
   Toutes les données du réseau sont stockées dans des variables
   globales statiques (visibles seulement dans ce fichier).
   ============================================================ */

/* --- État global ----------------------------------------- */

static graphe        g;              // graphe représentant la topologie du réseau
static equipement   *eq     = NULL;  // tableau des équipements (stations + switchs)
static size_t        nb_eq  = 0;     // nombre d'équipements chargés
static int reseau_charge     = 0;    // 0 = aucun réseau en mémoire, 1 = réseau chargé

static contexte_stp *ctx_stp  = NULL; // résultats du STP (un contexte par switch)
static int           nb_sw    = 0;    // nombre de switchs dans le réseau actuel
static int           stp_lance = 0;   // 0 = STP pas encore exécuté, 1 = STP terminé

/* --- Utilitaires ----------------------------------------- */

/* Vérifie qu'un réseau est chargé avant d'exécuter une commande.
   Affiche un message d'erreur et retourne 0 si ce n'est pas le cas */
int verifier_charge(void)
{
    if (!reseau_charge) {
        printf("Aucun reseau charge. Utilisez : charger <fichier>\n");
        return 0;
    }
    return 1;
}

/* Vérifie que le STP a été lancé avant d'envoyer une trame */
int verifier_stp(void)
{
    if (!stp_lance) {
        printf("STP non lance. Utilisez : stp\n");
        return 0;
    }
    return 1;
}

/* Découpe la ligne de commande en tokens séparés par des espaces/tabulations.
   Retourne le nombre de tokens trouvés */
int tokeniser(char *ligne, char *tokens[], int max)
{
    int n = 0;
    char *tok = strtok(ligne, " \t\n"); // premier token
    while (tok && n < max) {
        tokens[n++] = tok;
        tok = strtok(NULL, " \t\n");   // tokens suivants
    }
    return n;
}

/* --- Commandes ------------------------------------------- */

/* Charge un réseau depuis un fichier de configuration.
   Si un réseau était déjà chargé, il est libéré d'abord */
void cmd_charger(int argc, char *argv[])
{
    if (argc < 1) { printf("Usage : charger <fichier.cfg>\n"); return; }

    /* libérer l'ancien réseau si nécessaire */
    if (reseau_charge)  { free(eq); deinit_graphe(&g); }
    if (stp_lance)      { free(ctx_stp); ctx_stp = NULL; nb_sw = 0; stp_lance = 0; }

    g     = init_graphe();
    eq    = NULL;
    nb_eq = lire_fichier(argv[0], &eq, &g);

    if (nb_eq == 0) {
        printf("Erreur : fichier vide ou introuvable.\n");
        reseau_charge = 0;
        return;
    }
    reseau_charge = 1;
    printf("Reseau charge : %u equipement(s), %u lien(s).\n",
           (unsigned)nb_eq, (unsigned)g.nb_aretes);
}

/* Affiche tous les équipements avec leur index (utile pour 'envoyer') */
void cmd_afficher_equipements(void)
{
    if (!verifier_charge()) return;
    for (size_t i = 0; i < nb_eq; i++) {
        printf("[%u] ", (unsigned)i); // l'index à utiliser dans les autres commandes
        afficher_equipement(&eq[i]);
        printf("\n");
    }
}

/* Affiche la table de commutation d'un switch donné par son index */
void cmd_afficher_table(int argc, char *argv[])
{
    if (!verifier_charge()) return;
    if (argc < 1) { printf("Usage : afficher_table <index>\n"); return; }

    size_t idx = (size_t)atoi(argv[0]);
    if (idx >= nb_eq) { printf("Index invalide (max : %u).\n", (unsigned)(nb_eq-1)); return; }
    if (eq[idx].type != TYPE_COMMUTATEUR) {
        printf("L'equipement %u n'est pas un commutateur.\n", (unsigned)idx);
        return;
    }
    printf("Table de commutation du commutateur %u :\n", (unsigned)idx);
    afficher_table(&eq[idx].com.table);
}

/* Affiche les liens du graphe avec leurs poids */
void cmd_afficher_graphe(void)
{
    if (!verifier_charge()) return;
    printf("Graphe : %u sommet(s), %u arete(s)\n",
           (unsigned)g.ordre, (unsigned)g.nb_aretes);
    for (size_t i = 0; i < g.nb_aretes; i++) {
        arete a = g.aretes[i];
        printf("  %u -- %u  (poids %.0f)\n",
               (unsigned)a.s1, (unsigned)a.s2, a.poids);
    }
}

/* Lance le protocole STP sur le réseau chargé.
   Les résultats sont gardés en mémoire dans ctx_stp */
void cmd_stp(void)
{
    if (!verifier_charge()) return;
    if (stp_lance) { free(ctx_stp); ctx_stp = NULL; nb_sw = 0; stp_lance = 0; } // relancer = reset

    nb_sw = lancer_stp(eq, nb_eq, &g, &ctx_stp);
    if (nb_sw == 0) { printf("Aucun commutateur dans le reseau.\n"); return; }
    stp_lance = 1;
}

/* Réaffiche le résultat du STP sans le recalculer */
void cmd_afficher_stp(void)
{
    if (!verifier_charge()) return;
    if (!verifier_stp()) return;
    afficher_stp(ctx_stp, (size_t)nb_sw, eq);
}

/* Simule l'envoi d'une trame de la station src vers la station dest.
   Le STP doit avoir été lancé au préalable */
void cmd_envoyer(int argc, char *argv[])
{
    if (!verifier_charge()) return;
    if (!verifier_stp()) return;
    if (argc < 2) {
        printf("Usage : envoyer <index_source> <index_destination>\n");
        printf("  (utilisez afficher_equipements pour voir les index)\n");
        return;
    }

    size_t idx_src  = (size_t)atoi(argv[0]);
    size_t idx_dest = (size_t)atoi(argv[1]);

    if (idx_src >= nb_eq || idx_dest >= nb_eq) {
        printf("Index invalide (max : %u).\n", (unsigned)(nb_eq - 1));
        return;
    }
    if (eq[idx_src].type != TYPE_HOTE) {
        printf("L'equipement %u n'est pas une station.\n", (unsigned)idx_src);
        return;
    }
    if (eq[idx_dest].type != TYPE_HOTE) {
        printf("L'equipement %u n'est pas une station.\n", (unsigned)idx_dest);
        return;
    }

    envoyer_trame(idx_src, idx_dest, eq, nb_eq, &g, ctx_stp, nb_sw);
}

/* Affiche le détail des ports STP d'un équipement donné par son index */
void cmd_etat(int argc, char *argv[])
{
    if (!verifier_charge()) return;
    if (!verifier_stp()) return;
    if (argc < 1) {
        printf("Usage : etat <index>\n");
        printf("  (utilisez afficher_equipements pour voir les index)\n");
        return;
    }

    size_t idx = (size_t)atoi(argv[0]);
    if (idx >= nb_eq) {
        printf("Index invalide (max : %u).\n", (unsigned)(nb_eq - 1));
        return;
    }
    if (eq[idx].type != TYPE_COMMUTATEUR) {
        printf("L'equipement %zu n'est pas un switch.\n", idx);
        return;
    }

    afficher_etat_ports(ctx_stp, (size_t)nb_sw, eq, idx);
}

/* Affiche la liste de toutes les commandes disponibles */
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
   Lit les commandes au clavier et les exécute une par une.
   ============================================================ */

void boucle_interactive(void)
{
    char  ligne[256];  // buffer pour la saisie
    char *tokens[16];  // tableau des mots de la commande

    printf("=== Simulateur de reseau local ===\n");
    printf("Tapez 'aide' pour la liste des commandes.\n\n");

    while (1) {
        printf("> ");
        fflush(stdout); // forcer l'affichage du prompt avant la saisie

        if (!fgets(ligne, sizeof(ligne), stdin)) break; // EOF = fin
        if (ligne[0] == '\n') continue;                 // ligne vide = ignorer

        int argc = tokeniser(ligne, tokens, 16);
        if (argc == 0) continue;

        char *cmd = tokens[0]; // premier mot = nom de la commande

        /* dispatch vers la bonne fonction selon la commande */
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
        else printf("Commande inconnue : '%s'. Tapez 'aide'.\n", cmd);
    }

    printf("Au revoir.\n");
}

/* ============================================================
   POINT D'ENTRÉE
   ============================================================ */

int main(void)
{
    boucle_interactive();

    /* libération de la mémoire avant de quitter */
    if (reseau_charge) { free(eq); deinit_graphe(&g); }
    if (stp_lance)     { free(ctx_stp); }

    return 0;
}