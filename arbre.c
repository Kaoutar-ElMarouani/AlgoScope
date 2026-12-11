/* ======================================================================
   arbre.c : arbres de cles (ABR, AVL, rouge-noir, binaire, n-aire, B+),
   sans aucune interface graphique
   ====================================================================== */
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include "arbre.h"

/* ======================================================================
   Les cles. Un noeud garde un ENTIER : le numero de sa valeur dans la table ci-dessous.
   Une meme valeur (meme type, meme contenu) a toujours le meme numero : deux cles sont donc
   egales si leurs numeros sont egaux. Pour savoir laquelle est la plus petite, on passe par
   arbre_cle_comparer (nombres, codes des caracteres ou ordre alphabetique selon le type).
   ====================================================================== */

typedef struct {
    TypeDonnee type;
    double num;        /* entier, reel ou code du caractere */
    char *txt;         /* texte affiche (et valeur d'une chaine) */
} Valeur;

static Valeur *valeurs = NULL;
static int nb_valeurs = 0, cap_valeurs = 0;

#define CMP(x, y) arbre_cle_comparer((x), (y))

/* renvoie le numero de la valeur (elle est creee si elle n'existe pas), -1 si la memoire manque */
static int valeur_numero(TypeDonnee type, double num, const char *txt)
{
    int i;

    for (i = 0; i < nb_valeurs; i++) {
        if (valeurs[i].type != type) continue;
        if (type == DONNEE_CHAINE ? strcmp(valeurs[i].txt, txt) == 0 : valeurs[i].num == num) return i;
    }
    if (nb_valeurs == cap_valeurs) {
        int nc = cap_valeurs ? 2 * cap_valeurs : 64;
        Valeur *nv = realloc(valeurs, (size_t)nc * sizeof *nv);

        if (nv == NULL) return -1;
        valeurs = nv;
        cap_valeurs = nc;
    }
    valeurs[nb_valeurs].txt = malloc(strlen(txt) + 1);
    if (valeurs[nb_valeurs].txt == NULL) return -1;
    strcpy(valeurs[nb_valeurs].txt, txt);
    valeurs[nb_valeurs].type = type;
    valeurs[nb_valeurs].num = num;
    return nb_valeurs++;
}

const char *arbre_cle_texte(int cle)
{
    return (cle >= 0 && cle < nb_valeurs) ? valeurs[cle].txt : "?";
}

int arbre_cle_comparer(int x, int y)
{
    const Valeur *a, *b;

    if (x < 0 || y < 0 || x >= nb_valeurs || y >= nb_valeurs) return 0;   /* numero inconnu */
    a = &valeurs[x];
    b = &valeurs[y];
    if (a->type == DONNEE_CHAINE) {
        int r = strcmp(a->txt, b->txt);
        return (r > 0) - (r < 0);
    }
    return (a->num > b->num) - (a->num < b->num);
}

/* nombre d'octets du caractere UTF-8 qui commence par c (0 si octet invalide) */
static int octets_utf8(unsigned char c)
{
    if (c < 0x80) return 1;
    if (c >= 0xC2 && c <= 0xDF) return 2;
    if (c >= 0xE0 && c <= 0xEF) return 3;
    if (c >= 0xF0 && c <= 0xF4) return 4;
    return 0;
}

/* lit une cle du type de l'arbre : 1 = ok, 0 = invalide, -1 = memoire */
int arbre_cle_depuis_texte(const Arbre *a, const char *texte, int *id)
{
    char buf[64], aff[64];
    size_t len;
    int k;

    while (*texte == ' ' || *texte == '\t') texte++;
    len = strlen(texte);
    while (len > 0 && (texte[len - 1] == ' ' || texte[len - 1] == '\t')) len--;
    if (len == 0 || len >= sizeof buf) return 0;
    memcpy(buf, texte, len);
    buf[len] = '\0';

    switch (a->donnee) {
    case DONNEE_REEL: {
        char *fin;
        double v;
        size_t i;

        for (i = 0; i < len; i++) {
            if (buf[i] == ',') buf[i] = '.';                                /* 3,5 accepte comme 3.5 */
            if (strchr("0123456789+-.eE", buf[i]) == NULL) return 0;       /* pas de inf, nan ni hexadecimal */
        }
        errno = 0;
        v = strtod(buf, &fin);
        if (fin == buf || *fin != '\0' || errno == ERANGE || !isfinite(v)) return 0;
        if (v == 0) v = 0.0;                                                /* -0 devient 0 */
        snprintf(aff, sizeof aff, "%.10g", v);
        if (strpbrk(aff, ".e") == NULL) strcat(aff, ".0");                  /* 12 -> 12.0 : on voit que c'est un reel */
        k = valeur_numero(DONNEE_REEL, v, aff);
        break;
    }
    case DONNEE_CAR: {
        unsigned char *u = (unsigned char *)buf;
        int n = octets_utf8(u[0]), i;
        unsigned long code;

        if (n == 0 || (size_t)n != len) return 0;                          /* un seul caractere */
        code = (n == 1) ? u[0] : (n == 2) ? (u[0] & 0x1Fu) : (n == 3) ? (u[0] & 0x0Fu) : (u[0] & 0x07u);
        for (i = 1; i < n; i++) {
            if ((u[i] & 0xC0) != 0x80) return 0;
            code = (code << 6) | (u[i] & 0x3Fu);
        }
        k = valeur_numero(DONNEE_CAR, (double)code, buf);
        break;
    }
    case DONNEE_CHAINE:
        if (len > ARBRE_TXT_MAX) return 0;
        k = valeur_numero(DONNEE_CHAINE, 0, buf);
        break;
    default: {
        char *fin;
        long v;

        errno = 0;
        v = strtol(buf, &fin, 10);
        if (fin == buf || *fin != '\0') return 0;
        if (errno == ERANGE || v < INT_MIN || v > INT_MAX) return 0;
        snprintf(aff, sizeof aff, "%ld", v);
        k = valeur_numero(DONNEE_ENTIER, (double)v, aff);
        break;
    }
    }
    if (k < 0) return -1;
    *id = k;
    return 1;
}

/* ---------- creation / destruction ---------- */

Arbre *arbre_creer(void)
{
    Arbre *a = malloc(sizeof *a);
    if (a == NULL) return NULL;
    a->racine = NULL;
    a->bracine = NULL;
    a->taille = 0;
    a->type = ARBRE_ABR;
    a->etapes = 0;
    a->rotations = 0;
    a->donnee = DONNEE_ENTIER;
    a->degre = ARBRE_N_DEFAUT;
    return a;
}

/* libere un sous-arbre : on libere les enfants AVANT le noeud (parcours postfixe) */
static void liberer(NoeudArbre *n)
{
    if (n == NULL) return;
    liberer(n->gauche);
    liberer(n->droite);
    free(n);
}

static void bp_liberer(NoeudB *n);

void arbre_vider(Arbre *a)
{
    liberer(a->racine);
    bp_liberer(a->bracine);
    a->racine = NULL;
    a->bracine = NULL;
    a->taille = 0;
    a->etapes = 0;
    a->rotations = 0;
}

void arbre_detruire(Arbre *a)
{
    if (a == NULL) return;
    arbre_vider(a);
    free(a);
}

void arbre_definir_type(Arbre *a, TypeArbre type)
{
    arbre_vider(a);
    a->type = type;
}

void arbre_definir_donnee(Arbre *a, TypeDonnee d)
{
    arbre_vider(a);
    a->donnee = d;
}

void arbre_definir_degre(Arbre *a, int n)
{
    arbre_vider(a);
    if (n < ARBRE_N_MIN) n = ARBRE_N_MIN;
    if (n > ARBRE_N_MAX) n = ARBRE_N_MAX;
    a->degre = n;
}

/* ======================================================================
   ABR simple
   ====================================================================== */

static NoeudArbre *nouveau_noeud(int cle)
{
    NoeudArbre *n = malloc(sizeof *n);
    if (n == NULL) return NULL;
    n->cle = cle;
    n->gauche = n->droite = n->parent = NULL;
    n->hauteur = 1;
    n->rouge = 0;
    return n;
}

static void abr_inserer(Arbre *a, NoeudArbre *nn)
{
    /* p pointe sur le "pointeur a remplir" : d'abord a->racine, puis gauche ou droite d'un noeud */
    NoeudArbre **p = &a->racine;

    while (*p != NULL)
        p = (CMP(nn->cle, (*p)->cle) < 0) ? &(*p)->gauche : &(*p)->droite;
    *p = nn;                                                 /* on accroche le nouveau noeud */
}

static int abr_supprimer(Arbre *a, int cle, int *successeur)
{
    NoeudArbre **p = &a->racine, *n;
    int cas;

    while (*p != NULL) {                                     /* on cherche le noeud */
        a->etapes++;
        if (cle == (*p)->cle) break;
        p = (CMP(cle, (*p)->cle) < 0) ? &(*p)->gauche : &(*p)->droite;
    }
    if (*p == NULL) return 0;                                /* cle absente */
    n = *p;

    if (n->gauche == NULL && n->droite == NULL) {
        /* cas 1 : feuille -> on la retire simplement */
        *p = NULL;
        cas = 1;
    } else if (n->gauche == NULL || n->droite == NULL) {
        /* cas 2 : un seul enfant -> l'enfant prend la place du noeud */
        *p = (n->gauche != NULL) ? n->gauche : n->droite;
        cas = 2;
    } else {
        /* cas 3 : deux enfants -> le successeur infixe (minimum du sous-arbre droit)
           prend la place du noeud. Il n'a pas de fils gauche : on le detache facilement. */
        NoeudArbre **q = &n->droite, *s;

        while ((*q)->gauche != NULL) {
            a->etapes++;
            q = &(*q)->gauche;
        }
        s = *q;
        *q = s->droite;                  /* le fils droit du successeur remonte a sa place */
        s->gauche = n->gauche;
        s->droite = n->droite;           /* (apres le detachement : reste correct si s etait n->droite) */
        *p = s;
        if (successeur != NULL) *successeur = s->cle;
        cas = 3;
    }
    free(n);
    a->taille--;
    return cas;
}

/* ======================================================================
   AVL : chaque noeud garde sa hauteur ; apres chaque insertion ou suppression,
   on remonte vers la racine et on reequilibre avec des rotations.
   ====================================================================== */

static int hauteur_avl(const NoeudArbre *n)
{
    return (n != NULL) ? n->hauteur : 0;
}

static void maj_hauteur(NoeudArbre *n)
{
    int g = hauteur_avl(n->gauche), d = hauteur_avl(n->droite);
    n->hauteur = 1 + (g > d ? g : d);
}

/* rotation droite autour de y :      y            x
                                     / \          / \
                                    x   C   ->   A   y
                                   / \              / \
                                  A   B            B   C   */
static NoeudArbre *avl_rot_droite(Arbre *a, NoeudArbre *y)
{
    NoeudArbre *x = y->gauche;

    y->gauche = x->droite;
    x->droite = y;
    maj_hauteur(y);
    maj_hauteur(x);
    a->rotations++;
    return x;
}

static NoeudArbre *avl_rot_gauche(Arbre *a, NoeudArbre *x)
{
    NoeudArbre *y = x->droite;

    x->droite = y->gauche;
    y->gauche = x;
    maj_hauteur(x);
    maj_hauteur(y);
    a->rotations++;
    return y;
}

/* remet le sous-arbre n en equilibre (s'il est desequilibre de 2) et renvoie sa nouvelle racine */
static NoeudArbre *avl_equilibrer(Arbre *a, NoeudArbre *n)
{
    int bal;

    maj_hauteur(n);
    bal = hauteur_avl(n->gauche) - hauteur_avl(n->droite);
    if (bal > 1) {                                           /* trop lourd a gauche */
        if (hauteur_avl(n->gauche->gauche) < hauteur_avl(n->gauche->droite))
            n->gauche = avl_rot_gauche(a, n->gauche);        /* cas gauche-droite : double rotation */
        return avl_rot_droite(a, n);
    }
    if (bal < -1) {                                          /* trop lourd a droite */
        if (hauteur_avl(n->droite->droite) < hauteur_avl(n->droite->gauche))
            n->droite = avl_rot_droite(a, n->droite);        /* cas droite-gauche : double rotation */
        return avl_rot_gauche(a, n);
    }
    return n;
}

static NoeudArbre *avl_inserer(Arbre *a, NoeudArbre *n, NoeudArbre *nn)
{
    if (n == NULL) return nn;
    if (CMP(nn->cle, n->cle) < 0) n->gauche = avl_inserer(a, n->gauche, nn);
    else                  n->droite = avl_inserer(a, n->droite, nn);
    return avl_equilibrer(a, n);
}

static NoeudArbre *avl_supprimer(Arbre *a, NoeudArbre *n, int cle, int *cas, int *succ)
{
    if (n == NULL) return NULL;                              /* cle absente */
    a->etapes++;

    if (CMP(cle, n->cle) < 0) {
        n->gauche = avl_supprimer(a, n->gauche, cle, cas, succ);
    } else if (CMP(cle, n->cle) > 0) {
        n->droite = avl_supprimer(a, n->droite, cle, cas, succ);
    } else if (n->gauche == NULL || n->droite == NULL) {
        /* feuille ou un seul enfant : l'enfant (ou rien) prend la place */
        NoeudArbre *enfant = (n->gauche != NULL) ? n->gauche : n->droite;
        *cas = (enfant != NULL) ? 2 : 1;
        free(n);
        a->taille--;
        return enfant;
    } else {
        /* deux enfants : on prend la cle du successeur infixe, puis on supprime ce successeur */
        NoeudArbre *s = n->droite;
        int cas_interne = 0, ignore = 0;

        while (s->gauche != NULL) s = s->gauche;
        *succ = s->cle;
        n->cle = s->cle;
        n->droite = avl_supprimer(a, n->droite, s->cle, &cas_interne, &ignore);
        *cas = 3;
    }
    return avl_equilibrer(a, n);                             /* on reequilibre en remontant */
}

/* ======================================================================
   Arbre rouge-noir (algorithmes classiques, avec le pointeur parent)
   Regles : 1) la racine est noire  2) un noeud rouge n'a pas d'enfant rouge
            3) tous les chemins d'un noeud vers ses feuilles ont autant de noeuds noirs
   ====================================================================== */

static int est_rouge(const NoeudArbre *n)
{
    return n != NULL && n->rouge;                            /* une feuille vide (NULL) est noire */
}

static void rn_rot_gauche(Arbre *a, NoeudArbre *x)
{
    NoeudArbre *y = x->droite;

    x->droite = y->gauche;
    if (y->gauche != NULL) y->gauche->parent = x;
    y->parent = x->parent;
    if (x->parent == NULL)            a->racine = y;
    else if (x == x->parent->gauche)  x->parent->gauche = y;
    else                              x->parent->droite = y;
    y->gauche = x;
    x->parent = y;
    a->rotations++;
}

static void rn_rot_droite(Arbre *a, NoeudArbre *y)
{
    NoeudArbre *x = y->gauche;

    y->gauche = x->droite;
    if (x->droite != NULL) x->droite->parent = y;
    x->parent = y->parent;
    if (y->parent == NULL)            a->racine = x;
    else if (y == y->parent->gauche)  y->parent->gauche = x;
    else                              y->parent->droite = x;
    x->droite = y;
    y->parent = x;
    a->rotations++;
}

static void rn_inserer(Arbre *a, NoeudArbre *z)
{
    NoeudArbre *y = NULL, *x = a->racine;

    /* 1) insertion comme dans un ABR, le nouveau noeud est ROUGE */
    while (x != NULL) {
        y = x;
        x = (CMP(z->cle, x->cle) < 0) ? x->gauche : x->droite;
    }
    z->parent = y;
    if (y == NULL)                 a->racine = z;
    else if (CMP(z->cle, y->cle) < 0)      y->gauche = z;
    else                           y->droite = z;
    z->rouge = 1;

    /* 2) on repare tant que le parent est rouge (deux rouges de suite) */
    while (z != a->racine && z->parent->rouge) {
        NoeudArbre *p = z->parent, *g = p->parent, *oncle;     /* p rouge => p n'est pas la racine => g existe */

        if (p == g->gauche) {
            oncle = g->droite;
            if (est_rouge(oncle)) {                            /* cas 1 : oncle rouge -> recoloration */
                p->rouge = 0;
                oncle->rouge = 0;
                g->rouge = 1;
                z = g;
            } else {
                if (z == p->droite) {                          /* cas 2 : triangle -> rotation gauche */
                    z = p;
                    rn_rot_gauche(a, z);
                    p = z->parent;
                }
                p->rouge = 0;                                  /* cas 3 : ligne -> rotation droite */
                g->rouge = 1;
                rn_rot_droite(a, g);
            }
        } else {                                               /* symetrique */
            oncle = g->gauche;
            if (est_rouge(oncle)) {
                p->rouge = 0;
                oncle->rouge = 0;
                g->rouge = 1;
                z = g;
            } else {
                if (z == p->gauche) {
                    z = p;
                    rn_rot_droite(a, z);
                    p = z->parent;
                }
                p->rouge = 0;
                g->rouge = 1;
                rn_rot_gauche(a, g);
            }
        }
    }
    a->racine->rouge = 0;                                      /* la racine est toujours noire */
}

/* remplace le sous-arbre u par le sous-arbre v dans l'arbre (v peut etre NULL) */
static void rn_greffer(Arbre *a, NoeudArbre *u, NoeudArbre *v)
{
    if (u->parent == NULL)            a->racine = v;
    else if (u == u->parent->gauche)  u->parent->gauche = v;
    else                              u->parent->droite = v;
    if (v != NULL) v->parent = u->parent;
}

/* x porte un "noir en trop" ; xp est son parent (x peut etre NULL : on garde donc xp a part) */
static void rn_reparer_suppression(Arbre *a, NoeudArbre *x, NoeudArbre *xp)
{
    while (x != a->racine && !est_rouge(x)) {
        if (x == xp->gauche) {
            NoeudArbre *w = xp->droite;                        /* le frere de x */

            if (est_rouge(w)) {                                /* cas 1 : frere rouge */
                w->rouge = 0;
                xp->rouge = 1;
                rn_rot_gauche(a, xp);
                w = xp->droite;
            }
            if (!est_rouge(w->gauche) && !est_rouge(w->droite)) {   /* cas 2 : frere noir, neveux noirs */
                w->rouge = 1;
                x = xp;
                xp = x->parent;
            } else {
                if (!est_rouge(w->droite)) {                   /* cas 3 : neveu gauche rouge */
                    w->gauche->rouge = 0;
                    w->rouge = 1;
                    rn_rot_droite(a, w);
                    w = xp->droite;
                }
                w->rouge = xp->rouge;                          /* cas 4 : neveu droit rouge */
                xp->rouge = 0;
                if (w->droite != NULL) w->droite->rouge = 0;
                rn_rot_gauche(a, xp);
                x = a->racine;
                xp = NULL;
            }
        } else {                                               /* symetrique */
            NoeudArbre *w = xp->gauche;

            if (est_rouge(w)) {
                w->rouge = 0;
                xp->rouge = 1;
                rn_rot_droite(a, xp);
                w = xp->gauche;
            }
            if (!est_rouge(w->gauche) && !est_rouge(w->droite)) {
                w->rouge = 1;
                x = xp;
                xp = x->parent;
            } else {
                if (!est_rouge(w->gauche)) {
                    w->droite->rouge = 0;
                    w->rouge = 1;
                    rn_rot_gauche(a, w);
                    w = xp->gauche;
                }
                w->rouge = xp->rouge;
                xp->rouge = 0;
                if (w->gauche != NULL) w->gauche->rouge = 0;
                rn_rot_droite(a, xp);
                x = a->racine;
                xp = NULL;
            }
        }
    }
    if (x != NULL) x->rouge = 0;
}

static int rn_supprimer(Arbre *a, int cle, int *successeur)
{
    NoeudArbre *z = a->racine, *y, *x, *xp;
    int y_etait_rouge, cas;

    while (z != NULL) {                                        /* on cherche le noeud */
        a->etapes++;
        if (cle == z->cle) break;
        z = (CMP(cle, z->cle) < 0) ? z->gauche : z->droite;
    }
    if (z == NULL) return 0;                                   /* cle absente */

    y = z;
    y_etait_rouge = z->rouge;
    if (z->gauche == NULL) {                                   /* feuille ou enfant droit seulement */
        cas = (z->droite == NULL) ? 1 : 2;
        x = z->droite;
        xp = z->parent;
        rn_greffer(a, z, z->droite);
    } else if (z->droite == NULL) {                            /* enfant gauche seulement */
        cas = 2;
        x = z->gauche;
        xp = z->parent;
        rn_greffer(a, z, z->gauche);
    } else {                                                   /* deux enfants : le successeur prend la place de z */
        cas = 3;
        y = z->droite;
        while (y->gauche != NULL) {
            a->etapes++;
            y = y->gauche;
        }
        y_etait_rouge = y->rouge;
        x = y->droite;
        if (y->parent == z) {
            xp = y;
        } else {
            xp = y->parent;
            rn_greffer(a, y, y->droite);
            y->droite = z->droite;
            y->droite->parent = y;
        }
        rn_greffer(a, z, y);
        y->gauche = z->gauche;
        y->gauche->parent = y;
        y->rouge = z->rouge;                                   /* y prend la couleur de z */
        if (successeur != NULL) *successeur = y->cle;
    }
    free(z);
    a->taille--;
    if (!y_etait_rouge) rn_reparer_suppression(a, x, xp);      /* on a retire un noeud noir : on repare */
    return cas;
}

/* ======================================================================
   Arbre binaire (sans ordre) : au plus 2 enfants, aucune regle sur les cles.
   Insertion : premiere place libre en parcours en largeur (l'arbre reste "rempli" niveau par niveau).
   ====================================================================== */

#define FILE_MAX (ARBRE_MAX_NOEUDS + 2)

/* cherche la cle en parcours prefixe (valable aussi pour l'arbre n-aire, voir plus bas) ;
   *visites = nombre de noeuds examines */
static NoeudArbre *trouver_prefixe(NoeudArbre *n, int cle, int *visites)
{
    NoeudArbre *r;

    if (n == NULL) return NULL;
    (*visites)++;
    if (n->cle == cle) return n;
    r = trouver_prefixe(n->gauche, cle, visites);
    if (r != NULL) return r;
    return trouver_prefixe(n->droite, cle, visites);
}

static void bin_inserer(Arbre *a, NoeudArbre *nn)
{
    NoeudArbre *file[FILE_MAX];
    int debut = 0, fin = 0;

    if (a->racine == NULL) { a->racine = nn; return; }
    file[fin++] = a->racine;
    while (debut < fin) {
        NoeudArbre *n = file[debut++];

        a->etapes++;
        if (n->gauche == NULL) { n->gauche = nn; nn->parent = n; return; }
        if (n->droite == NULL) { n->droite = nn; nn->parent = n; return; }
        if (fin < FILE_MAX) file[fin++] = n->gauche;
        if (fin < FILE_MAX) file[fin++] = n->droite;
    }
}

/* retire une feuille de l'arbre binaire (sans la liberer) */
static void bin_detacher(Arbre *a, NoeudArbre *f)
{
    NoeudArbre *p = f->parent;

    if (p == NULL)            a->racine = NULL;
    else if (p->gauche == f)  p->gauche = NULL;
    else                      p->droite = NULL;
}

static int bin_supprimer(Arbre *a, int cle, int *successeur)
{
    NoeudArbre *file[FILE_MAX], *z, *d;
    int debut = 0, fin = 0, visites = 0;

    z = trouver_prefixe(a->racine, cle, &visites);
    a->etapes += visites;
    if (z == NULL) return 0;                                 /* cle absente */

    if (z->gauche == NULL && z->droite == NULL) {            /* cas 1 : feuille -> on la retire */
        bin_detacher(a, z);
        free(z);
        a->taille--;
        return 1;
    }
    /* cas 6 : le noeud a des enfants -> il prend la cle du DERNIER noeud en largeur (forcement une feuille),
       puis ce dernier noeud disparait */
    file[fin++] = a->racine;
    d = a->racine;
    while (debut < fin) {
        d = file[debut++];
        a->etapes++;
        if (d->gauche != NULL && fin < FILE_MAX) file[fin++] = d->gauche;
        if (d->droite != NULL && fin < FILE_MAX) file[fin++] = d->droite;
    }
    z->cle = d->cle;
    if (successeur != NULL) *successeur = d->cle;
    bin_detacher(a, d);
    free(d);
    a->taille--;
    return 6;
}

/* ======================================================================
   Arbre n-aire : un noeud a AU PLUS N enfants (N = a->degre).
   gauche = PREMIER ENFANT, droite = FRERE SUIVANT, parent = pere.
   ====================================================================== */

/* ajoute nn comme DERNIER enfant de p (p == NULL : nn devient la racine) */
static void gen_ajouter(Arbre *a, NoeudArbre *nn, NoeudArbre *p)
{
    NoeudArbre *c;

    nn->parent = p;
    nn->droite = NULL;
    if (p == NULL) { a->racine = nn; return; }
    if (p->gauche == NULL) { p->gauche = nn; return; }
    for (c = p->gauche; c->droite != NULL; c = c->droite) ;
    c->droite = nn;
}

static int gen_nb_enfants(const NoeudArbre *n)
{
    int k = 0;
    for (n = n->gauche; n != NULL; n = n->droite) k++;
    return k;
}

/* premier noeud (en largeur) qui a moins de N enfants ; NULL si l'arbre est vide */
static NoeudArbre *gen_place_libre(Arbre *a)
{
    NoeudArbre *file[FILE_MAX], *c;
    int debut = 0, fin = 0;

    if (a->racine == NULL) return NULL;
    file[fin++] = a->racine;
    while (debut < fin) {
        NoeudArbre *n = file[debut++];

        a->etapes++;
        if (gen_nb_enfants(n) < a->degre) return n;
        for (c = n->gauche; c != NULL; c = c->droite)
            if (fin < FILE_MAX) file[fin++] = c;
    }
    return a->racine;
}

/* retire une feuille de l'arbre n-aire (sans la liberer) : on la sort de la liste des enfants de son pere */
static void gen_detacher(Arbre *a, NoeudArbre *f)
{
    NoeudArbre *p = f->parent, *prec;

    if (p == NULL) { a->racine = NULL; return; }
    if (p->gauche == f) {
        p->gauche = f->droite;
    } else {
        for (prec = p->gauche; prec->droite != f; prec = prec->droite) ;
        prec->droite = f->droite;
    }
}

/* Suppression dans l'arbre n-aire :
   - feuille : on la retire (cas 1) ;
   - noeud avec des enfants : il prend la cle du DERNIER noeud en largeur (forcement une feuille), puis ce dernier
     noeud disparait (cas 6). Ainsi aucun noeud ne depasse jamais N enfants (si les enfants du noeud supprime
     remontaient chez son pere, celui-ci pourrait en avoir plus de N). */
static int gen_supprimer(Arbre *a, int cle, int *successeur)
{
    NoeudArbre *file[FILE_MAX], *z, *d, *c;
    int debut = 0, fin = 0, visites = 0;

    z = trouver_prefixe(a->racine, cle, &visites);
    a->etapes += visites;
    if (z == NULL) return 0;                                 /* cle absente */

    if (z->gauche == NULL) {                                 /* cas 1 : feuille */
        gen_detacher(a, z);
        free(z);
        a->taille--;
        return 1;
    }
    file[fin++] = a->racine;                                 /* cas 6 : dernier noeud en largeur */
    d = a->racine;
    while (debut < fin) {
        d = file[debut++];
        a->etapes++;
        for (c = d->gauche; c != NULL; c = c->droite)
            if (fin < FILE_MAX) file[fin++] = c;
    }
    z->cle = d->cle;
    if (successeur != NULL) *successeur = d->cle;
    gen_detacher(a, d);
    free(d);
    a->taille--;
    return 6;
}

/* ======================================================================
   Arbre B+ d'ordre 4 (3 cles au maximum par noeud).
   - Toutes les cles se trouvent dans les FEUILLES ; les noeuds internes ne contiennent que des
     cles "guides" (copies) qui servent a choisir l'enfant a suivre.
   - Les feuilles sont chainees : on lit toutes les cles dans l'ordre sans remonter dans l'arbre.
   - Feuille pleine (4 cles apres insertion) -> ECLATEMENT en deux feuilles de 2 cles ;
     la premiere cle de la nouvelle feuille MONTE dans le pere (et peut le faire eclater a son tour).
   - Feuille trop vide (1 cle) -> REDISTRIBUTION avec un frere, ou FUSION avec lui.
   ====================================================================== */

/* noeuds mis de cote avant une insertion : si la memoire manque, on le sait AVANT de toucher a l'arbre */
static NoeudB *reserve_bp[24];
static int     nb_reserve_bp = 0;

static NoeudB *bp_prendre(int feuille)
{
    NoeudB *n = reserve_bp[--nb_reserve_bp];

    memset(n, 0, sizeof *n);
    n->feuille = feuille;
    return n;
}

static void bp_liberer(NoeudB *n)
{
    int i;

    if (n == NULL) return;
    if (!n->feuille)
        for (i = 0; i <= n->nb; i++) bp_liberer(n->enf[i]);
    free(n);
}

/* indice de l'enfant a suivre pour la cle : les cles egales a un guide vont a DROITE */
static int bp_indice(const NoeudB *n, int cle)
{
    int i = 0;

    while (i < n->nb && CMP(cle, n->cles[i]) >= 0) i++;
    return i;
}

static int bp_hauteur(const NoeudB *n)
{
    int h = 0;

    while (n != NULL) {
        h++;
        n = n->feuille ? NULL : n->enf[0];
    }
    return h;
}

/* insere cle sous n. Renvoie 1 si n a ete coupe en deux : *monte = cle qui monte, *nouveau = noeud de droite */
static int bp_ins(Arbre *a, NoeudB *n, int cle, int *monte, NoeudB **nouveau)
{
    int i, j, m;
    NoeudB *d, *nv;

    a->etapes++;
    if (n->feuille) {
        for (i = n->nb; i > 0 && CMP(n->cles[i - 1], cle) > 0; i--) n->cles[i] = n->cles[i - 1];
        n->cles[i] = cle;
        n->nb++;
        if (n->nb <= BP_MAX) return 0;
        d = bp_prendre(1);                                   /* eclatement de la feuille : 2 + 2 cles */
        d->cles[0] = n->cles[2];
        d->cles[1] = n->cles[3];
        d->nb = 2;
        n->nb = 2;
        d->suivant = n->suivant;
        n->suivant = d;
        *monte = d->cles[0];
        *nouveau = d;
        a->rotations++;
        return 1;
    }

    i = bp_indice(n, cle);
    if (!bp_ins(a, n->enf[i], cle, &m, &nv)) return 0;
    for (j = n->nb; j > i; j--) n->cles[j] = n->cles[j - 1];             /* le guide m prend la place i */
    for (j = n->nb + 1; j > i + 1; j--) n->enf[j] = n->enf[j - 1];       /* le nouvel enfant se place en i + 1 */
    n->cles[i] = m;
    n->enf[i + 1] = nv;
    n->nb++;
    if (n->nb <= BP_MAX) return 0;

    d = bp_prendre(0);                                       /* eclatement d'un noeud interne : 4 guides */
    *monte = n->cles[2];                                     /* le guide du milieu monte (il ne reste pas ici) */
    d->cles[0] = n->cles[3];
    d->enf[0] = n->enf[3];
    d->enf[1] = n->enf[4];
    d->nb = 1;
    n->nb = 2;
    *nouveau = d;
    a->rotations++;
    return 1;
}

/* 1 = ok, -1 = memoire */
static int bp_inserer(Arbre *a, int cle)
{
    int h, i, monte = 0;
    NoeudB *nv = NULL, *r;

    if (a->bracine == NULL) {
        r = calloc(1, sizeof *r);
        if (r == NULL) return -1;
        r->feuille = 1;
        r->cles[0] = cle;
        r->nb = 1;
        a->bracine = r;
        a->etapes = 1;
        return 1;
    }
    h = bp_hauteur(a->bracine) + 1;                          /* au plus un nouveau noeud par niveau + une racine */
    if (h > 24) h = 24;
    for (nb_reserve_bp = 0; nb_reserve_bp < h; nb_reserve_bp++) {
        reserve_bp[nb_reserve_bp] = calloc(1, sizeof(NoeudB));
        if (reserve_bp[nb_reserve_bp] == NULL) {
            for (i = 0; i < nb_reserve_bp; i++) free(reserve_bp[i]);
            nb_reserve_bp = 0;
            return -1;
        }
    }
    if (bp_ins(a, a->bracine, cle, &monte, &nv)) {          /* la racine a eclate : l'arbre gagne un niveau */
        r = bp_prendre(0);
        r->cles[0] = monte;
        r->enf[0] = a->bracine;
        r->enf[1] = nv;
        r->nb = 1;
        a->bracine = r;
    }
    while (nb_reserve_bp > 0) free(reserve_bp[--nb_reserve_bp]);
    return 1;
}

/* l'enfant p->enf[i] est peut-etre devenu trop vide : redistribution ou fusion */
static void bp_reparer(Arbre *a, NoeudB *p, int i)
{
    NoeudB *c = p->enf[i];
    NoeudB *g = (i > 0) ? p->enf[i - 1] : NULL;
    NoeudB *d = (i < p->nb) ? p->enf[i + 1] : NULL;
    int min = c->feuille ? BP_MIN_F : BP_MIN_I, j, s;
    NoeudB *L, *R;

    if (c->nb >= min) return;

    if (g != NULL && g->nb > min) {                          /* redistribution : on emprunte au frere de gauche */
        for (j = c->nb; j > 0; j--) c->cles[j] = c->cles[j - 1];
        if (c->feuille) {
            c->cles[0] = g->cles[g->nb - 1];
            p->cles[i - 1] = c->cles[0];
        } else {
            for (j = c->nb + 1; j > 0; j--) c->enf[j] = c->enf[j - 1];
            c->cles[0] = p->cles[i - 1];                     /* le guide descend, celui du frere monte */
            c->enf[0] = g->enf[g->nb];
            p->cles[i - 1] = g->cles[g->nb - 1];
        }
        c->nb++;
        g->nb--;
        a->rotations++;
        return;
    }
    if (d != NULL && d->nb > min) {                          /* redistribution : on emprunte au frere de droite */
        if (c->feuille) {
            c->cles[c->nb] = d->cles[0];
        } else {
            c->cles[c->nb] = p->cles[i];                     /* le guide descend, celui du frere monte */
            c->enf[c->nb + 1] = d->enf[0];
            p->cles[i] = d->cles[0];
        }
        c->nb++;
        for (j = 0; j < d->nb - 1; j++) d->cles[j] = d->cles[j + 1];
        if (!c->feuille)
            for (j = 0; j < d->nb; j++) d->enf[j] = d->enf[j + 1];
        d->nb--;
        if (c->feuille) p->cles[i] = d->cles[0];
        a->rotations++;
        return;
    }

    /* fusion avec un frere (L = noeud de gauche, R = noeud de droite, s = guide qui les separe) */
    if (g != NULL) { L = g; R = c; s = i - 1; }
    else           { L = c; R = d; s = i; }
    if (L->feuille) {
        for (j = 0; j < R->nb; j++) L->cles[L->nb + j] = R->cles[j];
        L->nb += R->nb;
        L->suivant = R->suivant;
    } else {
        L->cles[L->nb] = p->cles[s];                         /* le guide du pere descend dans le noeud fusionne */
        for (j = 0; j < R->nb; j++) L->cles[L->nb + 1 + j] = R->cles[j];
        for (j = 0; j <= R->nb; j++) L->enf[L->nb + 1 + j] = R->enf[j];
        L->nb += R->nb + 1;
    }
    free(R);
    for (j = s; j < p->nb - 1; j++) p->cles[j] = p->cles[j + 1];
    for (j = s + 1; j < p->nb; j++) p->enf[j] = p->enf[j + 1];
    p->nb--;
    a->rotations++;
}

static int bp_sup(Arbre *a, NoeudB *n, int cle)
{
    int i, j;

    a->etapes++;
    if (n->feuille) {
        for (i = 0; i < n->nb && n->cles[i] != cle; i++) ;
        if (i == n->nb) return 0;
        for (j = i; j < n->nb - 1; j++) n->cles[j] = n->cles[j + 1];
        n->nb--;
        return 1;
    }
    i = bp_indice(n, cle);
    if (!bp_sup(a, n->enf[i], cle)) return 0;
    bp_reparer(a, n, i);
    return 1;
}

static int bp_supprimer(Arbre *a, int cle)
{
    NoeudB *r;

    if (a->bracine == NULL || !bp_sup(a, a->bracine, cle)) return 0;
    r = a->bracine;
    if (r->nb == 0) {                                        /* la racine est vide : l'arbre perd un niveau */
        a->bracine = r->feuille ? NULL : r->enf[0];
        free(r);
    }
    a->taille--;
    return 4;
}

/* ======================================================================
   Operations communes : insertion et suppression choisissent la variante
   ====================================================================== */

/* cherche la cle en comptant les noeuds examines dans a->etapes */
static int existe(Arbre *a, int cle)
{
    if (a->type == ARBRE_BPLUS) {                            /* on descend jusqu'a une feuille */
        const NoeudB *b = a->bracine;
        int i;

        while (b != NULL) {
            a->etapes++;
            if (b->feuille) {
                for (i = 0; i < b->nb; i++) if (b->cles[i] == cle) return 1;
                return 0;
            }
            b = b->enf[bp_indice(b, cle)];
        }
        return 0;
    }
    if (a->type == ARBRE_BINAIRE || a->type == ARBRE_NAIRE) {   /* pas d'ordre : on parcourt tout */
        int visites = 0;
        NoeudArbre *z = trouver_prefixe(a->racine, cle, &visites);

        a->etapes += visites;
        return z != NULL;
    }
    {
        const NoeudArbre *n = a->racine;

        while (n != NULL) {
            a->etapes++;
            if (cle == n->cle) return 1;
            n = (CMP(cle, n->cle) < 0) ? n->gauche : n->droite;
        }
    }
    return 0;
}

int arbre_inserer(Arbre *a, int cle)
{
    NoeudArbre *nn;

    a->etapes = 0;
    a->rotations = 0;
    if (existe(a, cle)) return 0;                            /* doublon : refuse */
    if (a->taille >= ARBRE_MAX_NOEUDS) return -2;

    if (a->type == ARBRE_BPLUS) {
        if (bp_inserer(a, cle) < 0) return -1;
        a->taille++;
        return 1;
    }
    nn = nouveau_noeud(cle);                                 /* on alloue AVANT de modifier l'arbre */
    if (nn == NULL) return -1;

    switch (a->type) {
        case ARBRE_AVL:     a->racine = avl_inserer(a, a->racine, nn);   break;
        case ARBRE_RN:      rn_inserer(a, nn);                           break;
        case ARBRE_BINAIRE: bin_inserer(a, nn);                          break;
        case ARBRE_NAIRE: gen_ajouter(a, nn, gen_place_libre(a));      break;
        default:            abr_inserer(a, nn);                          break;
    }
    a->taille++;
    return 1;
}

int arbre_inserer_sous(Arbre *a, int cle, int parent)
{
    NoeudArbre *p = NULL, *nn;
    int visites = 0;

    if (a->type != ARBRE_NAIRE) return arbre_inserer(a, cle);
    a->etapes = 0;
    a->rotations = 0;
    if (existe(a, cle)) return 0;                            /* doublon : refuse */
    if (a->taille >= ARBRE_MAX_NOEUDS) return -2;
    if (a->racine != NULL) {
        p = trouver_prefixe(a->racine, parent, &visites);
        a->etapes += visites;
        if (p == NULL) return -3;                            /* le parent n'existe pas */
        if (gen_nb_enfants(p) >= a->degre) return -4;        /* le parent a deja N enfants */
    }
    nn = nouveau_noeud(cle);
    if (nn == NULL) return -1;
    gen_ajouter(a, nn, p);
    a->taille++;
    return 1;
}

int arbre_supprimer(Arbre *a, int cle, int *successeur)
{
    a->etapes = 0;
    a->rotations = 0;

    switch (a->type) {
        case ARBRE_AVL: {
            int cas = 0, succ = 0;
            a->racine = avl_supprimer(a, a->racine, cle, &cas, &succ);
            if (cas == 3 && successeur != NULL) *successeur = succ;
            return cas;
        }
        case ARBRE_RN:      return rn_supprimer(a, cle, successeur);
        case ARBRE_BINAIRE: return bin_supprimer(a, cle, successeur);
        case ARBRE_NAIRE: return gen_supprimer(a, cle, successeur);
        case ARBRE_BPLUS:   return bp_supprimer(a, cle);
        default:            return abr_supprimer(a, cle, successeur);
    }
}

int arbre_modifier(Arbre *a, int ancienne, int nouvelle)
{
    int succ = 0;

    a->etapes = 0;
    a->rotations = 0;
    if (!existe(a, ancienne)) return 0;
    if (ancienne == nouvelle) return 1;
    if (existe(a, nouvelle)) return -2;
    if (a->type == ARBRE_BINAIRE || a->type == ARBRE_NAIRE) {   /* pas d'ordre : on change la cle sur place */
        int visites = 0;
        NoeudArbre *z = trouver_prefixe(a->racine, ancienne, &visites);

        a->etapes += visites;
        z->cle = nouvelle;
        return 1;
    }
    arbre_supprimer(a, ancienne, &succ);                         /* arbre ordonne : supprimer puis reinserer */
    return (arbre_inserer(a, nouvelle) == 1) ? 1 : -1;
}

/* apres la transformation, le "parent" d'un noeud est son pere DANS L'ARBRE BINAIRE */
static void bin_parents(NoeudArbre *n, NoeudArbre *p)
{
    if (n == NULL) return;
    n->parent = p;
    bin_parents(n->gauche, n);
    bin_parents(n->droite, n);
}

int arbre_transformer_binaire(Arbre *a)
{
    if (a->type != ARBRE_NAIRE) return 0;
    a->type = ARBRE_BINAIRE;                  /* gauche = premier enfant, droite = frere suivant : deja un arbre binaire */
    bin_parents(a->racine, NULL);
    a->etapes = a->taille;
    a->rotations = 0;
    return 1;
}

/* ---------- remplissage ---------- */

int arbre_remplir_texte(Arbre *a, const char *texte, int *doublons)
{
    int tmp[ARBRE_MAX_NOEUDS], nb = 0, i, r, id;
    const char *p = texte;

    if (doublons != NULL) *doublons = 0;
    while (*p) {
        char mot[64];
        size_t k = 0;

        while (*p == ' ' || *p == ',' || *p == ';' || *p == '\t') p++;
        if (*p == '\0') break;
        while (*p != '\0' && strchr(" ,;\t", *p) == NULL) {      /* un mot = une cle */
            if (k + 1 >= sizeof mot) return 1;
            mot[k++] = *p++;
        }
        mot[k] = '\0';
        r = arbre_cle_depuis_texte(a, mot, &id);
        if (r == 0) return 1;                                     /* cle invalide pour ce type */
        if (r < 0) return 3;
        if (nb >= ARBRE_MAX_NOEUDS) return 2;
        tmp[nb++] = id;
    }
    for (i = 0; i < nb; i++) {
        r = arbre_inserer(a, tmp[i]);
        if (r == 0 && doublons != NULL) (*doublons)++;
        if (r < 0) return 3;
    }
    return 0;
}

/* une cle au hasard, du type de l'arbre : entier 0-99, reel a une decimale, lettre A-Z ou mot de 3 a 5 lettres */
static int cle_alea(const Arbre *a, int *id)
{
    char buf[16];
    int i, n;

    switch (a->donnee) {
    case DONNEE_REEL:
        snprintf(buf, sizeof buf, "%.1f", (rand() % 1000) / 10.0);
        break;
    case DONNEE_CAR:
        snprintf(buf, sizeof buf, "%c", 'A' + rand() % 26);
        break;
    case DONNEE_CHAINE:
        n = 3 + rand() % 3;
        for (i = 0; i < n; i++) buf[i] = (char)('a' + rand() % 26);
        buf[n] = '\0';
        break;
    default:
        snprintf(buf, sizeof buf, "%d", rand() % 100);
        break;
    }
    return arbre_cle_depuis_texte(a, buf, id);
}

void arbre_remplir_alea(Arbre *a, int n)
{
    int essais = 0, id;

    if (n > ARBRE_MAX_NOEUDS) n = ARBRE_MAX_NOEUDS;
    if (a->donnee == DONNEE_CAR && n > 26) n = 26;           /* il n'y a que 26 lettres possibles */
    while (a->taille < n && essais < 20 * n + 200) {
        if (cle_alea(a, &id) != 1) return;
        if (arbre_inserer(a, id) < 0) return;
        essais++;
    }
}

/* ---------- recherche ---------- */

int arbre_chemin(const Arbre *a, int cle, int *chemin, int max, int *nb)
{
    const NoeudArbre *n = a->racine;
    int k = 0;

    if (a->type == ARBRE_BPLUS) {
        /* arbre B+ : un noeud contient plusieurs cles, donc chemin[] repete la cle cherchee, une fois par
           niveau traverse (le dessin refait lui-meme la descente) */
        const NoeudB *b = a->bracine;
        int i, trouve = 0;

        while (b != NULL) {
            if (k < max) chemin[k] = cle;
            k++;
            if (b->feuille) {
                for (i = 0; i < b->nb; i++) if (b->cles[i] == cle) trouve = 1;
                break;
            }
            b = b->enf[bp_indice(b, cle)];
        }
        *nb = (k < max) ? k : max;
        return trouve;
    }
    if (a->type == ARBRE_BINAIRE || a->type == ARBRE_NAIRE) {
        /* pas d'ordre : la cle est cherchee partout ; le chemin est celui de la racine jusqu'au noeud */
        int visites = 0, d = 0;
        const NoeudArbre *z = trouver_prefixe(a->racine, cle, &visites), *p;

        if (z == NULL) {                                      /* absente : on ne montre que la racine */
            if (a->racine != NULL && max > 0) { chemin[0] = a->racine->cle; *nb = 1; }
            else                              *nb = 0;
            return 0;
        }
        for (p = z; p != NULL; p = p->parent) d++;
        for (p = z, k = d - 1; p != NULL; p = p->parent, k--)
            if (k < max) chemin[k] = p->cle;
        *nb = (d < max) ? d : max;
        return 1;
    }

    while (n != NULL) {
        if (k < max) chemin[k] = n->cle;
        k++;
        if (cle == n->cle) { *nb = (k < max) ? k : max; return 1; }
        n = (CMP(cle, n->cle) < 0) ? n->gauche : n->droite;
    }
    *nb = (k < max) ? k : max;
    return 0;
}

int arbre_rechercher(Arbre *a, int cle, int *chemin, int max, int *nb)
{
    int trouve = arbre_chemin(a, cle, chemin, max, nb);
    a->etapes = *nb;
    if (a->type == ARBRE_BINAIRE || a->type == ARBRE_NAIRE) {   /* ici on compte tous les noeuds examines */
        int visites = 0;
        trouver_prefixe(a->racine, cle, &visites);
        a->etapes = visites;
    }
    a->rotations = 0;
    return trouve;
}

/* ---------- parcours ---------- */

typedef struct { int *out; int max; int nb; } Sortie;

static void ajouter(Sortie *s, int cle)
{
    if (s->nb < s->max) s->out[s->nb] = cle;
    s->nb++;
}

static void prefixe(const NoeudArbre *n, Sortie *s)
{
    if (n == NULL) return;
    ajouter(s, n->cle);
    prefixe(n->gauche, s);
    prefixe(n->droite, s);
}

static void infixe(const NoeudArbre *n, Sortie *s)
{
    if (n == NULL) return;
    infixe(n->gauche, s);
    ajouter(s, n->cle);
    infixe(n->droite, s);
}

/* parcours infixe INVERSE : droite, racine, gauche -> cles dans l'ordre decroissant */
static void infixe_inverse(const NoeudArbre *n, Sortie *s)
{
    if (n == NULL) return;
    infixe_inverse(n->droite, s);
    ajouter(s, n->cle);
    infixe_inverse(n->gauche, s);
}

static void postfixe(const NoeudArbre *n, Sortie *s)
{
    if (n == NULL) return;
    postfixe(n->gauche, s);
    postfixe(n->droite, s);
    ajouter(s, n->cle);
}

/* en largeur : on utilise une file (tableau) de noeuds a visiter */
static void largeur(const NoeudArbre *racine, Sortie *s)
{
    const NoeudArbre *file[ARBRE_MAX_NOEUDS + 1];
    int debut = 0, fin = 0;

    if (racine == NULL) return;
    file[fin++] = racine;
    while (debut < fin) {
        const NoeudArbre *n = file[debut++];
        ajouter(s, n->cle);
        if (n->gauche != NULL && fin <= ARBRE_MAX_NOEUDS) file[fin++] = n->gauche;
        if (n->droite != NULL && fin <= ARBRE_MAX_NOEUDS) file[fin++] = n->droite;
    }
}

/* ---------- parcours de l'arbre n-aire et de l'arbre B+ ---------- */

/* arbre n-aire : n = racine d'un sous-arbre (ses freres ne sont PAS visites) */
static void gen_prefixe(const NoeudArbre *n, Sortie *s)
{
    const NoeudArbre *c;

    ajouter(s, n->cle);
    for (c = n->gauche; c != NULL; c = c->droite) gen_prefixe(c, s);
}

static void gen_postfixe(const NoeudArbre *n, Sortie *s)
{
    const NoeudArbre *c;

    for (c = n->gauche; c != NULL; c = c->droite) gen_postfixe(c, s);
    ajouter(s, n->cle);
}

/* "infixe" d'un arbre n-aire : premier enfant, racine, puis les autres enfants */
static void gen_infixe(const NoeudArbre *n, Sortie *s)
{
    const NoeudArbre *c = n->gauche;

    if (c != NULL) {
        gen_infixe(c, s);
        c = c->droite;
    }
    ajouter(s, n->cle);
    for (; c != NULL; c = c->droite) gen_infixe(c, s);
}

static void gen_largeur(const NoeudArbre *racine, Sortie *s)
{
    const NoeudArbre *file[FILE_MAX], *c;
    int debut = 0, fin = 0;

    if (racine == NULL) return;
    file[fin++] = racine;
    while (debut < fin) {
        const NoeudArbre *n = file[debut++];

        ajouter(s, n->cle);
        for (c = n->gauche; c != NULL; c = c->droite)
            if (fin < FILE_MAX) file[fin++] = c;
    }
}

/* arbre B+ : on sort les cles de chaque noeud (guides compris), sauf pour "infixe" = suite des feuilles */
static void bp_prefixe(const NoeudB *n, Sortie *s)
{
    int i;

    if (n == NULL) return;
    for (i = 0; i < n->nb; i++) ajouter(s, n->cles[i]);
    if (!n->feuille)
        for (i = 0; i <= n->nb; i++) bp_prefixe(n->enf[i], s);
}

static void bp_postfixe(const NoeudB *n, Sortie *s)
{
    int i;

    if (n == NULL) return;
    if (!n->feuille)
        for (i = 0; i <= n->nb; i++) bp_postfixe(n->enf[i], s);
    for (i = 0; i < n->nb; i++) ajouter(s, n->cles[i]);
}

static const NoeudB *bp_premiere_feuille(const NoeudB *n)
{
    while (n != NULL && !n->feuille) n = n->enf[0];
    return n;
}

/* les cles de toutes les feuilles, de la premiere a la derniere : cles croissantes */
static void bp_feuilles(const NoeudB *racine, Sortie *s)
{
    const NoeudB *f;
    int i;

    for (f = bp_premiere_feuille(racine); f != NULL; f = f->suivant)
        for (i = 0; i < f->nb; i++) ajouter(s, f->cles[i]);
}

static void bp_largeur(const NoeudB *racine, Sortie *s)
{
    const NoeudB *file[256];
    int debut = 0, fin = 0, i;

    if (racine == NULL) return;
    file[fin++] = racine;
    while (debut < fin) {
        const NoeudB *n = file[debut++];

        for (i = 0; i < n->nb; i++) ajouter(s, n->cles[i]);
        if (!n->feuille)
            for (i = 0; i <= n->nb; i++)
                if (fin < 256) file[fin++] = n->enf[i];
    }
}

int arbre_parcours(Arbre *a, TypeParcours type, int *out, int max)
{
    Sortie s;

    s.out = out;
    s.max = max;
    s.nb = 0;
    if (a->type == ARBRE_NAIRE && a->racine != NULL) {
        switch (type) {
            case PARCOURS_PREFIXE:  gen_prefixe(a->racine, &s);  break;
            case PARCOURS_INFIXE:   gen_infixe(a->racine, &s);   break;
            case PARCOURS_POSTFIXE: gen_postfixe(a->racine, &s); break;
            case PARCOURS_LARGEUR:  gen_largeur(a->racine, &s);  break;
        }
        a->etapes = s.nb;
        a->rotations = 0;
        return (s.nb < max) ? s.nb : max;
    }
    if (a->type == ARBRE_BPLUS) {
        switch (type) {
            case PARCOURS_PREFIXE:  bp_prefixe(a->bracine, &s);  break;
            case PARCOURS_INFIXE:   bp_feuilles(a->bracine, &s); break;
            case PARCOURS_POSTFIXE: bp_postfixe(a->bracine, &s); break;
            case PARCOURS_LARGEUR:  bp_largeur(a->bracine, &s);  break;
        }
        a->etapes = s.nb;
        a->rotations = 0;
        return (s.nb < max) ? s.nb : max;
    }
    switch (type) {
        case PARCOURS_PREFIXE:  prefixe(a->racine, &s);  break;
        case PARCOURS_INFIXE:   infixe(a->racine, &s);   break;
        case PARCOURS_POSTFIXE: postfixe(a->racine, &s); break;
        case PARCOURS_LARGEUR:  largeur(a->racine, &s);  break;
    }
    a->etapes = s.nb;
    a->rotations = 0;
    return (s.nb < max) ? s.nb : max;
}

/* ---------- informations ---------- */

static int hauteur(const NoeudArbre *n)
{
    int g, d;
    if (n == NULL) return 0;
    g = hauteur(n->gauche);
    d = hauteur(n->droite);
    return 1 + (g > d ? g : d);
}

static int feuilles(const NoeudArbre *n)
{
    if (n == NULL) return 0;
    if (n->gauche == NULL && n->droite == NULL) return 1;
    return feuilles(n->gauche) + feuilles(n->droite);
}

/* verifie que toutes les cles du sous-arbre sont dans l'intervalle ]min, max[ */
static int valide(const NoeudArbre *n, int min, int max)       /* min, max : -1 = pas de borne */
{
    if (n == NULL) return 1;
    if (min >= 0 && CMP(n->cle, min) <= 0) return 0;
    if (max >= 0 && CMP(n->cle, max) >= 0) return 0;
    return valide(n->gauche, min, n->cle) && valide(n->droite, n->cle, max);
}

/* arbre n-aire : hauteur et feuilles (on parcourt la liste des enfants) */
static int hauteur_gen(const NoeudArbre *n)
{
    int h = 0, k;
    const NoeudArbre *c;

    if (n == NULL) return 0;
    for (c = n->gauche; c != NULL; c = c->droite) {
        k = hauteur_gen(c);
        if (k > h) h = k;
    }
    return 1 + h;
}

static int feuilles_gen(const NoeudArbre *n)
{
    int k = 0;
    const NoeudArbre *c;

    if (n == NULL) return 0;
    if (n->gauche == NULL) return 1;
    for (c = n->gauche; c != NULL; c = c->droite) k += feuilles_gen(c);
    return k;
}

int arbre_hauteur(const Arbre *a)
{
    if (a->type == ARBRE_BPLUS)   return bp_hauteur(a->bracine);
    if (a->type == ARBRE_NAIRE) return hauteur_gen(a->racine);
    return hauteur(a->racine);
}

int arbre_nb_feuilles(const Arbre *a)
{
    const NoeudB *f;
    int k = 0;

    if (a->type == ARBRE_BPLUS) {
        for (f = bp_premiere_feuille(a->bracine); f != NULL; f = f->suivant) k++;
        return k;
    }
    if (a->type == ARBRE_NAIRE) return feuilles_gen(a->racine);
    return feuilles(a->racine);
}

/* 1 si l'ordre gauche < cle < droite est respecte ; sans objet (donc 1) pour les arbres sans ordre */
int arbre_est_abr(const Arbre *a)
{
    if (a->type == ARBRE_BINAIRE || a->type == ARBRE_NAIRE || a->type == ARBRE_BPLUS) return 1;
    return valide(a->racine, -1, -1);
}

/* ---------- verification complete (pour les tests) ---------- */

static int compter(const NoeudArbre *n)
{
    return (n == NULL) ? 0 : 1 + compter(n->gauche) + compter(n->droite);
}

/* AVL : la hauteur stockee est la vraie, et l'equilibre est -1, 0 ou +1 */
static int verifier_avl(const NoeudArbre *n)
{
    int g, d, bal;

    if (n == NULL) return 1;
    if (!verifier_avl(n->gauche) || !verifier_avl(n->droite)) return 0;
    g = hauteur(n->gauche);
    d = hauteur(n->droite);
    bal = g - d;
    if (bal < -1 || bal > 1) return 0;
    return n->hauteur == 1 + (g > d ? g : d);
}

/* rouge-noir : parent correct, pas de rouge sous un rouge, meme nombre de noirs partout.
   *noirs = nombre de noeuds noirs sur tout chemin vers une feuille vide */
static int verifier_rn(const NoeudArbre *n, const NoeudArbre *parent, int *noirs)
{
    int ng, nd;

    if (n == NULL) { *noirs = 1; return 1; }
    if (n->parent != parent) return 0;
    if (n->rouge && (est_rouge(n->gauche) || est_rouge(n->droite))) return 0;
    if (!verifier_rn(n->gauche, n, &ng) || !verifier_rn(n->droite, n, &nd)) return 0;
    if (ng != nd) return 0;
    *noirs = ng + (n->rouge ? 0 : 1);
    return 1;
}

/* arbre binaire : le champ parent de chaque noeud est correct */
static int verifier_parents(const NoeudArbre *n, const NoeudArbre *parent)
{
    if (n == NULL) return 1;
    if (n->parent != parent) return 0;
    return verifier_parents(n->gauche, n) && verifier_parents(n->droite, n);
}

/* arbre n-aire : parent de chaque noeud = pere (et non frere precedent), au plus N enfants par pere */
static int verifier_general(const NoeudArbre *n, const NoeudArbre *pere, int degre)
{
    const NoeudArbre *c;
    int k = 0;

    if (n == NULL) return 1;
    for (c = n; c != NULL; c = c->droite) {
        if (++k > degre) return 0;                       /* plus de N enfants chez le meme pere */
        if (c->parent != pere) return 0;
        if (!verifier_general(c->gauche, c, degre)) return 0;
    }
    return 1;
}

/* arbre B+ : cles croissantes dans [min, max[, tailles permises, feuilles toutes au meme niveau et chainees */
static int verifier_bp(const NoeudB *n, int niveau, int *niv_feuille, int min, int max,
                       int racine, int *compte, const NoeudB **prec)
{
    int i;

    if (n->nb < (racine ? 1 : (n->feuille ? BP_MIN_F : BP_MIN_I)) || n->nb > BP_MAX) return 0;
    for (i = 0; i < n->nb; i++) {
        if (min >= 0 && CMP(n->cles[i], min) < 0) return 0;
        if (max >= 0 && CMP(n->cles[i], max) >= 0) return 0;
        if (i > 0 && CMP(n->cles[i], n->cles[i - 1]) <= 0) return 0;
    }
    if (n->feuille) {
        if (*niv_feuille < 0) *niv_feuille = niveau;
        if (*niv_feuille != niveau) return 0;
        if (*prec != NULL && (*prec)->suivant != n) return 0;
        *prec = n;
        *compte += n->nb;
        return 1;
    }
    for (i = 0; i <= n->nb; i++) {
        int lo = (i == 0) ? min : n->cles[i - 1];
        int hi = (i == n->nb) ? max : n->cles[i];

        if (n->enf[i] == NULL) return 0;
        if (!verifier_bp(n->enf[i], niveau + 1, niv_feuille, lo, hi, 0, compte, prec)) return 0;
    }
    return 1;
}

int arbre_verifier(const Arbre *a)
{
    int noirs;

    if (a->type == ARBRE_BPLUS) {
        int niv = -1, compte = 0;
        const NoeudB *prec = NULL;

        if (a->bracine == NULL) return a->taille == 0;
        if (!verifier_bp(a->bracine, 0, &niv, -1, -1, 1, &compte, &prec))
            return 0;
        return compte == a->taille && (prec == NULL || prec->suivant == NULL);
    }
    if (a->type == ARBRE_BINAIRE) return compter(a->racine) == a->taille && verifier_parents(a->racine, NULL);
    if (a->type == ARBRE_NAIRE) {
        if (a->racine != NULL && a->racine->droite != NULL) return 0;   /* la racine n'a pas de frere */
        return compter(a->racine) == a->taille && verifier_general(a->racine, NULL, a->degre);
    }
    if (!arbre_est_abr(a)) return 0;
    if (compter(a->racine) != a->taille) return 0;
    if (a->type == ARBRE_AVL) return verifier_avl(a->racine);
    if (a->type == ARBRE_RN) {
        if (a->racine == NULL) return 1;
        if (a->racine->rouge) return 0;                      /* la racine est noire */
        return verifier_rn(a->racine, NULL, &noirs);
    }
    return 1;
}

static int comparer_croiss(const void *x, const void *y)
{
    int a = *(const int *)x, b = *(const int *)y;
    return CMP(a, b);
}

static int comparer_decroiss(const void *x, const void *y)
{
    return comparer_croiss(y, x);
}

static void inverser(int *t, int n)
{
    int i, tmp;
    for (i = 0; i < n / 2; i++) { tmp = t[i]; t[i] = t[n - 1 - i]; t[n - 1 - i] = tmp; }
}

/* Tri : l'ordre gauche < cle < droite d'un ABR fait que le parcours infixe donne les cles triees
   (c'est le principe du "tri par arbre" : inserer toutes les cles, puis lire l'arbre en infixe). */
int arbre_trier(Arbre *a, int croissant, int *out, int max)
{
    Sortie s;

    s.out = out;
    s.max = max;
    s.nb = 0;
    if (a->type == ARBRE_BPLUS) {
        bp_feuilles(a->bracine, &s);                          /* feuilles chainees : deja dans l'ordre croissant */
        if (!croissant) inverser(out, (s.nb < max) ? s.nb : max);
    } else if (a->type == ARBRE_BINAIRE || a->type == ARBRE_NAIRE) {
        prefixe(a->racine, &s);                               /* pas d'ordre dans l'arbre : on collecte, puis on trie */
        if (s.nb > max) s.nb = max;
        qsort(out, s.nb, sizeof(int), croissant ? comparer_croiss : comparer_decroiss);
    } else if (croissant) infixe(a->racine, &s);
    else           infixe_inverse(a->racine, &s);
    a->etapes = s.nb;
    a->rotations = 0;
    return (s.nb < max) ? s.nb : max;
}
