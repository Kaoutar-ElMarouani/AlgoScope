#ifndef GRAPHE_H
#define GRAPHE_H

#include <stddef.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

/* ======================================================================
   graphe.h : graphe pondere (oriente ou non) dont les sommets peuvent etre
   des entiers, des reels, des caracteres ou des chaines de caracteres.
   Algorithmes de chemin minimum : Dijkstra et Bellman-Ford.
   Representation : matrice d'adjacence (arete[i][j] = 1 si l'arete i -> j existe).
   Pour un graphe non oriente, la matrice est symetrique.
   ====================================================================== */

#define GR_MAX      20          /* nombre maximum de sommets */
#define GR_NOM      16          /* taille maximale du nom d'un sommet (octets, '\0' compris) */
#define GR_INF      1e300       /* distance "infinie" (sommet non atteint) */
#define GR_NB_TYPES 4

/* meme ordre que les textes T_A_DONNEE_ENT, REEL, CAR, CHAINE */
typedef enum { GR_ENTIER, GR_REEL, GR_CARACTERE, GR_CHAINE } TypeSommet;

typedef struct {
    TypeSommet type;                    /* type des sommets */
    int        oriente;                 /* 1 = oriente, 0 = non oriente */
    int        n;                       /* nombre de sommets */
    char       nom[GR_MAX][GR_NOM];     /* nom normalise de chaque sommet */
    char       arete[GR_MAX][GR_MAX];   /* 1 si l'arete i -> j existe */
    double     poids[GR_MAX][GR_MAX];   /* poids de l'arete i -> j */
    long       operations;              /* comparaisons du dernier algorithme lance */
} Graphe;

/* Tout le module est dans ce fichier (fonctions static inline) : il n'y a pas de graphe.c a ajouter au projet. */


static inline Graphe *graphe_creer(void)
{
    return (Graphe *)calloc(1, sizeof(Graphe));
}

static inline void graphe_detruire(Graphe *g)
{
    free(g);
}

static inline void graphe_vider(Graphe *g)
{
    g->n = 0;
    g->operations = 0;
    memset(g->arete, 0, sizeof g->arete);
}

static inline void graphe_definir_type(Graphe *g, TypeSommet type)
{
    g->type = type;
    graphe_vider(g);
}

static inline void graphe_definir_oriente(Graphe *g, int oriente)
{
    g->oriente = oriente ? 1 : 0;
    graphe_vider(g);
}

/* ---------------------------------------------------------------------- */
/*  Validation des sommets selon le type                                  */
/* ---------------------------------------------------------------------- */
static inline int que_des(const char *t, const char *permis)
{
    for (; *t; t++) if (strchr(permis, *t) == NULL) return 0;
    return 1;
}

static inline int graphe_normaliser(TypeSommet type, const char *txt, char *out)
{
    size_t len, i;
    char tmp[40];
    char *fin;

    if (txt == NULL) return 0;
    len = strlen(txt);
    if (len == 0) return 0;
    for (i = 0; i < len; i++)
        if ((unsigned char)txt[i] <= ' ') return 0;                /* ni espace ni caractere de controle */

    switch (type) {
    case GR_ENTIER: {
        long v;
        if (len > 10 || !que_des(txt, "0123456789+-")) return 0;
        v = strtol(txt, &fin, 10);
        if (*fin != '\0') return 0;
        snprintf(out, GR_NOM, "%ld", v);
        return 1;
    }
    case GR_REEL: {
        double v;
        if (len > 14 || !que_des(txt, "0123456789+-.,eE")) return 0;
        memcpy(tmp, txt, len + 1);
        for (i = 0; i < len; i++) if (tmp[i] == ',') tmp[i] = '.';  /* virgule decimale acceptee */
        v = strtod(tmp, &fin);
        if (*fin != '\0' || !isfinite(v)) return 0;
        snprintf(out, GR_NOM, "%.6g", v);
        return 1;
    }
    case GR_CARACTERE: {
        unsigned char c = (unsigned char)txt[0];
        size_t attendu = (c < 0x80) ? 1 : ((c & 0xE0) == 0xC0 ? 2 : ((c & 0xF0) == 0xE0 ? 3 : ((c & 0xF8) == 0xF0 ? 4 : 0)));
        if (attendu == 0 || len != attendu) return 0;               /* exactement un caractere (UTF-8 accepte) */
        memcpy(out, txt, len + 1);
        return 1;
    }
    default:                                                         /* GR_CHAINE */
        if (len >= GR_NOM) return 0;
        memcpy(out, txt, len + 1);
        return 1;
    }
}

static inline int graphe_indice(const Graphe *g, const char *txt)
{
    char nom[GR_NOM];
    int i;

    if (!graphe_normaliser(g->type, txt, nom)) return -1;
    for (i = 0; i < g->n; i++)
        if (strcmp(g->nom[i], nom) == 0) return i;
    return -1;
}

/* ---------------------------------------------------------------------- */
/*  Sommets et aretes                                                     */
/* ---------------------------------------------------------------------- */
static inline int graphe_ajouter_sommet(Graphe *g, const char *txt)
{
    char nom[GR_NOM];
    int k;

    if (!graphe_normaliser(g->type, txt, nom)) return 1;
    if (graphe_indice(g, nom) >= 0) return 2;
    if (g->n >= GR_MAX) return 3;
    strcpy(g->nom[g->n], nom);
    for (k = 0; k < GR_MAX; k++) {
        g->arete[g->n][k] = 0;
        g->arete[k][g->n] = 0;
    }
    g->n++;
    return 0;
}

static inline int graphe_supprimer_sommet(Graphe *g, const char *txt)
{
    int idx = graphe_indice(g, txt), i, j, mi, mj;

    if (idx < 0) return 1;
    for (i = 0; i < g->n - 1; i++) {
        mi = (i < idx) ? i : i + 1;
        if (i >= idx) strcpy(g->nom[i], g->nom[i + 1]);
        for (j = 0; j < g->n - 1; j++) {
            mj = (j < idx) ? j : j + 1;
            g->arete[i][j] = g->arete[mi][mj];
            g->poids[i][j] = g->poids[mi][mj];
        }
    }
    for (i = 0; i < GR_MAX; i++) {
        g->arete[g->n - 1][i] = 0;
        g->arete[i][g->n - 1] = 0;
    }
    g->n--;
    return 0;
}

static inline int graphe_ajouter_arete(Graphe *g, const char *a, const char *b, double poids)
{
    int i = graphe_indice(g, a), j = graphe_indice(g, b), existe;

    if (i < 0 || j < 0) return 1;
    if (i == j) return 2;
    existe = g->arete[i][j];
    g->arete[i][j] = 1;
    g->poids[i][j] = poids;
    if (!g->oriente) {
        g->arete[j][i] = 1;
        g->poids[j][i] = poids;
    }
    return existe ? 4 : 0;
}

static inline int graphe_supprimer_arete(Graphe *g, const char *a, const char *b)
{
    int i = graphe_indice(g, a), j = graphe_indice(g, b);

    if (i < 0 || j < 0) return 1;
    if (!g->arete[i][j]) return 2;
    g->arete[i][j] = 0;
    if (!g->oriente) g->arete[j][i] = 0;
    return 0;
}

static inline int graphe_nb_aretes(const Graphe *g)
{
    int i, j, c = 0;

    for (i = 0; i < g->n; i++)
        for (j = 0; j < g->n; j++)
            if (g->arete[i][j] && (g->oriente || i < j)) c++;
    return c;
}

/* ---------------------------------------------------------------------- */
/*  Remplissage : saisie et aleatoire                                     */
/* ---------------------------------------------------------------------- */
static inline int graphe_remplir_texte(Graphe *g, const char *txt, int *doublons)
{
    char mot[64];
    const char *p = txt;
    int nb = 0;

    graphe_vider(g);
    *doublons = 0;
    while (*p) {
        size_t l = 0;
        int r;
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p) break;
        while (*p && !isspace((unsigned char)*p)) {
            if (l < sizeof mot - 1) mot[l++] = *p;
            p++;
        }
        mot[l] = '\0';
        r = graphe_ajouter_sommet(g, mot);
        if (r == 1) { graphe_vider(g); return 1; }
        if (r == 2) { (*doublons)++; continue; }
        if (r == 3) { graphe_vider(g); return 3; }
        nb++;
    }
    return nb == 0 ? 2 : 0;
}

static const char *const NOMS_ALEA[GR_MAX] = {
    "Rabat", "Fes", "Oujda", "Agadir", "Tanger", "Safi", "Meknes", "Tetouan", "Nador", "Kenitra",
    "Azrou", "Ifrane", "Errachidia", "Taza", "Larache", "Essaouira", "Berkane", "Settat", "Khouribga", "Dakhla"
};

static inline void graphe_remplir_alea(Graphe *g, int n)
{
    static int graine = 0;
    int i, j, k, extra, essais;
    char buf[GR_NOM];

    if (!graine) { srand((unsigned)time(NULL)); graine = 1; }
    if (n < 1) n = 1;
    if (n > GR_MAX) n = GR_MAX;
    graphe_vider(g);

    for (i = 0; i < n; i++) {
        for (essais = 0; essais < 200; essais++) {
            switch (g->type) {
            case GR_ENTIER:     snprintf(buf, sizeof buf, "%d", 1 + rand() % 99); break;
            case GR_REEL:       snprintf(buf, sizeof buf, "%d.%d", 1 + rand() % 50, rand() % 10); break;
            case GR_CARACTERE:  snprintf(buf, sizeof buf, "%c", 'A' + i); break;
            default:            snprintf(buf, sizeof buf, "%s", NOMS_ALEA[(i + g->n * 0) % GR_MAX]); break;
            }
            if (graphe_ajouter_sommet(g, buf) == 0) break;
        }
    }
    /* un arbre couvrant : chaque sommet i est relie a un sommet precedent (tous atteignables depuis le premier) */
    for (i = 1; i < g->n; i++) {
        j = rand() % i;
        graphe_ajouter_arete(g, g->nom[j], g->nom[i], 1 + rand() % 15);
    }
    /* quelques aretes en plus */
    extra = g->n;
    for (k = 0; k < extra; k++) {
        i = rand() % g->n;
        j = rand() % g->n;
        if (i != j && !g->arete[i][j]) graphe_ajouter_arete(g, g->nom[i], g->nom[j], 1 + rand() % 15);
    }
}

/* ---------------------------------------------------------------------- */
/*  Chemin minimum                                                        */
/* ---------------------------------------------------------------------- */
static inline void initialiser(const Graphe *g, double *dist, int *prec)
{
    int i;
    for (i = 0; i < g->n; i++) { dist[i] = GR_INF; prec[i] = -1; }
}

/* Dijkstra : on fixe a chaque tour le sommet non fixe le plus proche, puis on relache ses aretes. O(n^2) */
static inline int graphe_dijkstra(Graphe *g, int src, double *dist, int *prec)
{
    int fixe[GR_MAX] = {0};
    int i, j, k, u;

    g->operations = 0;
    initialiser(g, dist, prec);
    for (i = 0; i < g->n; i++)
        for (j = 0; j < g->n; j++)
            if (g->arete[i][j] && g->poids[i][j] < 0) return -1;     /* Dijkstra exige des poids >= 0 */

    dist[src] = 0;
    for (k = 0; k < g->n; k++) {
        u = -1;
        for (i = 0; i < g->n; i++)
            if (!fixe[i] && dist[i] < GR_INF && (u < 0 || dist[i] < dist[u])) u = i;
        if (u < 0) break;                                              /* le reste est inatteignable */
        fixe[u] = 1;
        for (j = 0; j < g->n; j++) {
            if (!g->arete[u][j] || fixe[j]) continue;
            g->operations++;
            if (dist[u] + g->poids[u][j] < dist[j]) {
                dist[j] = dist[u] + g->poids[u][j];
                prec[j] = u;
            }
        }
    }
    return 1;
}

/* Bellman-Ford : n-1 passes ou l'on relache toutes les aretes ; une passe de plus qui ameliore encore = cycle negatif */
static inline int graphe_bellman_ford(Graphe *g, int src, double *dist, int *prec)
{
    int i, j, passe, change;

    g->operations = 0;
    initialiser(g, dist, prec);
    dist[src] = 0;
    for (passe = 1; passe < g->n; passe++) {
        change = 0;
        for (i = 0; i < g->n; i++) {
            if (dist[i] >= GR_INF) continue;
            for (j = 0; j < g->n; j++) {
                if (!g->arete[i][j]) continue;
                g->operations++;
                if (dist[i] + g->poids[i][j] < dist[j]) {
                    dist[j] = dist[i] + g->poids[i][j];
                    prec[j] = i;
                    change = 1;
                }
            }
        }
        if (!change) break;
    }
    for (i = 0; i < g->n; i++) {                                       /* detection d'un cycle de poids negatif */
        if (dist[i] >= GR_INF) continue;
        for (j = 0; j < g->n; j++) {
            if (!g->arete[i][j]) continue;
            g->operations++;
            if (dist[i] + g->poids[i][j] < dist[j]) return 0;
        }
    }
    return 1;
}

static inline int graphe_chemin(const double *dist, const int *prec, int src, int dst, int *out)
{
    int tmp[GR_MAX], n = 0, v = dst, i;

    if (dist[dst] >= GR_INF) return 0;
    while (v >= 0 && n < GR_MAX) {
        tmp[n++] = v;
        if (v == src) break;
        v = prec[v];
    }
    if (n == 0 || tmp[n - 1] != src) return 0;
    for (i = 0; i < n; i++) out[i] = tmp[n - 1 - i];
    return n;
}

static inline void graphe_poids_texte(double v, char *buf, size_t taille)
{
    snprintf(buf, taille, "%.6g", v);
}

#endif
