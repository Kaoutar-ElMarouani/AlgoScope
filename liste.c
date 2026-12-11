#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "liste.h"

/* ---------- petites fonctions internes ---------- */

static Noeud *nouveau_noeud(int valeur)
{
    Noeud *n = calloc(1, sizeof(Noeud));   /* calloc met les pointeurs a NULL */
    if (n != NULL) n->valeur = valeur;
    return n;
}

/* Retire le noeud 'cible' de la liste. 'prec' est le noeud juste avant
   (NULL si cible est la tete). On repare tete, queue et les liens. */
static void retirer(Liste *l, Noeud *prec, Noeud *cible)
{
    if (l->taille == 1) {                          /* dernier noeud : liste vide */
        l->tete = NULL;
        l->queue = NULL;
    } else if (cible == l->tete) {                 /* suppression de la tete */
        l->tete = cible->suivant;
        if (l->type == LISTE_DOUBLE) l->tete->precedent = NULL;
        if (l->type == LISTE_CIRCULAIRE) l->queue->suivant = l->tete;
    } else {                                       /* milieu ou queue */
        prec->suivant = cible->suivant;
        if (l->type == LISTE_DOUBLE && cible->suivant != NULL)
            cible->suivant->precedent = prec;
        if (cible == l->queue) {
            l->queue = prec;
            if (l->type == LISTE_CIRCULAIRE) prec->suivant = l->tete;
        }
    }
    free(cible);
    l->taille--;
}

/* ---------- creation / destruction ---------- */

Liste *liste_creer(TypeListe type)
{
    Liste *l = calloc(1, sizeof(Liste));
    if (l != NULL) l->type = type;
    return l;
}

void liste_vider(Liste *l)
{
    int i, n = l->taille;
    Noeud *cur = l->tete;

    /* on compte les noeuds au lieu de tester NULL :
       sinon une liste circulaire bouclerait a l'infini */
    for (i = 0; i < n; i++) {
        Noeud *suivant = cur->suivant;
        free(cur);
        cur = suivant;
    }
    l->tete = NULL;
    l->queue = NULL;
    l->taille = 0;
    l->etapes = 0;
}

void liste_detruire(Liste *l)
{
    if (l == NULL) return;
    liste_vider(l);
    free(l);
}

Liste *liste_changer_type(Liste *l, TypeListe type)
{
    int i;
    Noeud *cur = l->tete;
    Liste *nouvelle = liste_creer(type);

    if (nouvelle == NULL) return l;
    for (i = 0; i < l->taille; i++) {
        if (liste_inserer_fin(nouvelle, cur->valeur) < 0) {
            liste_detruire(nouvelle);
            return l;
        }
        cur = cur->suivant;
    }
    liste_detruire(l);
    return nouvelle;
}

/* ---------- remplissage ---------- */

int liste_remplir_texte(Liste *l, const char *texte)
{
    int tmp[100], nb = 0, i;
    const char *p = texte;
    char *fin;

    while (*p) {
        long v;
        while (*p == ' ' || *p == ',' || *p == ';' || *p == '\t') p++;
        if (*p == '\0') break;

        v = strtol(p, &fin, 10);
        if (fin == p) return 1;                                   /* pas un entier */
        if (*fin != '\0' && strchr(" ,;\t", *fin) == NULL) return 1;
        if (nb >= 100) return 2;
        tmp[nb++] = (int)v;
        p = fin;
    }
    for (i = 0; i < nb; i++)
        if (liste_inserer_fin(l, tmp[i]) < 0) return 3;
    return 0;
}

void liste_remplir_alea(Liste *l, int n)
{
    int i;
    for (i = 0; i < n; i++)
        if (liste_inserer_fin(l, rand() % 100) < 0) return;
}

/* ---------- insertion ---------- */

int liste_inserer_debut(Liste *l, int valeur)
{
    Noeud *n = nouveau_noeud(valeur);
    if (n == NULL) return -1;

    n->suivant = l->tete;
    if (l->type == LISTE_DOUBLE && l->tete != NULL) l->tete->precedent = n;
    l->tete = n;
    if (l->queue == NULL) l->queue = n;                      /* liste etait vide */
    if (l->type == LISTE_CIRCULAIRE) l->queue->suivant = l->tete;

    l->taille++;
    l->etapes = 1;
    return 1;
}

int liste_inserer_fin(Liste *l, int valeur)
{
    Noeud *n = nouveau_noeud(valeur);
    if (n == NULL) return -1;

    if (l->tete == NULL) {                                   /* liste vide */
        l->tete = n;
        l->queue = n;
    } else {
        l->queue->suivant = n;                               /* grace a 'queue' : pas de parcours */
        if (l->type == LISTE_DOUBLE) n->precedent = l->queue;
        l->queue = n;
    }
    if (l->type == LISTE_CIRCULAIRE) n->suivant = l->tete;   /* retour vers la tete */

    l->taille++;
    l->etapes = 1;
    return 1;
}

int liste_inserer_position(Liste *l, int position, int valeur)
{
    int i;
    Noeud *prec, *n;

    if (position < 0 || position > l->taille) return 0;      /* position invalide */
    if (position == 0) return liste_inserer_debut(l, valeur);
    if (position == l->taille) return liste_inserer_fin(l, valeur);

    prec = l->tete;                                          /* noeud avant la position */
    for (i = 0; i < position - 1; i++) prec = prec->suivant;

    n = nouveau_noeud(valeur);
    if (n == NULL) return -1;
    n->suivant = prec->suivant;
    prec->suivant = n;
    if (l->type == LISTE_DOUBLE) {
        n->precedent = prec;
        n->suivant->precedent = n;
    }
    l->taille++;
    l->etapes = position;
    return 1;
}

/* ---------- suppression ---------- */

int liste_supprimer_valeur(Liste *l, int valeur)
{
    int i;
    Noeud *prec = NULL, *cur = l->tete;

    l->etapes = 0;
    for (i = 0; i < l->taille; i++) {                        /* on compte : pas de boucle infinie */
        l->etapes++;
        if (cur->valeur == valeur) {
            retirer(l, prec, cur);
            return 1;
        }
        prec = cur;
        cur = cur->suivant;
    }
    return 0;                                                /* valeur absente */
}

int liste_supprimer_position(Liste *l, int position)
{
    int i;
    Noeud *prec = NULL, *cur = l->tete;

    if (position < 0 || position >= l->taille) return 0;
    for (i = 0; i < position; i++) {
        prec = cur;
        cur = cur->suivant;
    }
    l->etapes = position + 1;
    retirer(l, prec, cur);
    return 1;
}

/* ---------- tri de la liste ---------- */

/* 1 si la valeur a doit venir strictement avant la valeur b */
static int avant(int a, int b, int croissant)
{
    return croissant ? (a < b) : (a > b);
}

static void echanger_valeurs(Noeud *x, Noeud *y)
{
    int tmp = x->valeur;
    x->valeur = y->valeur;
    y->valeur = tmp;
}

/* Tri par selection : on cherche le "meilleur" noeud du reste de la liste
   et on echange sa valeur avec celle du noeud courant. */
static int tri_selection_liste(Liste *l, int croissant)
{
    int a, b, comparaisons = 0;
    Noeud *i = l->tete, *j, *meilleur;

    for (a = 0; a < l->taille - 1; a++, i = i->suivant) {
        meilleur = i;
        j = i->suivant;
        for (b = a + 1; b < l->taille; b++, j = j->suivant) {
            comparaisons++;
            if (avant(j->valeur, meilleur->valeur, croissant)) meilleur = j;
        }
        if (meilleur != i) echanger_valeurs(i, meilleur);
    }
    return comparaisons;
}

/* Tri par insertion : pour chaque noeud, on cherche sa place dans la partie
   deja triee (depuis la tete, car la liste simple ne recule pas), puis on
   decale les valeurs d'un cran. */
static int tri_insertion_liste(Liste *l, int croissant)
{
    int k, q, r, comparaisons = 0;
    Noeud *courant = l->tete->suivant, *p, *x;

    for (k = 1; k < l->taille; k++, courant = courant->suivant) {
        int cle = courant->valeur, porte;

        p = l->tete;
        for (q = 0; q < k; q++, p = p->suivant) {
            comparaisons++;
            if (avant(cle, p->valeur, croissant)) break;      /* trouve la place */
        }
        if (q < k) {                                          /* decalage jusqu'au noeud courant */
            porte = cle;
            x = p;
            for (r = q; r <= k; r++, x = x->suivant) {
                int tmp = x->valeur;
                x->valeur = porte;
                porte = tmp;
            }
        }
    }
    return comparaisons;
}

/* Tri a bulles : on compare les voisins et on echange s'ils sont mal places. */
static int tri_bulles_liste(Liste *l, int croissant)
{
    int passe = 0, q, echange, comparaisons = 0;
    Noeud *x;

    do {
        echange = 0;
        x = l->tete;
        for (q = 0; q < l->taille - 1 - passe; q++, x = x->suivant) {
            comparaisons++;
            if (avant(x->suivant->valeur, x->valeur, croissant)) {
                echanger_valeurs(x, x->suivant);
                echange = 1;
            }
        }
        passe++;
    } while (echange && passe < l->taille - 1);
    return comparaisons;
}

void liste_trier(Liste *l, MethodeTriListe methode, int croissant)
{
    l->etapes = 0;
    if (l->taille < 2) return;                 /* liste vide ou un seul noeud : deja triee */

    if (methode == LISTE_TRI_SELECTION)      l->etapes = tri_selection_liste(l, croissant);
    else if (methode == LISTE_TRI_INSERTION) l->etapes = tri_insertion_liste(l, croissant);
    else                                     l->etapes = tri_bulles_liste(l, croissant);
}

int liste_est_triee(const Liste *l, int croissant)
{
    int i;
    const Noeud *x = l->tete;

    for (i = 0; i < l->taille - 1; i++, x = x->suivant)
        if (avant(x->suivant->valeur, x->valeur, croissant)) return 0;
    return 1;
}

/* ---------- recherche et parcours ---------- */

int liste_rechercher(Liste *l, int valeur)
{
    int i;
    Noeud *cur = l->tete;

    l->etapes = 0;
    for (i = 0; i < l->taille; i++) {
        l->etapes++;
        if (cur->valeur == valeur) return i;
        cur = cur->suivant;
    }
    return -1;
}

int liste_vers_tableau(const Liste *l, int *tab, int max)
{
    int i, n = (l->taille < max) ? l->taille : max;
    const Noeud *cur = l->tete;

    for (i = 0; i < n; i++) {
        tab[i] = cur->valeur;
        cur = cur->suivant;
    }
    return n;
}

/* Ecrit le parcours sous forme de texte : "7 -> 2 -> 9 -> NULL"
   Liste circulaire : on s'arrete apres 'taille' noeuds et on montre le retour
   vers la tete (symbole de retour), ce qui evite toute boucle infinie. */
void liste_parcours_texte(Liste *l, int inverse, char *buf, size_t taille)
{
    int i;
    size_t pos = 0;
    const Noeud *cur;

    buf[0] = '\0';
    if (l->taille == 0) return;
    if (inverse && l->type != LISTE_DOUBLE) inverse = 0;     /* retour arriere : liste double seulement */

    cur = inverse ? l->queue : l->tete;
    for (i = 0; i < l->taille; i++) {
        if (pos + 24 >= taille) {                            /* plus de place dans le tampon */
            snprintf(buf + pos, taille - pos, "...");
            l->etapes = l->taille;
            return;
        }
        pos += snprintf(buf + pos, taille - pos, "%d \xE2\x86\x92 ", cur->valeur);
        cur = inverse ? cur->precedent : cur->suivant;
    }
    if (l->type == LISTE_CIRCULAIRE)
        snprintf(buf + pos, taille - pos, "\xE2\x86\xBA %d", l->tete->valeur);   /* retour vers la tete */
    else
        snprintf(buf + pos, taille - pos, "NULL");
    l->etapes = l->taille;
}
