#include <math.h>
#include <stdio.h>
#include <string.h>
#include <pango/pangocairo.h>
#include "graphique.h"

#define PLANCHER 1e-7   /* temps minimal pour l'echelle log */

static const double COULEURS[NB_TRIS][3] = {
    {0.89, 0.39, 0.08},  /* selection */
    {0.05, 0.49, 0.53},  /* insertion */
    {0.56, 0.27, 0.68},  /* bulles */
    {0.18, 0.55, 0.34},  /* fusion */
    {0.75, 0.22, 0.17},  /* shell */
    {0.17, 0.24, 0.31}   /* rapide */
};

/* Ecrit un texte avec Pango (necessaire pour afficher l'arabe correctement).
   align : 0 = gauche, 1 = centre, 2 = droite */
static void ecrire(cairo_t *cr, const char *txt, double x, double y,
                   int taille, int gras, int align)
{
    char police[40];
    int w, h;
    PangoLayout *lay = pango_cairo_create_layout(cr);
    PangoFontDescription *fd;

    snprintf(police, sizeof police, "Sans %s%d", gras ? "Bold " : "", taille + 3);
    fd = pango_font_description_from_string(police);
    pango_layout_set_font_description(lay, fd);
    pango_font_description_free(fd);
    pango_layout_set_text(lay, txt, -1);
    pango_layout_get_pixel_size(lay, &w, &h);

    if (align == 1) x -= w / 2.0;
    if (align == 2) x -= w;
    cairo_move_to(cr, x, y);
    pango_cairo_show_layout(cr, lay);
    g_object_unref(lay);
}

/* Convertit une valeur selon l'echelle (lineaire ou log10) */
static double conv(double v, int elog)
{
    if (!elog) return v;
    if (v < PLANCHER) v = PLANCHER;
    return log10(v);
}

void graphique_dessiner(cairo_t *cr, int largeur, int hauteur,
                        const Resultat *res, int nb, int elog,
                        const char *titre, const char *axe_x, const char *axe_y,
                        const char *const *noms)
{
    double g = 104, d = 30, haut = 84, bas = 116;      /* marges */
    double w = largeur - g - d, h = hauteur - haut - bas;
    double xmin, xmax, ymin, ymax, x0, x1, y0, y1;
    int i, a, k;
    char buf[40];
    int present[NB_TRIS] = {0};

    /* fond */
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_paint(cr);
    if (w < 60 || h < 60) return;

    /* titre et unite de l'axe Y */
    cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
    ecrire(cr, titre, g, 14, 13, 1, 0);
    cairo_set_source_rgb(cr, 0.33, 0.35, 0.41);
    ecrire(cr, axe_y, g, 48, 10, 0, 0);

    /* cadre */
    cairo_set_line_width(cr, 1);
    cairo_set_source_rgb(cr, 0.86, 0.86, 0.89);
    cairo_rectangle(cr, g, haut, w, h);
    cairo_stroke(cr);
    if (nb == 0) return;

    /* bornes des donnees */
    xmin = xmax = res[0].taille;
    ymax = PLANCHER;
    ymin = 1e9;
    for (i = 0; i < nb; i++) {
        if (res[i].taille < xmin) xmin = res[i].taille;
        if (res[i].taille > xmax) xmax = res[i].taille;
        if (res[i].temps > ymax) ymax = res[i].temps;
        if (res[i].temps < ymin) ymin = res[i].temps;
        present[res[i].algo] = 1;
    }
    if (ymin < PLANCHER) ymin = PLANCHER;

    x0 = conv(xmin, elog);
    x1 = conv(xmax, elog);
    if (x1 <= x0) x1 = x0 + 1;
    if (elog) {
        y0 = floor(log10(ymin));
        y1 = ceil(log10(ymax));
        if (y1 <= y0) y1 = y0 + 1;
    } else {
        y0 = 0;
        y1 = ymax;
    }

    /* passage valeur -> pixel */
#define PX(v) (g + w * (conv((v), elog) - x0) / (x1 - x0))
#define PY(t) (haut + h - h * (conv((t), elog) - y0) / (y1 - y0))

    /* lignes horizontales + graduations Y */
    cairo_set_line_width(cr, 1);
    if (elog) {
        for (k = (int)y0; k <= (int)y1; k++) {
            double val = pow(10, k), y = PY(val);
            cairo_set_source_rgb(cr, 0.94, 0.94, 0.96);
            cairo_move_to(cr, g, y); cairo_line_to(cr, g + w, y); cairo_stroke(cr);
            snprintf(buf, sizeof buf, "%g", val);
            cairo_set_source_rgb(cr, 0.33, 0.35, 0.41);
            ecrire(cr, buf, g - 8, y - 8, 9, 0, 2);
        }
    } else {
        for (i = 0; i <= 5; i++) {
            double val = y1 * i / 5.0, y = PY(val);
            cairo_set_source_rgb(cr, 0.94, 0.94, 0.96);
            cairo_move_to(cr, g, y); cairo_line_to(cr, g + w, y); cairo_stroke(cr);
            snprintf(buf, sizeof buf, "%.4g", val);
            cairo_set_source_rgb(cr, 0.33, 0.35, 0.41);
            ecrire(cr, buf, g - 8, y - 8, 9, 0, 2);
        }
    }

    /* graduations X */
    cairo_set_source_rgb(cr, 0.33, 0.35, 0.41);
    if (elog) {
        for (k = (int)floor(x0); k <= (int)ceil(x1); k++) {
            if (k < x0 - 1e-9 || k > x1 + 1e-9) continue;
            snprintf(buf, sizeof buf, "%g", pow(10, k));
            ecrire(cr, buf, PX(pow(10, k)), haut + h + 6, 9, 0, 1);
        }
    } else {
        for (i = 0; i <= 5; i++) {
            double val = xmin + (xmax - xmin) * i / 5.0;
            snprintf(buf, sizeof buf, "%.0f", val);
            ecrire(cr, buf, PX(val), haut + h + 6, 9, 0, 1);
        }
    }
    ecrire(cr, axe_x, g + w / 2, haut + h + 28, 10, 0, 1);

    /* courbes : une couleur par algorithme */
    cairo_set_line_width(cr, 3.0);
    for (a = 0; a < NB_TRIS; a++) {
        int premier = 1;
        if (!present[a]) continue;
        cairo_set_source_rgb(cr, COULEURS[a][0], COULEURS[a][1], COULEURS[a][2]);
        for (i = 0; i < nb; i++) {
            if (res[i].algo != a) continue;
            if (premier) cairo_move_to(cr, PX(res[i].taille), PY(res[i].temps));
            else         cairo_line_to(cr, PX(res[i].taille), PY(res[i].temps));
            premier = 0;
        }
        cairo_stroke(cr);
        for (i = 0; i < nb; i++) {              /* les points */
            if (res[i].algo != a) continue;
            cairo_arc(cr, PX(res[i].taille), PY(res[i].temps), 4.5, 0, 2 * M_PI);
            cairo_fill(cr);
        }
    }

    /* legende (3 colonnes) */
    k = 0;
    for (a = 0; a < NB_TRIS; a++) {
        double lx, ly;
        if (!present[a]) continue;
        lx = g + (k % 3) * (w / 3);
        ly = haut + h + 58 + (k / 3) * 24;
        cairo_set_source_rgb(cr, COULEURS[a][0], COULEURS[a][1], COULEURS[a][2]);
        cairo_set_line_width(cr, 3);
        cairo_move_to(cr, lx, ly + 8); cairo_line_to(cr, lx + 22, ly + 8); cairo_stroke(cr);
        ecrire(cr, noms[a], lx + 30, ly, 10, 0, 0);
        k++;
    }
#undef PX
#undef PY
}

int graphique_exporter_png(const char *fichier,
                           const Resultat *res, int nb, int elog,
                           const char *titre, const char *axe_x, const char *axe_y,
                           const char *const *noms)
{
    int ok;
    cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 1000, 600);
    cairo_t *cr = cairo_create(s);

    graphique_dessiner(cr, 1000, 600, res, nb, elog, titre, axe_x, axe_y, noms);
    cairo_destroy(cr);
    ok = (cairo_surface_write_to_png(s, fichier) == CAIRO_STATUS_SUCCESS);
    cairo_surface_destroy(s);
    return ok;
}


/* ======================================================================
   DESSIN D'UNE LISTE CHAINEE (TP2) : des cases reliees par des fleches
   ====================================================================== */

#define BW      76      /* largeur d'une case */
#define BH      48      /* hauteur d'une case */
#define ESPACE  56      /* espace entre deux cases (la fleche) */
#define LIGNE_H 124     /* hauteur d'une ligne de cases */
#define MARGE   30

static void rect_arrondi(cairo_t *cr, double x, double y, double w, double h, double r)
{
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -M_PI / 2, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, M_PI / 2);
    cairo_arc(cr, x + r, y + h - r, r, M_PI / 2, M_PI);
    cairo_arc(cr, x + r, y + r, r, M_PI, 3 * M_PI / 2);
    cairo_close_path(cr);
}

/* Une case. style : 0 normal, 1 surligne, 2 "NULL", 3 retour vers la tete (pointille) */
static void boite(cairo_t *cr, double x, double y, const char *txt, int style)
{
    static const double pointille[] = {4.0, 3.0};

    rect_arrondi(cr, x, y, BW, BH, 8);
    if (style == 1)      cairo_set_source_rgb(cr, 0.79, 0.92, 0.89);
    else if (style == 2) cairo_set_source_rgb(cr, 0.94, 0.94, 0.96);
    else if (style == 3) cairo_set_source_rgb(cr, 0.90, 0.96, 0.94);
    else                 cairo_set_source_rgb(cr, 1.00, 1.00, 1.00);
    cairo_fill_preserve(cr);

    cairo_set_line_width(cr, style == 1 ? 2.5 : 1.8);
    if (style == 1)      cairo_set_source_rgb(cr, 0.14, 0.54, 0.48);
    else if (style == 2) cairo_set_source_rgb(cr, 0.60, 0.61, 0.67);
    else                 cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
    if (style == 3) cairo_set_dash(cr, pointille, 2, 0);
    cairo_stroke(cr);
    cairo_set_dash(cr, NULL, 0, 0);

    if (style == 2) cairo_set_source_rgb(cr, 0.42, 0.44, 0.50);
    else            cairo_set_source_rgb(cr, 0.12, 0.12, 0.12);
    ecrire(cr, txt, x + BW / 2.0, y + BH / 2.0 - 12, 11, style != 2, 1);
}

/* Fleche : un trait + une pointe triangulaire */
static void pointe(cairo_t *cr, double x, double y, double angle)
{
    double t = 8;
    cairo_move_to(cr, x, y);
    cairo_line_to(cr, x - t * cos(angle - 0.4), y - t * sin(angle - 0.4));
    cairo_line_to(cr, x - t * cos(angle + 0.4), y - t * sin(angle + 0.4));
    cairo_close_path(cr);
    cairo_fill(cr);
}

static void fleche(cairo_t *cr, double x1, double y1, double x2, double y2)
{
    cairo_move_to(cr, x1, y1);
    cairo_line_to(cr, x2, y2);
    cairo_stroke(cr);
    pointe(cr, x2, y2, atan2(y2 - y1, x2 - x1));
}

/* position (x, y) de la case numero i quand on met 'par' cases par ligne */
static void position(int i, int par, double *x, double *y)
{
    *x = MARGE + (i % par) * (BW + ESPACE);
    *y = 56 + (i / par) * LIGNE_H;
}

/* Liens entre la case i et la case i+1.
   retour = 1 : on dessine aussi la fleche en sens inverse (liste doublement chainee) */
static void lien(cairo_t *cr, int i, int par, int retour)
{
    double xa, ya, xb, yb, dx, milieu;

    position(i, par, &xa, &ya);
    position(i + 1, par, &xb, &yb);
    cairo_set_line_width(cr, 1.8);
    cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);

    if (i / par == (i + 1) / par) {                 /* meme ligne */
        double y = ya + BH / 2.0;
        if (retour) {
            fleche(cr, xa + BW, y - 7, xb, y - 7);
            fleche(cr, xb, y + 7, xa + BW, y + 7);
        } else {
            fleche(cr, xa + BW, y, xb, y);
        }
    } else {                                        /* retour a la ligne : on passe par le bas */
        double bas = ya + BH;
        dx = retour ? -8 : 0;
        milieu = bas + 26;
        cairo_move_to(cr, xa + BW / 2.0 + dx, bas);
        cairo_line_to(cr, xa + BW / 2.0 + dx, milieu);
        cairo_line_to(cr, xb + BW / 2.0 + dx, milieu);
        cairo_stroke(cr);
        fleche(cr, xb + BW / 2.0 + dx, milieu, xb + BW / 2.0 + dx, yb);
        if (retour) {                               /* sens inverse, un peu decale */
            dx = 8;
            milieu = bas + 38;
            cairo_move_to(cr, xb + BW / 2.0 + dx, yb);
            cairo_line_to(cr, xb + BW / 2.0 + dx, milieu);
            cairo_line_to(cr, xa + BW / 2.0 + dx, milieu);
            cairo_stroke(cr);
            fleche(cr, xa + BW / 2.0 + dx, milieu, xa + BW / 2.0 + dx, bas);
        }
    }
}

void liste_dessiner(cairo_t *cr, int largeur, int hauteur,
                    const int *vals, int nvals, int total,
                    TypeListe type, int surligne,
                    const char *txt_tete, const char *txt_queue,
                    const char *txt_vide, const char *txt_plus)
{
    int par = (largeur - 2 * MARGE + ESPACE) / (BW + ESPACE);   /* cases par ligne */
    int lignes = (hauteur - 66) / LIGNE_H;                        /* lignes visibles */
    int capacite, m, i, terminal;
    char buf[40];
    double x, y;

    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);                    /* fond */
    cairo_paint(cr);
    if (par < 1) par = 1;
    if (lignes < 1) lignes = 1;

    if (total == 0) {                                             /* liste vide */
        cairo_set_source_rgb(cr, 0.33, 0.35, 0.41);
        ecrire(cr, txt_vide, largeur / 2.0, hauteur / 2.0 - 10, 12, 0, 1);
        return;
    }

    capacite = par * lignes - 1;          /* on garde une case pour NULL / le retour */
    if (capacite < 1) capacite = 1;
    m = (nvals < capacite) ? nvals : capacite;
    terminal = (m == total);              /* NULL ou retour : seulement si toute la liste est visible */

    /* les liens d'abord (les cases se dessinent par-dessus) */
    for (i = 0; i < m - 1; i++) lien(cr, i, par, type == LISTE_DOUBLE);
    if (terminal) lien(cr, m - 1, par, 0);

    /* les cases */
    for (i = 0; i < m; i++) {
        position(i, par, &x, &y);
        snprintf(buf, sizeof buf, "%d", vals[i]);
        boite(cr, x, y, buf, i == surligne ? 1 : 0);
    }

    /* case finale : NULL, ou retour explicite vers la tete pour la liste circulaire */
    if (terminal) {
        position(m, par, &x, &y);
        if (type == LISTE_CIRCULAIRE) {
            snprintf(buf, sizeof buf, "\xE2\x86\xBA %d", vals[0]);
            boite(cr, x, y, buf, 3);
        } else {
            boite(cr, x, y, "NULL", 2);
        }
    }

    /* etiquettes tete / queue au-dessus des cases */
    cairo_set_source_rgb(cr, 0.14, 0.54, 0.48);
    position(0, par, &x, &y);
    if (m == total && total == 1) {
        char deux[80];
        snprintf(deux, sizeof deux, "%s / %s", txt_tete, txt_queue);
        ecrire(cr, deux, x + BW / 2.0, y - 26, 9, 1, 1);
    } else {
        ecrire(cr, txt_tete, x + BW / 2.0, y - 26, 9, 1, 1);
        if (terminal) {
            position(m - 1, par, &x, &y);
            ecrire(cr, txt_queue, x + BW / 2.0, y - 26, 9, 1, 1);
        }
    }

    if (m < total && txt_plus != NULL) {                          /* liste trop longue */
        cairo_set_source_rgb(cr, 0.33, 0.35, 0.41);
        ecrire(cr, txt_plus, MARGE, hauteur - 26, 10, 0, 0);
    }
}


/* ======================================================================
   DESSIN DES ARBRES (TP2) : binaires (ABR, AVL, rouge-noir, binaire), n-aire et B+
   Abscisse d'un noeud = son rang dans le parcours infixe (cles croissantes de gauche a droite)
   Ordonnee d'un noeud = sa profondeur
   ====================================================================== */

#define ARB_MARGE   34

typedef struct {
    const NoeudArbre *n;
    int rang;                 /* rang infixe : 0 = noeud le plus a gauche */
    int prof;                 /* profondeur : 0 = racine */
} PosNoeud;

/* remplit pos[] dans l'ordre infixe */
static void arb_placer(const NoeudArbre *n, int prof, PosNoeud *pos, int *nb)
{
    if (n == NULL || *nb >= ARBRE_MAX_NOEUDS) return;
    arb_placer(n->gauche, prof + 1, pos, nb);
    pos[*nb].n = n;
    pos[*nb].rang = *nb;
    pos[*nb].prof = prof;
    (*nb)++;
    arb_placer(n->droite, prof + 1, pos, nb);
}

static int arb_indice(const PosNoeud *pos, int nb, const NoeudArbre *n)
{
    int i;
    for (i = 0; i < nb; i++) if (pos[i].n == n) return i;
    return -1;
}

/* hauteur stockee dans un noeud AVL (0 si le noeud n'existe pas) */
static int arb_hauteur_noeud(const NoeudArbre *n)
{
    return (n != NULL) ? n->hauteur : 0;
}

/* Texte d'une cle dans un noeud : une cle trop longue (chaine de caracteres) est coupee et finit par "..."
   (le texte complet reste affiche dans les messages et sous l'arbre). maxcar = nombre de caracteres au plus. */
static void texte_cle(char *buf, size_t taille, int cle, int maxcar)
{
    const char *t = arbre_cle_texte(cle);

    if (g_utf8_strlen(t, -1) <= maxcar) {
        snprintf(buf, taille, "%s", t);
    } else {
        const char *fin = g_utf8_offset_to_pointer(t, maxcar - 1);
        snprintf(buf, taille, "%.*s\xE2\x80\xA6", (int)(fin - t), t);
    }
}

/* indice de la cle dans un tableau de cles (-1 si absente) */
static int arb_cle_dans(const int *tab, int nb, int cle)
{
    int i;
    for (i = 0; i < nb; i++) if (tab[i] == cle) return i;
    return -1;
}

/* ----------------------------------------------------------------------
   ARBRE N-AIRE : abscisse d'un noeud = milieu de ses enfants (une feuille prend la place suivante),
   ordonnee = profondeur. Les enfants sont lus avec "premier enfant / frere suivant".
   ---------------------------------------------------------------------- */
typedef struct {
    const NoeudArbre *n;
    double rang;              /* position horizontale, en "places de feuille" */
    int prof;
    int pere;                 /* indice du pere dans le tableau (-1 pour la racine) */
} GenPos;

static int gen_placer(const NoeudArbre *n, int prof, int pere, GenPos *pos, int *nb, int *feuilles)
{
    const NoeudArbre *c;
    int idx, premier = -1, dernier = -1;

    if (*nb >= ARBRE_MAX_NOEUDS) return -1;
    idx = (*nb)++;
    pos[idx].n = n;
    pos[idx].prof = prof;
    pos[idx].pere = pere;
    for (c = n->gauche; c != NULL; c = c->droite) {
        int j = gen_placer(c, prof + 1, idx, pos, nb, feuilles);
        if (j < 0) continue;
        if (premier < 0) premier = j;
        dernier = j;
    }
    if (premier < 0) pos[idx].rang = (*feuilles)++;
    else             pos[idx].rang = (pos[premier].rang + pos[dernier].rang) / 2.0;
    return idx;
}

static void gen_dessiner(cairo_t *cr, int largeur, int hauteur, const Arbre *a,
                         const int *chemin, int nchemin, int trouve,
                         const int *visite, int nvisite)
{
    GenPos pos[ARBRE_MAX_NOEUDS];
    int nb = 0, feuilles = 0, niveaux, i, taille_police;
    double dx, dy, r, ox, oy;
    char buf[40];

    gen_placer(a->racine, 0, -1, pos, &nb, &feuilles);
    niveaux = 1;                                                  /* hauteur lue sur les positions : ne depend pas du type */
    for (i = 0; i < nb; i++) if (pos[i].prof + 1 > niveaux) niveaux = pos[i].prof + 1;
    dx = (feuilles > 1) ? (largeur - 2.0 * ARB_MARGE) / (feuilles - 1) : 0;
    if (dx > 64) dx = 64;
    dy = (niveaux > 1) ? (hauteur - 2.0 * ARB_MARGE) / (niveaux - 1) : 0;
    if (dy > 78) dy = 78;
    if (dy < 1) dy = 1;
    r = 21;
    if (feuilles > 1 && dx * 0.46 < r) r = dx * 0.46;
    if (niveaux > 1 && dy * 0.46 < r) r = dy * 0.46;
    if (r < 3.5) r = 3.5;
    ox = (largeur - dx * (feuilles - 1)) / 2.0;
    oy = ARB_MARGE;

    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    for (i = 1; i < nb; i++) {                                    /* liens pere -> enfant */
        const GenPos *e = &pos[i], *p = &pos[e->pere];
        int ip = arb_cle_dans(chemin, nchemin, p->n->cle);
        int jp = arb_cle_dans(chemin, nchemin, e->n->cle);
        int sur_chemin = (nchemin > 0 && ip >= 0 && jp == ip + 1);

        if (sur_chemin) {
            cairo_set_line_width(cr, 3.2);
            if (trouve) cairo_set_source_rgb(cr, 0.14, 0.54, 0.48);
            else        cairo_set_source_rgb(cr, 0.89, 0.39, 0.08);
        } else {
            cairo_set_line_width(cr, 1.8);
            cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
        }
        cairo_move_to(cr, ox + p->rang * dx, oy + p->prof * dy);
        cairo_line_to(cr, ox + e->rang * dx, oy + e->prof * dy);
        cairo_stroke(cr);
    }

    taille_police = (r >= 17) ? 10 : (r >= 12 ? 8 : (r >= 9 ? 6 : 4));
    for (i = 0; i < nb; i++) {                                    /* noeuds */
        double x = ox + pos[i].rang * dx, y = oy + pos[i].prof * dy;
        int cle = pos[i].n->cle;
        int ic = arb_cle_dans(chemin, nchemin, cle);
        int fort = (ic >= 0 && ic == nchemin - 1 && trouve);

        cairo_new_path(cr);
        cairo_arc(cr, x, y, r, 0, 2 * M_PI);
        if (fort)                    cairo_set_source_rgb(cr, 0.14, 0.54, 0.48);
        else if (ic >= 0 && trouve)  cairo_set_source_rgb(cr, 0.79, 0.92, 0.89);
        else if (ic >= 0)            cairo_set_source_rgb(cr, 0.99, 0.90, 0.80);
        else                         cairo_set_source_rgb(cr, 1.00, 1.00, 1.00);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, ic >= 0 ? 2.6 : 1.8);
        if (ic >= 0 && trouve) cairo_set_source_rgb(cr, 0.14, 0.54, 0.48);
        else if (ic >= 0)      cairo_set_source_rgb(cr, 0.89, 0.39, 0.08);
        else                   cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
        cairo_stroke(cr);

        if (r >= 7) {
            int ts = taille_police;
            texte_cle(buf, sizeof buf, cle, 6);
            if (strlen(buf) > 3 && ts > 6) ts -= 2;
            if (fort) cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
            else      cairo_set_source_rgb(cr, 0.12, 0.12, 0.12);
            ecrire(cr, buf, x, y - (ts + 3) * 0.74, ts, 1, 1);
        }
    }

    if (nvisite > 0 && r >= 10) {                                 /* numeros d'ordre d'un parcours */
        for (i = 0; i < nb; i++) {
            double x = ox + pos[i].rang * dx + r * 0.80, y = oy + pos[i].prof * dy - r * 0.80;
            int k = arb_cle_dans(visite, nvisite, pos[i].n->cle);

            if (k < 0) continue;
            cairo_new_path(cr);
            cairo_arc(cr, x, y, 8.5, 0, 2 * M_PI);
            cairo_set_source_rgb(cr, 0.89, 0.39, 0.08);
            cairo_fill(cr);
            snprintf(buf, sizeof buf, "%d", k + 1);
            cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
            ecrire(cr, buf, x, y - 8, 5, 1, 1);
        }
    }
}

/* ----------------------------------------------------------------------
   ARBRE B+ : chaque noeud est un rectangle divise en cases (une par cle).
   Les feuilles sont posees cote a cote, chaque noeud interne est centre au-dessus de ses enfants,
   et une fleche relie chaque feuille a la suivante.
   ---------------------------------------------------------------------- */
#define BP_POS_MAX 256

typedef struct {
    const NoeudB *n;
    double cx;                /* centre, en "largeurs de case" */
    int niv;
    int pere;
    int sur_chemin;           /* 1 = noeud traverse par la recherche */
} BpPos;

static int bp_placer(const NoeudB *n, int niv, int pere, BpPos *pos, int *nb, double *x)
{
    int idx, i, premier = -1, dernier = -1;

    if (*nb >= BP_POS_MAX) return -1;
    idx = (*nb)++;
    pos[idx].n = n;
    pos[idx].niv = niv;
    pos[idx].pere = pere;
    pos[idx].sur_chemin = 0;
    if (n->feuille) {
        pos[idx].cx = *x + n->nb / 2.0;
        *x += n->nb + 0.7;                                        /* petit espace entre deux feuilles */
        return idx;
    }
    for (i = 0; i <= n->nb; i++) {
        int j = bp_placer(n->enf[i], niv + 1, idx, pos, nb, x);
        if (j < 0) continue;
        if (premier < 0) premier = j;
        dernier = j;
    }
    pos[idx].cx = (premier < 0) ? *x : (pos[premier].cx + pos[dernier].cx) / 2.0;
    return idx;
}

static int bp_trouver_indice(const BpPos *pos, int nb, const NoeudB *n)
{
    int i;
    for (i = 0; i < nb; i++) if (pos[i].n == n) return i;
    return -1;
}

static void bp_dessiner(cairo_t *cr, int largeur, int hauteur, const Arbre *a,
                        const int *chemin, int nchemin, int trouve)
{
    BpPos pos[BP_POS_MAX];
    int nb = 0, niveaux, i, k, ts;
    double x = 0, total, s, h, dy, ox, oy;
    int cle_cherchee = (nchemin > 0) ? chemin[0] : 0;
    char buf[40];

    bp_placer(a->bracine, 0, -1, pos, &nb, &x);
    total = x - 0.7;                                              /* largeur totale en cases */
    niveaux = arbre_hauteur(a);
    s = (largeur - 2.0 * ARB_MARGE) / (total > 1 ? total : 1);    /* largeur d'une case en pixels */
    if (s > 34) s = 34;
    if (s < 3) s = 3;
    h = (s < 14) ? 14 : (s > 30 ? 30 : s);                        /* hauteur d'un noeud */
    dy = (niveaux > 1) ? (hauteur - 2.0 * ARB_MARGE - h) / (niveaux - 1) : 0;
    if (dy > 80) dy = 80;
    if (dy < h + 6) dy = h + 6;
    ox = (largeur - total * s) / 2.0;
    oy = ARB_MARGE;
    ts = (s >= 26) ? 10 : (s >= 18 ? 8 : 6);

    if (nchemin > 0) {                                            /* la descente de la recherche : noeuds traverses */
        const NoeudB *n = a->bracine;
        while (n != NULL) {
            int j = bp_trouver_indice(pos, nb, n), c = 0;
            if (j >= 0) pos[j].sur_chemin = 1;
            if (n->feuille) break;
            while (c < n->nb && arbre_cle_comparer(cle_cherchee, n->cles[c]) >= 0) c++;
            n = n->enf[c];
        }
    }

    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    for (i = 1; i < nb; i++) {                                    /* liens pere -> enfant */
        const BpPos *e = &pos[i], *p = &pos[e->pere];

        if (e->pere < 0) continue;
        if (e->sur_chemin && p->sur_chemin) {
            cairo_set_line_width(cr, 3.2);
            if (trouve) cairo_set_source_rgb(cr, 0.14, 0.54, 0.48);
            else        cairo_set_source_rgb(cr, 0.89, 0.39, 0.08);
        } else {
            cairo_set_line_width(cr, 1.8);
            cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
        }
        cairo_move_to(cr, ox + p->cx * s, oy + p->niv * dy + h);
        cairo_line_to(cr, ox + e->cx * s, oy + e->niv * dy);
        cairo_stroke(cr);
    }

    for (i = 0; i < nb; i++) {                                    /* fleches entre feuilles voisines */
        int j;

        if (!pos[i].n->feuille || pos[i].n->suivant == NULL) continue;
        j = bp_trouver_indice(pos, nb, pos[i].n->suivant);
        if (j < 0) continue;
        cairo_set_source_rgb(cr, 0.35, 0.37, 0.43);
        cairo_set_line_width(cr, 1.6);
        cairo_move_to(cr, ox + (pos[i].cx + pos[i].n->nb / 2.0) * s, oy + pos[i].niv * dy + h / 2);
        cairo_line_to(cr, ox + (pos[j].cx - pos[j].n->nb / 2.0) * s - 5, oy + pos[j].niv * dy + h / 2);
        cairo_stroke(cr);
        pointe(cr, ox + (pos[j].cx - pos[j].n->nb / 2.0) * s - 1, oy + pos[j].niv * dy + h / 2, 0);
    }

    for (i = 0; i < nb; i++) {                                    /* noeuds : rectangles de cases */
        const NoeudB *n = pos[i].n;
        double w = n->nb * s, x0 = ox + pos[i].cx * s - w / 2, y0 = oy + pos[i].niv * dy;
        int sur = pos[i].sur_chemin;
        int dernier = sur && n->feuille;

        cairo_new_path(cr);
        cairo_rectangle(cr, x0, y0, w, h);
        if (sur && dernier && trouve) cairo_set_source_rgb(cr, 0.79, 0.92, 0.89);
        else if (sur)                 cairo_set_source_rgb(cr, 0.99, 0.90, 0.80);
        else if (n->feuille)          cairo_set_source_rgb(cr, 0.93, 0.97, 0.96);
        else                          cairo_set_source_rgb(cr, 0.95, 0.95, 0.98);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, sur ? 2.6 : 1.8);
        if (sur && trouve)  cairo_set_source_rgb(cr, 0.14, 0.54, 0.48);
        else if (sur)       cairo_set_source_rgb(cr, 0.89, 0.39, 0.08);
        else                cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
        cairo_stroke(cr);

        for (k = 0; k < n->nb; k++) {
            double cx = x0 + (k + 0.5) * s;

            if (k > 0) {                                          /* trait entre deux cases */
                cairo_set_line_width(cr, 1.0);
                cairo_set_source_rgb(cr, 0.55, 0.57, 0.63);
                cairo_move_to(cr, x0 + k * s, y0);
                cairo_line_to(cr, x0 + k * s, y0 + h);
                cairo_stroke(cr);
            }
            if (sur && dernier && trouve && n->cles[k] == cle_cherchee) {   /* la cle trouvee */
                cairo_new_path(cr);
                cairo_rectangle(cr, x0 + k * s, y0, s, h);
                cairo_set_source_rgb(cr, 0.14, 0.54, 0.48);
                cairo_fill(cr);
                cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
            } else {
                cairo_set_source_rgb(cr, 0.12, 0.12, 0.12);
            }
            if (s >= 9) {
                int t = ts;
                texte_cle(buf, sizeof buf, n->cles[k], 5);
                if (strlen(buf) > 2 && s < 26 && t > 6) t -= 2;
                ecrire(cr, buf, cx, y0 + h / 2.0 - (t + 3) * 0.74, t, n->feuille, 1);
            }
        }
    }
}

void arbre_dessiner_naire(cairo_t *cr, int largeur, int hauteur, const Arbre *a)
{
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_paint(cr);
    if (a->racine == NULL) return;
    gen_dessiner(cr, largeur, hauteur, a, NULL, 0, 0, NULL, 0);
}

void arbre_dessiner(cairo_t *cr, int largeur, int hauteur, const Arbre *a,
                    const int *chemin, int nchemin, int trouve,
                    const int *visite, int nvisite, const char *txt_vide)
{
    PosNoeud pos[ARBRE_MAX_NOEUDS];
    int nb = 0, niveaux, i, taille_police;
    double dx, dy, r, ox, oy;
    char buf[40];

    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);                    /* fond */
    cairo_paint(cr);

    if (a->type == ARBRE_BPLUS && a->bracine != NULL) {          /* arbre B+ : dessin a part (noeuds a plusieurs cles) */
        bp_dessiner(cr, largeur, hauteur, a, chemin, nchemin, trouve);
        return;
    }
    if (a->type == ARBRE_NAIRE && a->racine != NULL) {         /* arbre n-aire : plusieurs enfants par noeud */
        gen_dessiner(cr, largeur, hauteur, a, chemin, nchemin, trouve, visite, nvisite);
        return;
    }
    if (a->type != ARBRE_BPLUS) arb_placer(a->racine, 0, pos, &nb);
    if (nb == 0) {                                                /* arbre vide */
        cairo_set_source_rgb(cr, 0.33, 0.35, 0.41);
        ecrire(cr, txt_vide, largeur / 2.0, hauteur / 2.0 - 10, 12, 0, 1);
        return;
    }

    niveaux = arbre_hauteur(a);
    dx = (nb > 1) ? (largeur - 2.0 * ARB_MARGE) / (nb - 1) : 0;
    if (dx > 64) dx = 64;                                         /* petit arbre : on ne l'etire pas trop */
    dy = (niveaux > 1) ? (hauteur - 2.0 * ARB_MARGE) / (niveaux - 1) : 0;
    if (dy > 78) dy = 78;
    if (dy < 1) dy = 1;

    r = 21;                                                       /* rayon : s'adapte si l'arbre est grand */
    if (nb > 1 && dx * 0.46 < r) r = dx * 0.46;
    if (niveaux > 1 && dy * 0.46 < r) r = dy * 0.46;
    if (r < 3.5) r = 3.5;

    ox = (largeur - dx * (nb - 1)) / 2.0;                         /* arbre centre horizontalement */
    oy = ARB_MARGE;

    /* ----- les liens parent -> enfant (dessines en premier) ----- */
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    for (i = 0; i < nb; i++) {
        const NoeudArbre *enfants[2];
        int k;

        enfants[0] = pos[i].n->gauche;
        enfants[1] = pos[i].n->droite;
        for (k = 0; k < 2; k++) {
            int j, ip, jp, sur_chemin;
            double x1, y1, x2, y2;

            if (enfants[k] == NULL) continue;
            j = arb_indice(pos, nb, enfants[k]);
            if (j < 0) continue;
            x1 = ox + pos[i].rang * dx;  y1 = oy + pos[i].prof * dy;
            x2 = ox + pos[j].rang * dx;  y2 = oy + pos[j].prof * dy;

            ip = arb_cle_dans(chemin, nchemin, pos[i].n->cle);
            jp = arb_cle_dans(chemin, nchemin, enfants[k]->cle);
            sur_chemin = (nchemin > 0 && ip >= 0 && jp == ip + 1);

            if (sur_chemin) {
                cairo_set_line_width(cr, 3.2);
                if (trouve) cairo_set_source_rgb(cr, 0.14, 0.54, 0.48);
                else        cairo_set_source_rgb(cr, 0.89, 0.39, 0.08);
            } else {
                cairo_set_line_width(cr, 1.8);
                cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
            }
            cairo_move_to(cr, x1, y1);
            cairo_line_to(cr, x2, y2);
            cairo_stroke(cr);
        }
    }

    /* ----- les noeuds ----- */
    taille_police = (r >= 17) ? 10 : (r >= 12 ? 8 : (r >= 9 ? 6 : 4));
    for (i = 0; i < nb; i++) {
        double x = ox + pos[i].rang * dx, y = oy + pos[i].prof * dy;
        int cle = pos[i].n->cle;
        int ic = arb_cle_dans(chemin, nchemin, cle);              /* position dans le chemin (-1 = hors chemin) */
        int dernier = (ic >= 0 && ic == nchemin - 1);
        int fort = (dernier && trouve);                           /* noeud trouve : plein */
        int rn = (a->type == ARBRE_RN);                           /* rouge-noir : le noeud garde sa couleur */

        if (rn && ic >= 0) {                                      /* rouge-noir : le chemin est un anneau autour du noeud */
            cairo_new_path(cr);
            cairo_arc(cr, x, y, r + 4, 0, 2 * M_PI);
            cairo_set_line_width(cr, 3.2);
            if (trouve) cairo_set_source_rgb(cr, 0.14, 0.54, 0.48);
            else        cairo_set_source_rgb(cr, 0.89, 0.39, 0.08);
            cairo_stroke(cr);
        }

        cairo_new_path(cr);                                       /* efface le point courant laisse par le texte */
        cairo_arc(cr, x, y, r, 0, 2 * M_PI);
        if (rn)             { if (pos[i].n->rouge) cairo_set_source_rgb(cr, 0.80, 0.16, 0.16);
                              else                 cairo_set_source_rgb(cr, 0.13, 0.13, 0.15); }
        else if (fort)      cairo_set_source_rgb(cr, 0.14, 0.54, 0.48);
        else if (ic >= 0 && trouve)  cairo_set_source_rgb(cr, 0.79, 0.92, 0.89);
        else if (ic >= 0)   cairo_set_source_rgb(cr, 0.99, 0.90, 0.80);
        else                cairo_set_source_rgb(cr, 1.00, 1.00, 1.00);
        cairo_fill_preserve(cr);

        if (rn) {
            cairo_set_line_width(cr, 1.8);
            if (pos[i].n->rouge) cairo_set_source_rgb(cr, 0.45, 0.06, 0.06);
            else                 cairo_set_source_rgb(cr, 0.00, 0.00, 0.00);
        } else {
            cairo_set_line_width(cr, ic >= 0 ? 2.6 : 1.8);
            if (ic >= 0 && trouve)  cairo_set_source_rgb(cr, 0.14, 0.54, 0.48);
            else if (ic >= 0)       cairo_set_source_rgb(cr, 0.89, 0.39, 0.08);
            else                    cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
        }
        cairo_stroke(cr);

        if (r >= 7) {                                             /* la cle (trop petit : on ne l'ecrit pas) */
            int ts = taille_police;
            texte_cle(buf, sizeof buf, cle, 6);
            if (strlen(buf) > 3 && ts > 6) ts -= 2;
            if (fort || rn) cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
            else            cairo_set_source_rgb(cr, 0.12, 0.12, 0.12);
            ecrire(cr, buf, x, y - (ts + 3) * 0.74, ts, 1, 1);
        }
    }

    /* ----- AVL : facteur d'equilibre (hauteur gauche - hauteur droite) dans une petite etiquette ----- */
    if (a->type == ARBRE_AVL && r >= 10) {
        for (i = 0; i < nb; i++) {
            const NoeudArbre *n = pos[i].n;
            double bx = ox + pos[i].rang * dx + r * 0.9, by = oy + pos[i].prof * dy + r * 0.9 + 3;
            int bal = arb_hauteur_noeud(n->gauche) - arb_hauteur_noeud(n->droite);

            cairo_new_path(cr);
            cairo_rectangle(cr, bx - 10, by - 6.5, 20, 13);
            cairo_set_source_rgb(cr, 0.96, 0.97, 0.98);
            cairo_fill_preserve(cr);
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgb(cr, 0.72, 0.75, 0.80);
            cairo_stroke(cr);
            if (bal == 0) snprintf(buf, sizeof buf, "0");
            else          snprintf(buf, sizeof buf, "%+d", bal);
            cairo_set_source_rgb(cr, 0.30, 0.33, 0.40);
            ecrire(cr, buf, bx, by - 8, 5, 1, 1);
        }
    }

    /* ----- numeros d'ordre d'un parcours : petite pastille en haut a droite de chaque noeud ----- */
    if (nvisite > 0 && r >= 10) {
        for (i = 0; i < nb; i++) {
            double x = ox + pos[i].rang * dx + r * 0.80, y = oy + pos[i].prof * dy - r * 0.80;
            int k = arb_cle_dans(visite, nvisite, pos[i].n->cle);

            if (k < 0) continue;
            cairo_new_path(cr);
            cairo_arc(cr, x, y, 8.5, 0, 2 * M_PI);
            cairo_set_source_rgb(cr, 0.89, 0.39, 0.08);
            cairo_fill(cr);
            snprintf(buf, sizeof buf, "%d", k + 1);
            cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
            ecrire(cr, buf, x, y - 8, 5, 1, 1);
        }
    }
}

/* ----------------------------------------------------------------------
   GRAPHE : sommets sur un cercle, aretes avec poids, chemin minimum en vert
   ---------------------------------------------------------------------- */

/* texte centre (horizontalement et verticalement) sur le point (x, y) */
static void gr_texte_centre(cairo_t *cr, const char *txt, double x, double y, int taille, int gras)
{
    char police[40];
    int w, h;
    PangoLayout *lay = pango_cairo_create_layout(cr);
    PangoFontDescription *fd;

    snprintf(police, sizeof police, "Sans %s%d", gras ? "Bold " : "", taille + 3);
    fd = pango_font_description_from_string(police);
    pango_layout_set_font_description(lay, fd);
    pango_font_description_free(fd);
    pango_layout_set_text(lay, txt, -1);
    pango_layout_get_pixel_size(lay, &w, &h);
    cairo_move_to(cr, x - w / 2.0, y - h / 2.0);
    pango_cairo_show_layout(cr, lay);
    g_object_unref(lay);
}

/* nom coupe s'il est trop long pour le sommet (finit par "...") */
static void gr_nom_court(char *buf, size_t taille, const char *nom, int maxcar)
{
    if (g_utf8_strlen(nom, -1) <= maxcar) {
        snprintf(buf, taille, "%s", nom);
    } else {
        const char *fin = g_utf8_offset_to_pointer(nom, maxcar - 1);
        snprintf(buf, taille, "%.*s\xE2\x80\xA6", (int)(fin - nom), nom);
    }
}

static void gr_pointe(cairo_t *cr, double x, double y, double angle)
{
    double a = 11.0;

    cairo_move_to(cr, x, y);
    cairo_line_to(cr, x - a * cos(angle - 0.42), y - a * sin(angle - 0.42));
    cairo_line_to(cr, x - a * cos(angle + 0.42), y - a * sin(angle + 0.42));
    cairo_close_path(cr);
    cairo_fill(cr);
}

/* indice de v dans le chemin (-1 si absent) */
static int gr_dans_chemin(const int *chemin, int n, int v)
{
    int i;
    for (i = 0; i < n; i++) if (chemin[i] == v) return i;
    return -1;
}

/* 1 si l'arete i -> j fait partie du chemin (dans un graphe non oriente, dans les deux sens) */
static int gr_arete_chemin(const Graphe *g, const int *chemin, int n, int i, int j)
{
    int k;
    for (k = 0; k + 1 < n; k++) {
        if (chemin[k] == i && chemin[k + 1] == j) return 1;
        if (!g->oriente && chemin[k] == j && chemin[k + 1] == i) return 1;
    }
    return 0;
}

void graphe_dessiner(cairo_t *cr, int largeur, int hauteur, const Graphe *g,
                     const int *chemin, int nchemin, const double *dist, int src,
                     const char *txt_vide)
{
    double cx = largeur / 2.0, cy = hauteur / 2.0, R, r;
    double px[GR_MAX], py[GR_MAX];
    int i, j, n = g->n;
    char buf[48], nom[GR_NOM + 4];

    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);                    /* fond */
    cairo_paint(cr);

    if (n == 0) {
        cairo_set_source_rgb(cr, 0.33, 0.35, 0.41);
        gr_texte_centre(cr, txt_vide, cx, cy, 12, 0);
        return;
    }

    r = (n <= 10) ? 23 : 19;                                     /* rayon des sommets */
    R = ((largeur < hauteur ? largeur : hauteur) / 2.0) - r - 34;
    if (R < 30) R = 30;
    for (i = 0; i < n; i++) {                                    /* sommets sur un cercle, le premier en haut */
        double a = -M_PI / 2 + 2 * M_PI * i / n;
        px[i] = (n == 1) ? cx : cx + R * cos(a);
        py[i] = (n == 1) ? cy : cy + R * sin(a);
    }

    /* ----- les aretes (dessinees en premier) ----- */
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            double dx, dy, len, ux, uy, nx, ny, off, x1, y1, x2, y2, mx, my;
            int sur = 0, inverse;

            if (!g->arete[i][j]) continue;
            if (!g->oriente && j < i) continue;                  /* non oriente : une seule fois par paire */
            dx = px[j] - px[i];
            dy = py[j] - py[i];
            len = sqrt(dx * dx + dy * dy);
            if (len < 1) continue;
            ux = dx / len;  uy = dy / len;
            nx = -uy;       ny = ux;
            inverse = g->oriente && g->arete[j][i];              /* arete dans les deux sens : on decale chaque trait */
            off = inverse ? 9 : 0;
            x1 = px[i] + ux * r + nx * off;  y1 = py[i] + uy * r + ny * off;
            x2 = px[j] - ux * r + nx * off;  y2 = py[j] - uy * r + ny * off;

            sur = (nchemin > 1) && gr_arete_chemin(g, chemin, nchemin, i, j);
            if (sur) { cairo_set_line_width(cr, 3.6); cairo_set_source_rgb(cr, 0.14, 0.54, 0.48); }
            else     { cairo_set_line_width(cr, 1.8); cairo_set_source_rgb(cr, 0.14, 0.15, 0.18); }
            cairo_move_to(cr, x1, y1);
            cairo_line_to(cr, x2, y2);
            cairo_stroke(cr);
            if (g->oriente) gr_pointe(cr, x2, y2, atan2(dy, dx));

            /* poids : au milieu de l'arete, sur un petit fond blanc */
            graphe_poids_texte(g->poids[i][j], buf, sizeof buf);
            mx = (x1 + x2) / 2.0;  my = (y1 + y2) / 2.0;
            if (inverse) { mx += nx * 7; my += ny * 7; }
            cairo_set_source_rgb(cr, 1, 1, 1);
            cairo_rectangle(cr, mx - 4.5 * strlen(buf) - 3, my - 9, 9.0 * strlen(buf) + 6, 18);
            cairo_fill(cr);
            if (sur) cairo_set_source_rgb(cr, 0.10, 0.42, 0.37);
            else     cairo_set_source_rgb(cr, 0.75, 0.22, 0.17);
            gr_texte_centre(cr, buf, mx, my, 8, 1);
        }
    }

    /* ----- les sommets ----- */
    for (i = 0; i < n; i++) {
        int ic = gr_dans_chemin(chemin, nchemin, i);
        int est_src = (dist != NULL && i == src);

        cairo_new_path(cr);
        cairo_arc(cr, px[i], py[i], r, 0, 2 * M_PI);
        if (ic >= 0) cairo_set_source_rgb(cr, 0.14, 0.54, 0.48);        /* sur le chemin : plein vert */
        else         cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
        cairo_fill_preserve(cr);
        cairo_set_line_width(cr, est_src ? 4.0 : 2.0);
        if (est_src) cairo_set_source_rgb(cr, 0.89, 0.39, 0.08);        /* origine : anneau orange */
        else         cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
        cairo_stroke(cr);

        gr_nom_court(nom, sizeof nom, g->nom[i], (r > 20) ? 5 : 4);
        if (ic >= 0) cairo_set_source_rgb(cr, 1, 1, 1);
        else         cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
        gr_texte_centre(cr, nom, px[i], py[i], (r > 20) ? 9 : 7, 1);

        if (dist != NULL) {                                              /* distance sous le sommet */
            if (dist[i] >= GR_INF) snprintf(buf, sizeof buf, "\xE2\x88\x9E");
            else                   graphe_poids_texte(dist[i], buf, sizeof buf);
            cairo_set_source_rgb(cr, 0.33, 0.35, 0.41);
            gr_texte_centre(cr, buf, px[i], py[i] + r + 10, 8, 0);
        }
    }
}
