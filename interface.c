/* ======================================================================
   interface.c : toute la fenetre de AlgoScope

   Organisation (de haut en bas dans ce fichier) :
     1. donnees et widgets
     2. petites aides communes
     3. ACCUEIL        : 4 cartes (Tableau, Liste, Arbre, Graphe)
     4. PAGE TABLEAU   : menu d'etapes a gauche, tableau ET courbes toujours visibles
     5. PAGE LISTES    : menu d'etapes a gauche, liste toujours visible
     5b. PAGE ARBRE    : menu d'etapes a gauche, arbre (ABR, AVL, rouge-noir, binaire, n-aire ou B+) toujours visible
     5c. PAGE GRAPHE   : menu d'etapes a gauche, graphe (oriente ou non, 4 types de sommets) toujours visible,
                         chemin minimum par Dijkstra ou Bellman-Ford
     7. fenetre, langue, mode sombre, navigation
   ====================================================================== */
#include <gtk/gtk.h>
#include <math.h>
#include <glib/gstdio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "interface.h"
#include "tableau.h"
#include "tri.h"
#include "mesure.h"
#include "langue.h"
#include "graphique.h"
#include "liste.h"
#include "arbre.h"
#include "graphe.h"

#define MAX_RES      100
#define NB_TAILLES   7
#define NB_REPS      4
#define NB_ETAPES_T  5        /* etapes du tableau : donnees, trier, comparer, courbes, aide */
#define NB_ETAPES_L  6        /* etapes des listes : creer, inserer, supprimer, ... */
#define NB_TYPES_A   6        /* variantes d'arbre : ABR, AVL, rouge-noir, binaire, n-aire, B+ (meme ordre que TypeArbre) */
#define NB_ETAPES_A  8        /* etapes de l'arbre : construire, inserer, supprimer, rechercher, parcours, trier, modifier, transformer */
#define LIGNES_PAGE  100      /* valeurs affichees d'un coup dans l'apercu */
#define MAX_COPIE    200      /* valeurs de la liste copiees pour le dessin */

static const int TAILLES[NB_TAILLES] = {100, 500, 1000, 5000, 10000, 50000, 100000};
static const int REPS[NB_REPS] = {1, 3, 5, 10};

#define AJOUTER(boite, w)  gtk_box_pack_start(GTK_BOX(boite), (w), FALSE, FALSE, 0)
#define REMPLIR(boite, w)  gtk_box_pack_start(GTK_BOX(boite), (w), TRUE, TRUE, 0)

typedef enum { PAGE_ACCUEIL, PAGE_TABLEAU, PAGE_LISTES, PAGE_ARBRE, PAGE_GRAPHE } Page;

/* ================= 1. DONNEES ET WIDGETS ================= */

/* ----- fenetre ----- */
static GtkWidget *fenetre, *pages, *lbl_titre, *lbl_sous_titre, *lbl_langue;
static GtkWidget *btn_menu, *pop_menu, *btn_item_menu[5], *btn_sombre, *btn_lang[NB_LANGUES];
static Page page_courante = PAGE_ACCUEIL;
static int  mode_sombre = 0;
static int  maj_langue_en_cours = 0;

/* ----- accueil ----- */
static GtkWidget *lbl_hero_titre, *lbl_hero_sous;
static GtkWidget *lbl_carte_nom[4], *lbl_carte_desc[4], *lbl_badge[4];

/* ----- page Tableau : donnees ----- */
static double    *donnees = NULL;        /* le tableau genere */
static double    *triees = NULL;         /* copie triee (NULL tant qu'on n'a pas trie) */
static int        nb_donnees = 0;
static TypeValeur type_donnees = TYPE_INT;
static int        index_depart = 0;      /* premiere valeur affichee dans l'apercu */
static int        generation = 0;        /* change a chaque nouveau tableau (pour le thread de tri) */

typedef struct { int type, ordre, reps, ok; } InfoMesure;   /* colonnes en plus de Resultat */
static Resultat resultats[MAX_RES];      /* mesures de la comparaison */
static InfoMesure infos[MAX_RES];
static int      nb_resultats = 0;
static int      calcul_en_cours = 0;
static int      tri_en_cours = 0;
static int      erreur_tri = 0;
static int      etape_tab = 0;

/* ----- page Tableau : widgets ----- */
static GtkWidget *lbl_etapes_t, *btn_etape_tab[NB_ETAPES_T], *btn_reinit;
static GtkWidget *lbl_statut, *lbl_etape_titre_t, *lbl_etape_hint_t, *stack_tab;
/* etape 1 */
static GtkWidget *lbl_type, *lbl_nombre, *lbl_ordre, *combo_type, *combo_nombre, *combo_ordre;
static GtkWidget *btn_generer, *lbl_manuel, *entry_manuel, *btn_manuel;
/* etape 2 : on COCHE les methodes de tri */
static GtkWidget *check_tout, *check_tri_sort[NB_TRIS], *btn_trier_tab, *lbl_temps_tri;
static int        maj_tout_en_cours = 0;
static int        nb_tri_faits = 0;                 /* methodes utilisees au dernier tri */
static int        algos_tri[NB_TRIS];
static double     temps_tri[NB_TRIS];
/* etape 3 */
static GtkWidget *check_tris[NB_TRIS], *lbl_rep, *combo_rep, *btn_lancer, *progression;
/* etape 4 */
static GtkWidget *lbl_echelle, *combo_echelle, *btn_csv, *btn_csv2, *btn_img;
/* apercu du tableau (toujours visible) */
static GtkWidget *lbl_v_tableau, *lbl_info_trie, *entry_index, *btn_afficher;
static GtkWidget *btn_prec, *btn_suiv, *lbl_plage;
/* deux tableaux cote a cote : celui qu'on a genere, et celui qui est trie */
static GtkWidget *lbl_t_gen, *lbl_t_tri, *vue_gen, *vue_tri;
static GtkWidget *boite_tri;      /* le tableau trie (cache a l'etape Donnees) */
static GtkListStore *store_gen, *store_tri;
static GtkTreeViewColumn *col_gen_i, *col_gen_v, *col_tri_i, *col_tri_v;
/* resultats (toujours visibles) */
/* A droite : une pile avec 3 cartes (tableau de comparaison / courbes / aide).
   apercu_carte et zone_droite se cachent selon l'etape (voir aller_etape_tab). */
static GtkWidget *apercu_carte, *zone_droite;
static GtkWidget *lbl_v_mesures, *lbl_v_courbes, *lbl_v_aide;
static GtkWidget *zone_dessin = NULL, *vue_resultats, *lbl_aide;
static GtkListStore *store_resultats;
#define NB_COL_MESURES 7
static GtkTreeViewColumn *col_mesure[NB_COL_MESURES];   /* algo, type, ordre, n, repetitions, temps, trie */

/* ----- page Listes ----- */
static Liste *liste = NULL;              /* la liste manipulee */
static int    surligne = -1;             /* position mise en orange dans le dessin */
static int    etape_lis = 0;

static GtkWidget *l_lbl_etapes, *l_btn_etape[NB_ETAPES_L], *l_btn_vider;
static GtkWidget *l_lbl_statut, *l_lbl_etape_titre, *l_lbl_etape_hint, *l_stack;
/* etape 1 : creer */
static GtkWidget *l_lbl_valeurs, *l_entry_valeurs, *l_btn_creer, *l_lbl_nb, *l_spin_nb, *l_btn_alea;
/* etape 2 : inserer */
static GtkWidget *l_lbl_ins_val, *l_entry_ins_val, *l_lbl_ins_pos, *l_entry_ins_pos;
static GtkWidget *l_btn_ins_debut, *l_btn_ins_fin, *l_btn_ins_pos;
/* etape 3 : supprimer */
static GtkWidget *l_lbl_sup_val, *l_entry_sup_val, *l_lbl_sup_pos, *l_entry_sup_pos;
static GtkWidget *l_btn_sup_val, *l_btn_sup_pos;
/* etape 4 : rechercher */
static GtkWidget *l_lbl_rech, *l_entry_rech, *l_btn_chercher;
/* etape 5 : parcourir */
static GtkWidget *l_btn_av, *l_btn_ar;
/* etape 6 : trier */
static GtkWidget *l_lbl_methode, *l_combo_methode, *l_lbl_ordre, *l_combo_ordre, *l_btn_trier;
/* visualisation (toujours visible) */
static GtkWidget *l_lbl_visu, *l_lbl_type, *l_combo_type, *l_zone;
static GtkWidget *l_lbl_taille, *l_lbl_cout, *l_lbl_parcours;

/* ----- page Arbres (ABR, AVL, rouge-noir, binaire, n-aire, B+) ----- */
static Arbre *abr = NULL;                       /* l'arbre manipule */
static int    a_chemin[ARBRE_MAX_NOEUDS];       /* chemin surligne (recherche, insertion...) */
static int    a_nchemin = 0;                    /* 0 = aucun chemin */
static int    a_trouve = 0;                     /* 1 = la cle du chemin existe (vert), 0 = absente (orange) */
static int    a_visite[ARBRE_MAX_NOEUDS];       /* cles dans l'ordre du dernier parcours */
static int    a_nvisite = 0;                    /* 0 = pas de parcours affiche */
static int    a_type_parcours = 0;              /* TypeParcours du dernier parcours */
static int    a_tri_ordre = 0;                  /* 0 = on affiche un parcours, 1 = tri croissant, 2 = tri decroissant */
static int    etape_arb = 0;

static GtkWidget *a_lbl_etapes, *a_btn_etape[NB_ETAPES_A], *a_btn_vider;
static GtkWidget *a_lbl_statut, *a_lbl_etape_titre, *a_lbl_etape_hint, *a_stack;
static GtkWidget *a_lbl_cles, *a_entry_cles, *a_btn_construire, *a_lbl_nb, *a_spin_nb, *a_btn_alea;
static GtkWidget *a_lbl_ins, *a_entry_ins, *a_btn_inserer;
static GtkWidget *a_lbl_par, *a_entry_par;      /* parent (arbre n-aire seulement) */
static GtkWidget *a_lbl_donnee, *a_combo_donnee;  /* type des cles : entier, reel, caractere, chaine */
static GtkWidget *a_lbl_n, *a_spin_n;           /* N = nombre max d'enfants (arbre n-aire seulement) */
static const char *const EXEMPLES_A[NB_DONNEES] = { "50 30 70 20 40 60 80", "5.5 3.2 7.8 1.5 4.1", "M F T B H P W", "pomme banane cerise kiwi" };
static GtkWidget *a_lbl_sup, *a_entry_sup, *a_btn_supprimer;
static GtkWidget *a_lbl_rech, *a_entry_rech, *a_btn_chercher;
static GtkWidget *a_lbl_mod, *a_entry_mod, *a_lbl_mod2, *a_entry_mod2, *a_btn_modifier;   /* etape Modifier */
static GtkWidget *a_lbl_transf, *a_btn_transf;                                           /* etape Transformer */
static GtkWidget *a_btn_parc[4];                /* prefixe, infixe, postfixe, largeur */
static GtkWidget *a_lbl_ordre, *a_combo_ordre, *a_btn_trier;   /* etape Trier : ordre croissant / decroissant */
static GtkWidget *a_lbl_visu, *a_zone;
static GtkWidget *a_lbl_stats, *a_lbl_cout, *a_lbl_parcours, *a_lbl_tri;
static GtkWidget *a_zone_orig, *a_boite_orig, *a_lbl_orig, *a_lbl_bin;   /* arbre n-aire d'origine, affiche a cote du binaire */
static int a_orig_visible = 0, a_orig_taille = 0;
static GtkWidget *a_lbl_type, *a_combo_type, *a_lbl_note;

static void appliquer_langue(void);
static void maj_entete(void);

/* ================= 2. PETITES AIDES ================= */
static void ajouter_classe(GtkWidget *w, const char *classe)
{
    gtk_style_context_add_class(gtk_widget_get_style_context(w), classe);
}

static void retirer_classe(GtkWidget *w, const char *classe)
{
    gtk_style_context_remove_class(gtk_widget_get_style_context(w), classe);
}

static GtkWidget *nouveau_label(const char *classe)
{
    GtkWidget *l = gtk_label_new("");
    gtk_widget_set_halign(l, GTK_ALIGN_START);
    if (classe) ajouter_classe(l, classe);
    return l;
}

static GtkWidget *nouveau_bouton(const char *classe)
{
    GtkWidget *b = gtk_button_new();
    ajouter_classe(b, classe);
    return b;
}

static GtkWidget *nouvelle_carte(void)
{
    GtkWidget *c = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    ajouter_classe(c, "carte");
    return c;
}

static GtkWidget *nouvelle_grille(void)
{
    GtkWidget *g = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(g), 12);
    gtk_grid_set_row_spacing(GTK_GRID(g), 6);
    return g;
}

/* Remplit un combo avec n textes consecutifs a partir de premier_id */
static void remplir_combo(GtkWidget *combo, int premier_id, int n)
{
    int i, actif = gtk_combo_box_get_active(GTK_COMBO_BOX(combo));
    if (actif < 0) actif = 0;
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(combo));
    for (i = 0; i < n; i++)
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo), TXT(premier_id + i));
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo), actif);
}

/* Un bouton du menu d'etapes : "1 · Donnees" */
static void texte_etape(GtkWidget *bouton, int numero, int id_texte)
{
    char *t = g_strdup_printf("%d  \xC2\xB7  %s", numero, TXT(id_texte));
    gtk_button_set_label(GTK_BUTTON(bouton), t);
    g_free(t);
}

static void statut(const char *message)
{
    gtk_label_set_text(GTK_LABEL(lbl_statut), message);
}

static void statut_format(const char *format, int a)
{
    char *m = g_strdup_printf(format, a);
    statut(m);
    g_free(m);
}

static int echelle_log(void)
{
    return gtk_combo_box_get_active(GTK_COMBO_BOX(combo_echelle)) == 1;
}

/* ================= 3. ACCUEIL ================= */

/* petit rectangle arrondi (pour les icones) */
static void rect_rond(cairo_t *cr, double x, double y, double w, double h, double r)
{
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -M_PI / 2, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, M_PI / 2);
    cairo_arc(cr, x + r, y + h - r, r, M_PI / 2, M_PI);
    cairo_arc(cr, x + r, y + r, r, M_PI, 3 * M_PI / 2);
    cairo_close_path(cr);
}

static void noeud(cairo_t *cr, double x, double y, int orange)
{
    cairo_arc(cr, x, y, 8, 0, 2 * M_PI);
    if (orange) cairo_set_source_rgb(cr, 0.14, 0.54, 0.48);
    else        cairo_set_source_rgb(cr, 1.00, 1.00, 1.00);
    cairo_fill_preserve(cr);
    if (mode_sombre) cairo_set_source_rgb(cr, 0.65, 0.89, 0.83);
    else             cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
    cairo_stroke(cr);
}

static void trait(cairo_t *cr, double x1, double y1, double x2, double y2)
{
    cairo_move_to(cr, x1, y1);
    cairo_line_to(cr, x2, y2);
    cairo_stroke(cr);
}

/* Dessine l'icone d'une carte : 0 tableau, 1 liste, 2 arbre, 3 graphe */
static gboolean on_draw_icone(GtkWidget *w, cairo_t *cr, gpointer d)
{
    int k = GPOINTER_TO_INT(d), i;
    double ox = 0, oy = 0;

    /* l'icone est dessinee dans un carre de 120 x 64, puis agrandie et centree */
    cairo_translate(cr, gtk_widget_get_allocated_width(w) / 2.0,
                    gtk_widget_get_allocated_height(w) / 2.0);
    cairo_scale(cr, 1.6, 1.6);
    cairo_translate(cr, -60, -32);

    cairo_set_line_width(cr, 2.2);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    if (mode_sombre) cairo_set_source_rgb(cr, 0.65, 0.89, 0.83);
    else             cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);

    if (k == 0) {                                   /* 3 cases collees */
        for (i = 0; i < 3; i++) {
            rect_rond(cr, ox + 4 + i * 38, oy + 14, 38, 36, 5);
            if (i == 1) {
                cairo_set_source_rgb(cr, 0.79, 0.92, 0.89);
                cairo_fill_preserve(cr);
            }
            if (mode_sombre) cairo_set_source_rgb(cr, 0.65, 0.89, 0.83);
            else             cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
            cairo_stroke(cr);
        }
    } else if (k == 1) {                            /* cases + fleches */
        for (i = 0; i < 3; i++) {
            rect_rond(cr, ox + i * 44, oy + 18, 28, 28, 5);
            if (i == 0) {
                cairo_set_source_rgb(cr, 0.79, 0.92, 0.89);
                cairo_fill_preserve(cr);
            }
            if (mode_sombre) cairo_set_source_rgb(cr, 0.65, 0.89, 0.83);
            else             cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
            cairo_stroke(cr);
            if (i < 2) {
                trait(cr, ox + i * 44 + 30, oy + 32, ox + i * 44 + 42, oy + 32);
                trait(cr, ox + i * 44 + 37, oy + 27, ox + i * 44 + 42, oy + 32);
                trait(cr, ox + i * 44 + 37, oy + 37, ox + i * 44 + 42, oy + 32);
            }
        }
    } else if (k == 2) {                            /* arbre */
        trait(cr, ox + 60, oy + 10, ox + 30, oy + 34);
        trait(cr, ox + 60, oy + 10, ox + 90, oy + 34);
        trait(cr, ox + 30, oy + 34, ox + 15, oy + 56);
        trait(cr, ox + 30, oy + 34, ox + 45, oy + 56);
        trait(cr, ox + 90, oy + 34, ox + 105, oy + 56);
        noeud(cr, ox + 60, oy + 10, 1);
        noeud(cr, ox + 30, oy + 34, 0);
        noeud(cr, ox + 90, oy + 34, 0);
        noeud(cr, ox + 15, oy + 56, 0);
        noeud(cr, ox + 45, oy + 56, 0);
        noeud(cr, ox + 105, oy + 56, 0);
    } else {                                        /* graphe */
        trait(cr, ox + 20, oy + 16, ox + 100, oy + 16);
        trait(cr, ox + 20, oy + 16, ox + 60, oy + 56);
        trait(cr, ox + 100, oy + 16, ox + 60, oy + 56);
        trait(cr, ox + 20, oy + 16, ox + 12, oy + 56);
        noeud(cr, ox + 20, oy + 16, 0);
        noeud(cr, ox + 100, oy + 16, 0);
        noeud(cr, ox + 60, oy + 56, 1);
        noeud(cr, ox + 12, oy + 56, 0);
    }
    return FALSE;
}

static void aller_page(Page p)
{
    static const char *noms[] = {"accueil", "tableau", "listes", "arbre", "graphe"};

    page_courante = p;
    gtk_stack_set_visible_child_name(GTK_STACK(pages), noms[p]);
    maj_entete();
}

static void on_carte(GtkWidget *b, gpointer d)
{
    aller_page((Page)(GPOINTER_TO_INT(d) + 1));
}

static GtkWidget *creer_carte_accueil(int k)
{
    GtkWidget *b = gtk_button_new();
    GtkWidget *v = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget *ico = gtk_drawing_area_new();

    ajouter_classe(b, "carte-accueil");
    gtk_widget_set_size_request(ico, 220, 120);
    g_signal_connect(ico, "draw", G_CALLBACK(on_draw_icone), GINT_TO_POINTER(k));

    lbl_carte_nom[k] = nouveau_label("carte-nom");
    lbl_carte_desc[k] = nouveau_label("carte-desc");
    gtk_widget_set_halign(lbl_carte_nom[k], GTK_ALIGN_CENTER);
    gtk_widget_set_halign(lbl_carte_desc[k], GTK_ALIGN_CENTER);
    gtk_label_set_justify(GTK_LABEL(lbl_carte_desc[k]), GTK_JUSTIFY_CENTER);
    gtk_label_set_line_wrap(GTK_LABEL(lbl_carte_desc[k]), TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(lbl_carte_desc[k]), 24);

    AJOUTER(v, ico);
    AJOUTER(v, lbl_carte_nom[k]);
    AJOUTER(v, lbl_carte_desc[k]);

    lbl_badge[k] = NULL;                            /* plus de badge "Bientot" : les 4 modules existent */
    gtk_container_add(GTK_CONTAINER(b), v);
    g_signal_connect(b, "clicked", G_CALLBACK(on_carte), GINT_TO_POINTER(k));
    return b;
}

static GtkWidget *creer_accueil(void)
{
    int k;
    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    GtkWidget *cartes = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 18);

    gtk_widget_set_valign(page, GTK_ALIGN_CENTER);
    gtk_widget_set_halign(page, GTK_ALIGN_CENTER);

    lbl_hero_titre = nouveau_label("hero-titre");
    lbl_hero_sous = nouveau_label("hero-sous");
    gtk_widget_set_halign(lbl_hero_titre, GTK_ALIGN_CENTER);
    gtk_widget_set_halign(lbl_hero_sous, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_bottom(lbl_hero_sous, 22);

    gtk_box_set_homogeneous(GTK_BOX(cartes), TRUE);
    for (k = 0; k < 4; k++) REMPLIR(cartes, creer_carte_accueil(k));

    AJOUTER(page, lbl_hero_titre);
    AJOUTER(page, lbl_hero_sous);
    AJOUTER(page, cartes);
    return page;
}

/* ================= 4. PAGE TABLEAU ================= */

/* ----- apercu : tableau initial | tableau trie ----- */
static void texte_valeur(double v, char *buf, size_t taille)
{
    if (type_donnees == TYPE_CHAR)     snprintf(buf, taille, "%c  (%d)", (int)v, (int)v);
    else if (type_donnees == TYPE_INT) snprintf(buf, taille, "%d", (int)v);
    else                               snprintf(buf, taille, "%g", v);
}

static void afficher_valeurs(void)
{
    int i, fin;
    char buf[40], *txt;
    GtkTreeIter it;

    gtk_list_store_clear(store_gen);
    gtk_list_store_clear(store_tri);
    gtk_widget_set_sensitive(btn_prec, donnees != NULL);
    gtk_widget_set_sensitive(btn_suiv, donnees != NULL);
    if (donnees == NULL) {
        gtk_label_set_text(GTK_LABEL(lbl_plage), "");
        return;
    }

    fin = index_depart + LIGNES_PAGE;
    if (fin > nb_donnees) fin = nb_donnees;
    for (i = index_depart; i < fin; i++) {
        texte_valeur(donnees[i], buf, sizeof buf);
        gtk_list_store_append(store_gen, &it);
        gtk_list_store_set(store_gen, &it, 0, i, 1, buf, -1);
        if (triees != NULL) {                           /* le tableau trie, juste a cote */
            texte_valeur(triees[i], buf, sizeof buf);
            gtk_list_store_append(store_tri, &it);
            gtk_list_store_set(store_tri, &it, 0, i, 1, buf, -1);
        }
    }

    txt = g_strdup_printf(TXT(T_PLAGE), index_depart, fin - 1, nb_donnees);
    gtk_label_set_text(GTK_LABEL(lbl_plage), txt);
    g_free(txt);
}

static void maj_info_trie(void)
{
    int k, meilleur = 0;
    char *t, *morceau, *tout = NULL;

    if (triees == NULL || nb_tri_faits == 0) {
        gtk_label_set_text(GTK_LABEL(lbl_info_trie), donnees != NULL ? TXT(T_PAS_TRIE) : "");
        gtk_label_set_text(GTK_LABEL(lbl_temps_tri), "");
        return;
    }
    for (k = 1; k < nb_tri_faits; k++)
        if (temps_tri[k] < temps_tri[meilleur]) meilleur = k;

    t = g_strdup_printf(TXT(T_INFO_TRIE), TXT(T_SELECTION + algos_tri[meilleur]), temps_tri[meilleur]);
    gtk_label_set_text(GTK_LABEL(lbl_info_trie), t);
    g_free(t);

    /* tous les temps : "Selection : 0.0021 s   Rapide : 0.0003 s ..." */
    for (k = 0; k < nb_tri_faits; k++) {
        morceau = g_strdup_printf("%s : %.6f s", TXT(T_SELECTION + algos_tri[k]), temps_tri[k]);
        if (tout == NULL) {
            tout = morceau;
        } else {
            char *suite = g_strdup_printf("%s      %s", tout, morceau);
            g_free(tout);
            g_free(morceau);
            tout = suite;
        }
    }
    gtk_label_set_text(GTK_LABEL(lbl_temps_tri), tout);
    g_free(tout);
}

static void maj_champ_index(void)
{
    char buf[16];
    snprintf(buf, sizeof buf, "%d", index_depart);
    gtk_entry_set_text(GTK_ENTRY(entry_index), buf);
}

/* ----- menu d'etapes : on ne peut aller a une etape que si la precedente est faite ----- */
static void maj_etapes_tab(void)
{
    int occupe = calcul_en_cours || tri_en_cours;

    gtk_widget_set_sensitive(btn_reinit, (donnees != NULL || nb_resultats > 0) && !occupe);
    gtk_widget_set_sensitive(btn_trier_tab, donnees != NULL && !tri_en_cours);
    gtk_widget_set_sensitive(btn_lancer, !calcul_en_cours);
}

static void aller_etape_tab(int e)
{
    char nom[8];
    int i;

    etape_tab = e;
    snprintf(nom, sizeof nom, "e%d", e);
    gtk_stack_set_visible_child_name(GTK_STACK(stack_tab), nom);
    for (i = 0; i < NB_ETAPES_T; i++) {
        if (i == e) ajouter_classe(btn_etape_tab[i], "actif");
        else        retirer_classe(btn_etape_tab[i], "actif");
    }
    gtk_label_set_text(GTK_LABEL(lbl_etape_titre_t), TXT(T_S_DONNEES + e));
    gtk_label_set_text(GTK_LABEL(lbl_etape_hint_t), TXT(T_H_T0 + e));
    /* Ce qui s'affiche selon l'etape :
         Donnees        : seulement le tableau genere
         Trier          : tableau genere + tableau trie
         Comparer       : seulement le tableau de comparaison (+ export CSV)
         Courbes        : tableau genere + tableau trie + courbes
         Aide           : le texte d'aide */
    gtk_widget_set_visible(apercu_carte, e == 0 || e == 1 || e == 3);
    gtk_widget_set_visible(zone_droite, e >= 2);
    gtk_widget_set_visible(boite_tri, e != 0);       /* Donnees : seulement le tableau genere */
    if (e == 2)      gtk_stack_set_visible_child_name(GTK_STACK(zone_droite), "mesures");
    else if (e == 3) gtk_stack_set_visible_child_name(GTK_STACK(zone_droite), "courbes");
    else if (e == 4) gtk_stack_set_visible_child_name(GTK_STACK(zone_droite), "aide");
}

static void on_etape_tab(GtkWidget *b, gpointer d)
{
    aller_etape_tab(GPOINTER_TO_INT(d));
}

/* Nouveau tableau (genere ou saisi) : on repart de zero pour le tri */
static void nouveau_tableau(double *t, int n, TypeValeur type, int msg_id)
{
    free(donnees);
    free(triees);
    triees = NULL;
    nb_tri_faits = 0;
    donnees = t;
    nb_donnees = (t != NULL) ? n : 0;
    type_donnees = type;
    index_depart = 0;
    generation++;
    maj_champ_index();
    afficher_valeurs();
    maj_info_trie();
    maj_etapes_tab();
    statut_format(TXT(msg_id), nb_donnees);
}

static void on_generer(GtkWidget *b, gpointer d)
{
    int n = TAILLES[gtk_combo_box_get_active(GTK_COMBO_BOX(combo_nombre))];
    TypeValeur type = gtk_combo_box_get_active(GTK_COMBO_BOX(combo_type));
    OrdreInitial ordre = gtk_combo_box_get_active(GTK_COMBO_BOX(combo_ordre));

    nouveau_tableau(tableau_generer(n, type, ordre), n, type, T_MSG_GENERE);
}

static void on_manuel(GtkWidget *b, gpointer d)
{
    double *tab = NULL;
    int n = 0;
    int code = tableau_lire_texte(gtk_entry_get_text(GTK_ENTRY(entry_manuel)), &tab, &n);

    if (code == 1) { statut(TXT(T_ERR_SAISIE)); return; }
    if (code == 2) { statut(TXT(T_ERR_NB)); return; }
    nouveau_tableau(tab, n, TYPE_DOUBLE, T_MSG_MANUEL);
}

/* ----- remise a zero ----- */
static void on_reinit(GtkWidget *b, gpointer d)
{
    if (calcul_en_cours || tri_en_cours) return;

    free(donnees);
    free(triees);
    donnees = triees = NULL;
    nb_donnees = 0;
    nb_tri_faits = 0;
    index_depart = 0;
    generation++;
    nb_resultats = 0;
    erreur_tri = 0;
    gtk_list_store_clear(store_resultats);
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(progression), 0);
    gtk_widget_queue_draw(zone_dessin);
    maj_champ_index();
    afficher_valeurs();
    maj_info_trie();
    maj_etapes_tab();
    aller_etape_tab(0);
    statut(TXT(T_MSG_AUCUN));
}

/* ----- apercu : boutons ----- */
static void on_afficher(GtkWidget *b, gpointer d)
{
    const char *texte = gtk_entry_get_text(GTK_ENTRY(entry_index));
    char *fin;
    long v;

    if (donnees == NULL) { statut(TXT(T_ERR_PAS_DONNEES)); return; }
    v = strtol(texte, &fin, 10);
    if (fin == texte || *fin != '\0' || v < 0 || v >= nb_donnees) {
        statut(TXT(T_ERR_INDEX));
        return;
    }
    index_depart = (int)v;
    afficher_valeurs();
}

static void on_precedentes(GtkWidget *b, gpointer d)
{
    if (donnees == NULL) return;
    index_depart -= LIGNES_PAGE;
    if (index_depart < 0) index_depart = 0;
    maj_champ_index();
    afficher_valeurs();
}

static void on_suivantes(GtkWidget *b, gpointer d)
{
    if (donnees == NULL) return;
    if (index_depart + LIGNES_PAGE < nb_donnees) index_depart += LIGNES_PAGE;
    maj_champ_index();
    afficher_valeurs();
}

/* ----- etape 2 : trier le tableau avec une ou plusieurs methodes (cochees) -----
   Le tri tourne dans un thread, pour ne pas bloquer la fenetre. */
typedef struct {
    int algos[NB_TRIS];
    double temps[NB_TRIS];
    int nb, n, gen, ok;
    double *base;      /* copie du tableau de depart */
    double *copie;     /* resultat trie (celui qu'on affichera) */
} JobTri;

static gboolean fin_tri(gpointer p)
{
    JobTri *j = p;
    int k;

    tri_en_cours = 0;
    if (j->gen == generation && donnees != NULL && j->copie != NULL) {
        char *m;
        int meilleur = 0;

        free(triees);
        triees = j->copie;
        j->copie = NULL;
        nb_tri_faits = j->nb;
        for (k = 0; k < j->nb; k++) {
            algos_tri[k] = j->algos[k];
            temps_tri[k] = j->temps[k];
            if (j->temps[k] < j->temps[meilleur]) meilleur = k;
        }
        afficher_valeurs();
        maj_info_trie();
        if (j->ok) {
            m = g_strdup_printf(TXT(T_MSG_TRIE), j->nb,
                                TXT(T_SELECTION + j->algos[meilleur]), j->temps[meilleur]);
            statut(m);
            g_free(m);
        } else {
            statut(TXT(T_MSG_TRI_FAUX));
        }
    } else {
        statut(TXT(T_PRET));
    }
    free(j->copie);
    free(j->base);
    g_free(j);
    maj_etapes_tab();
    return G_SOURCE_REMOVE;
}

static gpointer travail_tri(gpointer p)
{
    JobTri *j = p;
    int k;

    for (k = 0; k < j->nb; k++) {
        double *w = tableau_copier(j->base, j->n);
        gint64 debut;

        if (w == NULL) { j->temps[k] = 0; continue; }
        debut = g_get_monotonic_time();
        tri_executer(j->algos[k], w, j->n);
        j->temps[k] = (g_get_monotonic_time() - debut) / 1000000.0;
        if (!tri_est_trie(w, j->n)) j->ok = 0;
        if (j->copie == NULL) j->copie = w;      /* on garde le premier resultat */
        else                  free(w);
    }
    g_idle_add(fin_tri, j);
    return NULL;
}

static void on_trier_tab(GtkWidget *b, gpointer d)
{
    JobTri *j;
    int i;

    if (donnees == NULL) { statut(TXT(T_ERR_PAS_DONNEES)); return; }
    if (tri_en_cours) return;

    j = g_new0(JobTri, 1);
    for (i = 0; i < NB_TRIS; i++)
        if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(check_tri_sort[i])))
            j->algos[j->nb++] = i;
    if (j->nb == 0) { g_free(j); statut(TXT(T_ERR_AUCUN_TRI)); return; }

    j->n = nb_donnees;
    j->gen = generation;
    j->ok = 1;
    j->base = tableau_copier(donnees, nb_donnees);
    if (j->base == NULL) { g_free(j); statut(TXT(T_L_ERR_MEMOIRE)); return; }

    tri_en_cours = 1;
    maj_etapes_tab();
    statut(TXT(T_MSG_EN_COURS));
    g_thread_unref(g_thread_new("tri", travail_tri, j));
}

/* case "Toutes les methodes" : coche ou decoche les six cases */
static void on_tout(GtkToggleButton *b, gpointer d)
{
    int i, v = gtk_toggle_button_get_active(b);

    if (maj_tout_en_cours) return;
    maj_tout_en_cours = 1;
    for (i = 0; i < NB_TRIS; i++)
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(check_tri_sort[i]), v);
    maj_tout_en_cours = 0;
}

/* si on decoche une methode, "Toutes" se decoche ; si tout est coche, "Toutes" se coche */
static void on_case_tri(GtkToggleButton *b, gpointer d)
{
    int i, tout = 1;

    if (maj_tout_en_cours) return;
    for (i = 0; i < NB_TRIS; i++)
        if (!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(check_tri_sort[i]))) tout = 0;
    maj_tout_en_cours = 1;
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(check_tout), tout);
    maj_tout_en_cours = 0;
}

/* ----- etape 3 : comparer les algorithmes (thread) -----
   Le thread ne touche jamais aux widgets : il envoie ses resultats
   a la fenetre avec g_idle_add. */
typedef struct {
    int tris[NB_TRIS];
    int nb_tris;
    int repetitions;
    int taille_max;
    TypeValeur type;
    OrdreInitial ordre;
} Config;

typedef struct {
    Resultat res;
    int ok;
    int type, ordre, reps;
    int fait, total;
} Avancement;

static gboolean maj_avancement(gpointer p)
{
    Avancement *a = p;
    GtkTreeIter it;

    if (nb_resultats < MAX_RES) {
        infos[nb_resultats].type = a->type;
        infos[nb_resultats].ordre = a->ordre;
        infos[nb_resultats].reps = a->reps;
        infos[nb_resultats].ok = a->ok;
        resultats[nb_resultats++] = a->res;
        gtk_list_store_append(store_resultats, &it);
        gtk_list_store_set(store_resultats, &it, 0, a->res.algo, 1, a->type, 2, a->ordre,
                           3, a->res.taille, 4, a->reps, 5, a->res.temps, 6, a->ok, -1);
    }
    if (!a->ok) erreur_tri = 1;
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(progression),
                                  (double)a->fait / a->total);
    gtk_widget_queue_draw(zone_dessin);
    maj_etapes_tab();
    g_free(a);
    return G_SOURCE_REMOVE;
}

static gboolean fin_calcul(gpointer p)
{
    calcul_en_cours = 0;
    maj_etapes_tab();
    if (erreur_tri) statut(TXT(T_MSG_TRI_FAUX));
    else            statut_format(TXT(T_MSG_TERMINE), nb_resultats);
    return G_SOURCE_REMOVE;
}

static gpointer travail(gpointer arg)
{
    Config *c = arg;
    int s, k, fait = 0, nb_t = 0;

    for (s = 0; s < NB_TAILLES; s++)
        if (TAILLES[s] <= c->taille_max) nb_t++;

    for (s = 0; s < NB_TAILLES && TAILLES[s] <= c->taille_max; s++) {
        double *t = tableau_generer(TAILLES[s], c->type, c->ordre);
        if (t == NULL) break;
        for (k = 0; k < c->nb_tris; k++) {
            Avancement *a = g_new0(Avancement, 1);
            a->type = c->type;
            a->ordre = c->ordre;
            a->reps = c->repetitions;
            a->res.algo = c->tris[k];
            a->res.taille = TAILLES[s];
            a->res.temps = mesure_temps(c->tris[k], t, TAILLES[s], c->repetitions, &a->ok);
            a->fait = ++fait;
            a->total = nb_t * c->nb_tris;
            g_idle_add(maj_avancement, a);
        }
        free(t);
    }
    g_idle_add(fin_calcul, NULL);
    g_free(c);
    return NULL;
}

static void on_lancer(GtkWidget *b, gpointer d)
{
    int i;
    Config *c;

    if (calcul_en_cours) return;

    c = g_new0(Config, 1);
    for (i = 0; i < NB_TRIS; i++)
        if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(check_tris[i])))
            c->tris[c->nb_tris++] = i;
    if (c->nb_tris == 0) {
        g_free(c);
        statut(TXT(T_ERR_AUCUN_TRI));
        return;
    }
    c->repetitions = REPS[gtk_combo_box_get_active(GTK_COMBO_BOX(combo_rep))];
    c->taille_max = TAILLES[gtk_combo_box_get_active(GTK_COMBO_BOX(combo_nombre))];
    c->type = gtk_combo_box_get_active(GTK_COMBO_BOX(combo_type));
    c->ordre = gtk_combo_box_get_active(GTK_COMBO_BOX(combo_ordre));

    /* on efface les anciennes mesures (le tableau a gauche reste affiche) */
    nb_resultats = 0;
    erreur_tri = 0;
    gtk_list_store_clear(store_resultats);
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(progression), 0);
    gtk_widget_queue_draw(zone_dessin);

    calcul_en_cours = 1;
    maj_etapes_tab();
    statut(TXT(T_MSG_EN_COURS));
    g_thread_unref(g_thread_new("comparaison", travail, c));
}

/* ----- etape 4 : courbes et exports ----- */
static void preparer_noms(const char *noms[NB_TRIS])
{
    int i;
    for (i = 0; i < NB_TRIS; i++) noms[i] = TXT(T_SELECTION + i);
}

static gboolean on_draw(GtkWidget *w, cairo_t *cr, gpointer d)
{
    const char *noms[NB_TRIS];
    preparer_noms(noms);
    graphique_dessiner(cr, gtk_widget_get_allocated_width(w),
                       gtk_widget_get_allocated_height(w),
                       resultats, nb_resultats, echelle_log(),
                       TXT(T_TITRE_GRAPH), TXT(T_AXE_X), TXT(T_AXE_Y), noms);
    return FALSE;
}

static void on_echelle(GtkWidget *w, gpointer d)
{
    if (zone_dessin != NULL) gtk_widget_queue_draw(zone_dessin);
}

/* Boite "Enregistrer sous" : renvoie le chemin choisi (a liberer avec g_free) */
static char *demander_fichier(const char *nom_defaut)
{
    char *chemin = NULL;
    GtkWidget *dialogue = gtk_file_chooser_dialog_new(
        TXT(T_BTN_ENREGISTRER), GTK_WINDOW(fenetre), GTK_FILE_CHOOSER_ACTION_SAVE,
        TXT(T_BTN_ANNULER), GTK_RESPONSE_CANCEL,
        TXT(T_BTN_ENREGISTRER), GTK_RESPONSE_ACCEPT, NULL);

    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dialogue), TRUE);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dialogue), nom_defaut);
    if (gtk_dialog_run(GTK_DIALOG(dialogue)) == GTK_RESPONSE_ACCEPT)
        chemin = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialogue));
    gtk_widget_destroy(dialogue);
    return chemin;
}

static const char *nom_type(int t)
{
    static const char *noms[] = {"int", "float", "char", "double"};
    return noms[(t >= 0 && t < 4) ? t : 0];
}

/* Ecrit le tableau de comparaison en CSV, avec les memes colonnes que a l'ecran.
   Separateur ";" et virgule decimale : le fichier s'ouvre directement dans Excel en francais.
   Le BOM au debut permet d'afficher correctement les accents (et l'arabe). */
static int exporter_csv(const char *fichier)
{
    int i;
    char temps[40], *c;
    FILE *f = g_fopen(fichier, "wb");

    if (f == NULL) return 0;
    fputs("\xEF\xBB\xBF", f);
    fprintf(f, "%s;%s;%s;%s;%s;%s;%s\n", TXT(T_COL_ALGO), TXT(T_COL_TYPE), TXT(T_COL_ORDRE),
            TXT(T_COL_N), TXT(T_COL_REPS), TXT(T_COL_TEMPS), TXT(T_COL_TRIE));
    for (i = 0; i < nb_resultats; i++) {
        snprintf(temps, sizeof temps, "%.9f", resultats[i].temps);
        for (c = temps; *c; c++) if (*c == '.') *c = ',';
        fprintf(f, "%s;%s;%s;%d;%d;%s;%s\n", TXT(T_SELECTION + resultats[i].algo),
                nom_type(infos[i].type), TXT(T_ORD_ALEA + infos[i].ordre),
                resultats[i].taille, infos[i].reps, temps, TXT(infos[i].ok ? T_OUI : T_NON));
    }
    fclose(f);
    return 1;
}

static void on_csv(GtkWidget *b, gpointer d)
{
    char *chemin;
    if (nb_resultats == 0) { statut(TXT(T_ERR_AUCUNE_MESURE)); return; }
    chemin = demander_fichier("comparaison.csv");
    if (chemin == NULL) return;
    statut(exporter_csv(chemin) ? TXT(T_MSG_EXPORT_OK) : TXT(T_ERR_EXPORT));
    g_free(chemin);
}

static void on_img(GtkWidget *b, gpointer d)
{
    const char *noms[NB_TRIS];
    char *chemin;
    if (nb_resultats == 0) { statut(TXT(T_ERR_AUCUNE_MESURE)); return; }
    chemin = demander_fichier("courbes.png");
    if (chemin == NULL) return;
    preparer_noms(noms);
    statut(graphique_exporter_png(chemin, resultats, nb_resultats, echelle_log(),
                                  TXT(T_TITRE_GRAPH), TXT(T_AXE_X), TXT(T_AXE_Y), noms)
           ? TXT(T_MSG_EXPORT_OK) : TXT(T_ERR_EXPORT));
    g_free(chemin);
}

/* ----- tableau de comparaison : une fonction affiche les 7 colonnes -----
   colonnes du store : 0 algo, 1 type, 2 ordre, 3 n, 4 repetitions, 5 temps, 6 trie (0 ou 1) */
static void rendu_mesure(GtkTreeViewColumn *col, GtkCellRenderer *cell,
                         GtkTreeModel *m, GtkTreeIter *it, gpointer d)
{
    int c = GPOINTER_TO_INT(d), v = 0;
    char buf[40];

    if (c == 5) {
        double t;
        gtk_tree_model_get(m, it, 5, &t, -1);
        snprintf(buf, sizeof buf, "%.6f", t);
        g_object_set(cell, "text", buf, NULL);
        return;
    }
    gtk_tree_model_get(m, it, c, &v, -1);
    if (c == 0)      g_object_set(cell, "text", TXT(T_SELECTION + v), NULL);
    else if (c == 1) g_object_set(cell, "text", nom_type(v), NULL);
    else if (c == 2) g_object_set(cell, "text", TXT(T_ORD_ALEA + v), NULL);
    else if (c == 6) g_object_set(cell, "text", TXT(v ? T_OUI : T_NON), NULL);
    else {
        snprintf(buf, sizeof buf, "%d", v);
        g_object_set(cell, "text", buf, NULL);
    }
}

/* ----- construction des panneaux d'etapes ----- */
static GtkWidget *panneau_donnees(void)
{
    int i;
    char buf[16];
    GtkWidget *g = nouvelle_grille();

    lbl_type = nouveau_label(NULL);
    combo_type = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_type), "int");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_type), "float");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_type), "char");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_type), "double");
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo_type), 0);

    lbl_nombre = nouveau_label(NULL);
    combo_nombre = gtk_combo_box_text_new();
    for (i = 0; i < NB_TAILLES; i++) {
        snprintf(buf, sizeof buf, "%d", TAILLES[i]);
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_nombre), buf);
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo_nombre), 3);          /* 5000 */

    lbl_ordre = nouveau_label(NULL);
    combo_ordre = gtk_combo_box_text_new();                            /* rempli dans appliquer_langue */

    btn_generer = nouveau_bouton("principal");
    g_signal_connect(btn_generer, "clicked", G_CALLBACK(on_generer), NULL);

    lbl_manuel = nouveau_label(NULL);
    gtk_widget_set_margin_top(lbl_manuel, 6);
    entry_manuel = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry_manuel), "5 3 8 1 9 2 7 4 6 10");
    gtk_widget_set_hexpand(entry_manuel, TRUE);
    btn_manuel = nouveau_bouton("secondaire");
    g_signal_connect(btn_manuel, "clicked", G_CALLBACK(on_manuel), NULL);
    g_signal_connect(entry_manuel, "activate", G_CALLBACK(on_manuel), NULL);

    gtk_widget_set_hexpand(combo_type, TRUE);
    gtk_widget_set_hexpand(combo_nombre, TRUE);
    gtk_widget_set_hexpand(combo_ordre, TRUE);

    gtk_grid_attach(GTK_GRID(g), lbl_type,     0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), combo_type,   0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), lbl_nombre,   1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), combo_nombre, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), lbl_ordre,    2, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), combo_ordre,  2, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), btn_generer,  3, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), lbl_manuel,   0, 2, 4, 1);
    gtk_grid_attach(GTK_GRID(g), entry_manuel, 0, 3, 3, 1);
    gtk_grid_attach(GTK_GRID(g), btn_manuel,   3, 3, 1, 1);
    return g;
}

static GtkWidget *panneau_tri(void)
{
    int i;
    GtkWidget *g = nouvelle_grille();

    gtk_grid_set_column_spacing(GTK_GRID(g), 24);
    check_tout = gtk_check_button_new();
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(check_tout), TRUE);
    g_signal_connect(check_tout, "toggled", G_CALLBACK(on_tout), NULL);
    gtk_grid_attach(GTK_GRID(g), check_tout, 0, 0, 3, 1);

    for (i = 0; i < NB_TRIS; i++) {
        check_tri_sort[i] = gtk_check_button_new();
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(check_tri_sort[i]), TRUE);
        g_signal_connect(check_tri_sort[i], "toggled", G_CALLBACK(on_case_tri), NULL);
        gtk_grid_attach(GTK_GRID(g), check_tri_sort[i], i % 3, 1 + i / 3, 1, 1);
    }

    btn_trier_tab = nouveau_bouton("principal");
    gtk_widget_set_valign(btn_trier_tab, GTK_ALIGN_CENTER);
    gtk_widget_set_hexpand(btn_trier_tab, TRUE);
    gtk_widget_set_halign(btn_trier_tab, GTK_ALIGN_END);
    g_signal_connect(btn_trier_tab, "clicked", G_CALLBACK(on_trier_tab), NULL);
    gtk_grid_attach(GTK_GRID(g), btn_trier_tab, 3, 0, 1, 3);

    lbl_temps_tri = nouveau_label("statut");
    gtk_label_set_line_wrap(GTK_LABEL(lbl_temps_tri), TRUE);
    gtk_widget_set_margin_top(lbl_temps_tri, 4);
    gtk_grid_attach(GTK_GRID(g), lbl_temps_tri, 0, 3, 4, 1);
    return g;
}

static GtkWidget *panneau_comparer(void)
{
    int i;
    char buf[16];
    GtkWidget *g = nouvelle_grille();

    gtk_grid_set_column_spacing(GTK_GRID(g), 18);
    for (i = 0; i < NB_TRIS; i++) {
        check_tris[i] = gtk_check_button_new();
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(check_tris[i]), TRUE);
        gtk_grid_attach(GTK_GRID(g), check_tris[i], i % 3, i / 3, 1, 1);
    }

    lbl_rep = nouveau_label(NULL);
    combo_rep = gtk_combo_box_text_new();
    for (i = 0; i < NB_REPS; i++) {
        snprintf(buf, sizeof buf, "%d", REPS[i]);
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_rep), buf);
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo_rep), 1);             /* 3 repetitions */

    btn_lancer = nouveau_bouton("principal");
    g_signal_connect(btn_lancer, "clicked", G_CALLBACK(on_lancer), NULL);
    progression = gtk_progress_bar_new();
    gtk_widget_set_hexpand(progression, TRUE);

    btn_csv2 = nouveau_bouton("secondaire");               /* export CSV, aussi sous le tableau de comparaison */
    gtk_widget_set_hexpand(btn_csv2, TRUE);
    gtk_widget_set_halign(btn_csv2, GTK_ALIGN_END);
    g_signal_connect(btn_csv2, "clicked", G_CALLBACK(on_csv), NULL);

    gtk_grid_attach(GTK_GRID(g), lbl_rep,     3, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), combo_rep,   3, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), btn_lancer,  4, 0, 1, 2);
    gtk_grid_attach(GTK_GRID(g), btn_csv2,    5, 0, 1, 2);
    gtk_grid_attach(GTK_GRID(g), progression, 0, 2, 6, 1);
    return g;
}

static GtkWidget *panneau_courbes(void)
{
    GtkWidget *g = nouvelle_grille();

    lbl_echelle = nouveau_label(NULL);
    combo_echelle = gtk_combo_box_text_new();                          /* rempli dans appliquer_langue */
    btn_csv = nouveau_bouton("secondaire");
    btn_img = nouveau_bouton("secondaire");
    g_signal_connect(btn_csv, "clicked", G_CALLBACK(on_csv), NULL);
    g_signal_connect(btn_img, "clicked", G_CALLBACK(on_img), NULL);

    gtk_grid_attach(GTK_GRID(g), lbl_echelle,   0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), combo_echelle, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), btn_csv,       1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), btn_img,       2, 1, 1, 1);
    return g;
}

/* ----- apercu du tableau (carte de gauche) ----- */
/* Un tableau a deux colonnes (indice, valeur) avec son titre */
static GtkWidget *creer_table(GtkWidget **titre, GtkListStore **store, GtkWidget **vue,
                              GtkTreeViewColumn **col_i, GtkTreeViewColumn **col_v)
{
    GtkWidget *boite = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6), *sw;

    *titre = nouveau_label("nom-table");
    AJOUTER(boite, *titre);

    *store = gtk_list_store_new(2, G_TYPE_INT, G_TYPE_STRING);
    *vue = gtk_tree_view_new_with_model(GTK_TREE_MODEL(*store));
    *col_i = gtk_tree_view_column_new_with_attributes("", gtk_cell_renderer_text_new(),
                                                      "text", 0, NULL);
    *col_v = gtk_tree_view_column_new_with_attributes("", gtk_cell_renderer_text_new(),
                                                      "text", 1, NULL);
    gtk_tree_view_column_set_expand(*col_v, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(*vue), *col_i);
    gtk_tree_view_append_column(GTK_TREE_VIEW(*vue), *col_v);

    sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(sw), 240);
    gtk_container_add(GTK_CONTAINER(sw), *vue);
    REMPLIR(boite, sw);
    return boite;
}

static GtkWidget *creer_apercu(void)
{
    GtkWidget *carte = nouvelle_carte(), *ligne, *deux;

    gtk_widget_set_size_request(carte, 380, -1);
    lbl_v_tableau = nouveau_label("titre-section");
    lbl_info_trie = nouveau_label("statut");
    gtk_label_set_line_wrap(GTK_LABEL(lbl_info_trie), TRUE);
    AJOUTER(carte, lbl_v_tableau);
    AJOUTER(carte, lbl_info_trie);

    deux = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_box_set_homogeneous(GTK_BOX(deux), TRUE);
    REMPLIR(deux, creer_table(&lbl_t_gen, &store_gen, &vue_gen, &col_gen_i, &col_gen_v));
    boite_tri = creer_table(&lbl_t_tri, &store_tri, &vue_tri, &col_tri_i, &col_tri_v);
    REMPLIR(deux, boite_tri);
    REMPLIR(carte, deux);

    ligne = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    entry_index = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(entry_index), "0");
    gtk_entry_set_width_chars(GTK_ENTRY(entry_index), 6);
    btn_afficher = nouveau_bouton("discret");
    btn_prec = nouveau_bouton("discret");
    btn_suiv = nouveau_bouton("discret");
    g_signal_connect(btn_afficher, "clicked", G_CALLBACK(on_afficher), NULL);
    g_signal_connect(entry_index, "activate", G_CALLBACK(on_afficher), NULL);
    g_signal_connect(btn_prec, "clicked", G_CALLBACK(on_precedentes), NULL);
    g_signal_connect(btn_suiv, "clicked", G_CALLBACK(on_suivantes), NULL);
    REMPLIR(ligne, entry_index);
    AJOUTER(ligne, btn_afficher);
    AJOUTER(carte, ligne);

    ligne = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_set_homogeneous(GTK_BOX(ligne), TRUE);
    REMPLIR(ligne, btn_prec);
    REMPLIR(ligne, btn_suiv);
    AJOUTER(carte, ligne);

    lbl_plage = nouveau_label("statut");
    AJOUTER(carte, lbl_plage);
    return carte;
}

/* ----- zone de droite : une pile de 3 cartes (comparaison / courbes / aide) ----- */
static GtkWidget *creer_zone_droite(void)
{
    int i;
    GtkWidget *pile = gtk_stack_new(), *carte, *sw;

    gtk_stack_set_homogeneous(GTK_STACK(pile), FALSE);

    /* 1. le tableau de comparaison */
    carte = nouvelle_carte();
    lbl_v_mesures = nouveau_label("titre-section");
    AJOUTER(carte, lbl_v_mesures);
    store_resultats = gtk_list_store_new(NB_COL_MESURES, G_TYPE_INT, G_TYPE_INT, G_TYPE_INT,
                                         G_TYPE_INT, G_TYPE_INT, G_TYPE_DOUBLE, G_TYPE_INT);
    vue_resultats = gtk_tree_view_new_with_model(GTK_TREE_MODEL(store_resultats));
    for (i = 0; i < NB_COL_MESURES; i++) {
        GtkCellRenderer *r = gtk_cell_renderer_text_new();
        col_mesure[i] = gtk_tree_view_column_new();
        gtk_tree_view_column_pack_start(col_mesure[i], r, TRUE);
        gtk_tree_view_column_set_cell_data_func(col_mesure[i], r, rendu_mesure,
                                                GINT_TO_POINTER(i), NULL);
        gtk_tree_view_column_set_expand(col_mesure[i], TRUE);
        gtk_tree_view_append_column(GTK_TREE_VIEW(vue_resultats), col_mesure[i]);
    }
    sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(sw), 300);
    gtk_container_add(GTK_CONTAINER(sw), vue_resultats);
    REMPLIR(carte, sw);
    gtk_stack_add_named(GTK_STACK(pile), carte, "mesures");

    /* 2. les courbes */
    carte = nouvelle_carte();
    lbl_v_courbes = nouveau_label("titre-section");
    AJOUTER(carte, lbl_v_courbes);
    zone_dessin = gtk_drawing_area_new();
    gtk_widget_set_size_request(zone_dessin, 520, 380);
    gtk_widget_set_hexpand(zone_dessin, TRUE);
    gtk_widget_set_vexpand(zone_dessin, TRUE);
    g_signal_connect(zone_dessin, "draw", G_CALLBACK(on_draw), NULL);
    REMPLIR(carte, zone_dessin);
    gtk_stack_add_named(GTK_STACK(pile), carte, "courbes");

    /* 3. l'aide */
    carte = nouvelle_carte();
    lbl_v_aide = nouveau_label("titre-section");
    AJOUTER(carte, lbl_v_aide);
    lbl_aide = nouveau_label("aide");
    gtk_label_set_line_wrap(GTK_LABEL(lbl_aide), TRUE);
    gtk_widget_set_valign(lbl_aide, GTK_ALIGN_START);
    sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_NEVER,
                                   GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(sw), lbl_aide);
    REMPLIR(carte, sw);
    gtk_stack_add_named(GTK_STACK(pile), carte, "aide");

    return pile;
}

static GtkWidget *creer_page_tableau(void)
{
    int i;
    GtkWidget *page, *menu, *principal, *haut, *panneau, *paned, *espace;

    page = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
    gtk_container_set_border_width(GTK_CONTAINER(page), 14);

    /* ===== menu des etapes (a gauche) ===== */
    menu = nouvelle_carte();
    gtk_widget_set_size_request(menu, 250, -1);
    lbl_etapes_t = nouveau_label("titre-section");
    AJOUTER(menu, lbl_etapes_t);
    for (i = 0; i < NB_ETAPES_T; i++) {
        btn_etape_tab[i] = nouveau_bouton("etape");
        g_signal_connect(btn_etape_tab[i], "clicked", G_CALLBACK(on_etape_tab), GINT_TO_POINTER(i));
        AJOUTER(menu, btn_etape_tab[i]);
    }
    espace = gtk_label_new("");
    REMPLIR(menu, espace);
    btn_reinit = nouveau_bouton("discret");
    g_signal_connect(btn_reinit, "clicked", G_CALLBACK(on_reinit), NULL);
    AJOUTER(menu, btn_reinit);

    /* ===== partie principale ===== */
    principal = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_hexpand(principal, TRUE);

    lbl_statut = nouveau_label("banniere");
    gtk_label_set_line_wrap(GTK_LABEL(lbl_statut), TRUE);
    AJOUTER(principal, lbl_statut);

    panneau = nouvelle_carte();
    haut = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    lbl_etape_titre_t = nouveau_label("titre-section");
    lbl_etape_hint_t = nouveau_label("statut");
    gtk_label_set_line_wrap(GTK_LABEL(lbl_etape_hint_t), TRUE);
    gtk_widget_set_valign(lbl_etape_hint_t, GTK_ALIGN_CENTER);
    AJOUTER(haut, lbl_etape_titre_t);
    REMPLIR(haut, lbl_etape_hint_t);
    AJOUTER(panneau, haut);

    stack_tab = gtk_stack_new();
    gtk_stack_set_homogeneous(GTK_STACK(stack_tab), FALSE);            /* hauteur = etape visible */
    gtk_stack_add_named(GTK_STACK(stack_tab), panneau_donnees(),  "e0");
    gtk_stack_add_named(GTK_STACK(stack_tab), panneau_tri(),      "e1");
    gtk_stack_add_named(GTK_STACK(stack_tab), panneau_comparer(), "e2");
    gtk_stack_add_named(GTK_STACK(stack_tab), panneau_courbes(),  "e3");
    gtk_stack_add_named(GTK_STACK(stack_tab), gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0), "e4");
    AJOUTER(panneau, stack_tab);
    AJOUTER(principal, panneau);

    /* tableaux a gauche, comparaison / courbes / aide a droite.
       Un GtkPaned permet de deplacer la separation a la souris. */
    apercu_carte = creer_apercu();
    zone_droite = creer_zone_droite();
    paned = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_paned_pack1(GTK_PANED(paned), apercu_carte, FALSE, FALSE);
    gtk_paned_pack2(GTK_PANED(paned), zone_droite, TRUE, FALSE);
    gtk_paned_set_position(GTK_PANED(paned), 470);
    REMPLIR(principal, paned);

    /* Ces deux zones sont cachees ou montrees selon l'etape. IMPORTANT : on les "montre" d'abord
       avec leurs enfants, puis on bloque show_all, sinon leurs enfants resteraient invisibles
       (c'etait le bug des courbes qui ne s'affichaient pas). */
    gtk_widget_show_all(apercu_carte);
    gtk_widget_set_no_show_all(apercu_carte, TRUE);
    gtk_widget_show_all(zone_droite);
    gtk_widget_set_no_show_all(zone_droite, TRUE);

    AJOUTER(page, menu);
    REMPLIR(page, principal);
    return page;
}

/* ================= 5. PAGE LISTES ================= */

static void l_statut(const char *message)
{
    gtk_label_set_text(GTK_LABEL(l_lbl_statut), message);
}

static void l_statut_format(const char *format, int a)
{
    char *m = g_strdup_printf(format, a);
    l_statut(m);
    g_free(m);
}

/* Lit un entier dans une zone de saisie (retour 1 si valide) */
static int lire_entier(GtkWidget *entry, int *resultat)
{
    const char *texte = gtk_entry_get_text(GTK_ENTRY(entry));
    char *fin;
    long v;

    if (*texte == '\0') return 0;
    v = strtol(texte, &fin, 10);
    if (fin == texte) return 0;
    while (*fin == ' ') fin++;
    if (*fin != '\0') return 0;
    *resultat = (int)v;
    return 1;
}

static TypeListe type_choisi(void)
{
    int t = gtk_combo_box_get_active(GTK_COMBO_BOX(l_combo_type));
    return (t < 0) ? LISTE_SIMPLE : (TypeListe)t;
}

static void aller_etape_lis(int e)
{
    char nom[8];
    int i;

    etape_lis = e;
    snprintf(nom, sizeof nom, "l%d", e);
    gtk_stack_set_visible_child_name(GTK_STACK(l_stack), nom);
    for (i = 0; i < NB_ETAPES_L; i++) {
        if (i == e) ajouter_classe(l_btn_etape[i], "actif");
        else        retirer_classe(l_btn_etape[i], "actif");
    }
    gtk_label_set_text(GTK_LABEL(l_lbl_etape_titre), TXT(T_S_L_CREER + e));
    gtk_label_set_text(GTK_LABEL(l_lbl_etape_hint), TXT(T_H_L0 + e));
}

static void on_etape_lis(GtkWidget *b, gpointer d)
{
    aller_etape_lis(GPOINTER_TO_INT(d));
}

/* Les etapes et boutons non applicables sont desactives */
static void maj_boutons(void)
{
    int vide = (liste->taille == 0);

    gtk_widget_set_sensitive(l_btn_vider, !vide);
    gtk_widget_set_sensitive(l_btn_ar, !vide && liste->type == LISTE_DOUBLE);
    gtk_widget_set_sensitive(l_btn_av, !vide);
    gtk_widget_set_sensitive(l_btn_chercher, !vide);
    gtk_widget_set_sensitive(l_btn_sup_val, !vide);
    gtk_widget_set_sensitive(l_btn_sup_pos, !vide);
    gtk_widget_set_sensitive(l_btn_trier, liste->taille >= 2);
}

/* Met a jour les compteurs, les boutons et le dessin */
static void rafraichir(void)
{
    char *t;

    t = g_strdup_printf(TXT(T_L_TAILLE), liste->taille);
    gtk_label_set_text(GTK_LABEL(l_lbl_taille), t);
    g_free(t);
    t = g_strdup_printf(TXT(T_L_COUT), liste->etapes);
    gtk_label_set_text(GTK_LABEL(l_lbl_cout), t);
    g_free(t);

    gtk_label_set_text(GTK_LABEL(l_lbl_parcours), "");
    maj_boutons();
    gtk_widget_queue_draw(l_zone);
}

static void remplacer_liste(Liste *nouvelle)
{
    liste_detruire(liste);
    liste = nouvelle;
    liste->etapes = 0;
    surligne = -1;
}

/* ----- creation ----- */
static void on_creer(GtkWidget *b, gpointer d)
{
    int code;
    Liste *n = liste_creer(type_choisi());

    if (n == NULL) { l_statut(TXT(T_L_ERR_MEMOIRE)); return; }
    code = liste_remplir_texte(n, gtk_entry_get_text(GTK_ENTRY(l_entry_valeurs)));
    if (code == 1 || code == 2) { liste_detruire(n); l_statut(TXT(T_L_ERR_SAISIE)); return; }
    if (code == 3) { liste_detruire(n); l_statut(TXT(T_L_ERR_MEMOIRE)); return; }

    remplacer_liste(n);
    rafraichir();
    l_statut_format(TXT(T_L_MSG_CREE), liste->taille);
    if (liste->taille > 0) aller_etape_lis(1);                  /* etape suivante : inserer */
}

static void on_alea(GtkWidget *b, gpointer d)
{
    Liste *n = liste_creer(type_choisi());

    if (n == NULL) { l_statut(TXT(T_L_ERR_MEMOIRE)); return; }
    liste_remplir_alea(n, gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(l_spin_nb)));

    remplacer_liste(n);
    rafraichir();
    l_statut_format(TXT(T_L_MSG_CREE), liste->taille);
    if (liste->taille > 0) aller_etape_lis(1);
}

/* Changer le type garde les valeurs de la liste */
static void on_type(GtkComboBox *combo, gpointer d)
{
    int t = gtk_combo_box_get_active(combo);

    if (t < 0 || liste == NULL || (int)liste->type == t) return;
    liste = liste_changer_type(liste, (TypeListe)t);
    rafraichir();
    l_statut(TXT(T_L_MSG_TYPE));
}

/* ----- insertion ----- */
static void inserer(int mode)             /* 0 = debut, 1 = fin, 2 = position */
{
    int v, pos = 0, r;

    if (!lire_entier(l_entry_ins_val, &v)) { l_statut(TXT(T_L_ERR_VALEUR)); return; }

    if (mode == 0) {
        r = liste_inserer_debut(liste, v);
        pos = 0;
    } else if (mode == 1) {
        r = liste_inserer_fin(liste, v);
        pos = liste->taille - 1;
    } else {
        if (!lire_entier(l_entry_ins_pos, &pos)) { l_statut(TXT(T_L_ERR_POS)); return; }
        r = liste_inserer_position(liste, pos, v);
    }
    if (r == 0)  { l_statut(TXT(T_L_ERR_POS)); return; }
    if (r < 0)   { l_statut(TXT(T_L_ERR_MEMOIRE)); return; }

    surligne = pos;
    rafraichir();
    l_statut_format(TXT(T_L_MSG_INSERE), pos);
}

static void on_ins_debut(GtkWidget *b, gpointer d) { inserer(0); }
static void on_ins_fin(GtkWidget *b, gpointer d)   { inserer(1); }
static void on_ins_pos(GtkWidget *b, gpointer d)   { inserer(2); }

/* ----- suppression ----- */
static void supprimer(int mode)           /* 0 = par valeur, 1 = par position */
{
    int x;

    if (mode == 0) {
        if (!lire_entier(l_entry_sup_val, &x)) { l_statut(TXT(T_L_ERR_VALEUR)); return; }
        if (!liste_supprimer_valeur(liste, x)) {
            rafraichir();
            l_statut(TXT(T_L_ERR_ABSENTE));
            return;
        }
    } else {
        if (!lire_entier(l_entry_sup_pos, &x)) { l_statut(TXT(T_L_ERR_POS)); return; }
        if (!liste_supprimer_position(liste, x)) { l_statut(TXT(T_L_ERR_POS)); return; }
    }
    surligne = -1;
    rafraichir();
    l_statut(TXT(T_L_MSG_SUPPRIME));
}

static void on_sup_val(GtkWidget *b, gpointer d) { supprimer(0); }
static void on_sup_pos(GtkWidget *b, gpointer d) { supprimer(1); }

/* ----- recherche ----- */
static void on_chercher(GtkWidget *b, gpointer d)
{
    int v, p;

    if (!lire_entier(l_entry_rech, &v)) { l_statut(TXT(T_L_ERR_VALEUR)); return; }
    p = liste_rechercher(liste, v);
    surligne = p;                                 /* -1 si absente : rien en orange */
    rafraichir();
    if (p >= 0) l_statut_format(TXT(T_L_MSG_TROUVE), p);
    else        l_statut(TXT(T_L_ERR_ABSENTE));
}

/* ----- parcours ----- */
static void parcours(int inverse)
{
    char buf[2048], *t;

    liste_parcours_texte(liste, inverse, buf, sizeof buf);
    rafraichir();                                 /* met a jour le cout (= nombre de noeuds) */
    t = g_strdup_printf("%s %s", TXT(T_L_PARCOURS), buf);
    gtk_label_set_text(GTK_LABEL(l_lbl_parcours), t);
    g_free(t);
}

static void on_av(GtkWidget *b, gpointer d) { parcours(0); }
static void on_ar(GtkWidget *b, gpointer d) { parcours(1); }

/* ----- tri : methode (selection, insertion, bulles) et ordre au choix ----- */
static void on_trier(GtkWidget *b, gpointer d)
{
    int methode = gtk_combo_box_get_active(GTK_COMBO_BOX(l_combo_methode));
    int ordre = gtk_combo_box_get_active(GTK_COMBO_BOX(l_combo_ordre));   /* 0 croissant, 1 decroissant */

    if (methode < 0) methode = 0;
    liste_trier(liste, (MethodeTriListe)methode, ordre != 1);
    surligne = -1;
    rafraichir();
    l_statut_format(TXT(T_L_MSG_TRIEE), liste->etapes);
}

static void on_vider(GtkWidget *b, gpointer d)
{
    liste_vider(liste);
    surligne = -1;
    rafraichir();
    l_statut(TXT(T_L_MSG_VIDEE));
}

/* ----- dessin ----- */
static gboolean l_on_draw(GtkWidget *w, cairo_t *cr, gpointer d)
{
    int vals[MAX_COPIE];
    int n = liste_vers_tableau(liste, vals, MAX_COPIE);
    char *plus = g_strdup_printf(TXT(T_L_PLUS), liste->taille);

    liste_dessiner(cr, gtk_widget_get_allocated_width(w), gtk_widget_get_allocated_height(w),
                   vals, n, liste->taille, liste->type, surligne,
                   TXT(T_L_TETE), TXT(T_L_QUEUE), TXT(T_L_VIDE), plus);
    g_free(plus);
    return FALSE;
}

/* ----- panneaux d'etapes ----- */
static GtkWidget *l_panneau_creer(void)
{
    GtkWidget *g = nouvelle_grille();

    l_lbl_valeurs = nouveau_label(NULL);
    l_entry_valeurs = gtk_entry_new();
    gtk_widget_set_hexpand(l_entry_valeurs, TRUE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(l_entry_valeurs), "7 2 9 2 -1");
    l_btn_creer = nouveau_bouton("principal");
    l_lbl_nb = nouveau_label(NULL);
    l_spin_nb = gtk_spin_button_new_with_range(1, 30, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(l_spin_nb), 8);
    l_btn_alea = nouveau_bouton("secondaire");

    gtk_grid_attach(GTK_GRID(g), l_lbl_valeurs,   0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_entry_valeurs, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_btn_creer,     1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_lbl_nb,        2, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_spin_nb,       2, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_btn_alea,      3, 1, 1, 1);

    g_signal_connect(l_btn_creer, "clicked", G_CALLBACK(on_creer), NULL);
    g_signal_connect(l_entry_valeurs, "activate", G_CALLBACK(on_creer), NULL);
    g_signal_connect(l_btn_alea, "clicked", G_CALLBACK(on_alea), NULL);
    return g;
}

static GtkWidget *l_panneau_inserer(void)
{
    GtkWidget *g = nouvelle_grille();

    l_lbl_ins_val = nouveau_label(NULL);
    l_entry_ins_val = gtk_entry_new();
    l_lbl_ins_pos = nouveau_label(NULL);
    l_entry_ins_pos = gtk_entry_new();
    gtk_widget_set_hexpand(l_entry_ins_val, TRUE);
    gtk_widget_set_hexpand(l_entry_ins_pos, TRUE);
    l_btn_ins_debut = nouveau_bouton("secondaire");
    l_btn_ins_fin = nouveau_bouton("secondaire");
    l_btn_ins_pos = nouveau_bouton("secondaire");

    gtk_grid_attach(GTK_GRID(g), l_lbl_ins_val,   0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_entry_ins_val, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_btn_ins_debut, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_btn_ins_fin,   2, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_lbl_ins_pos,   0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_entry_ins_pos, 0, 3, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_btn_ins_pos,   1, 3, 2, 1);
    gtk_widget_set_margin_top(l_lbl_ins_pos, 4);

    g_signal_connect(l_btn_ins_debut, "clicked", G_CALLBACK(on_ins_debut), NULL);
    g_signal_connect(l_btn_ins_fin, "clicked", G_CALLBACK(on_ins_fin), NULL);
    g_signal_connect(l_btn_ins_pos, "clicked", G_CALLBACK(on_ins_pos), NULL);
    g_signal_connect(l_entry_ins_val, "activate", G_CALLBACK(on_ins_fin), NULL);
    g_signal_connect(l_entry_ins_pos, "activate", G_CALLBACK(on_ins_pos), NULL);
    return g;
}

static GtkWidget *l_panneau_supprimer(void)
{
    GtkWidget *g = nouvelle_grille();

    l_lbl_sup_val = nouveau_label(NULL);
    l_entry_sup_val = gtk_entry_new();
    l_lbl_sup_pos = nouveau_label(NULL);
    l_entry_sup_pos = gtk_entry_new();
    gtk_widget_set_hexpand(l_entry_sup_val, TRUE);
    gtk_widget_set_hexpand(l_entry_sup_pos, TRUE);
    l_btn_sup_val = nouveau_bouton("secondaire");
    l_btn_sup_pos = nouveau_bouton("secondaire");

    gtk_grid_attach(GTK_GRID(g), l_lbl_sup_val,   0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_entry_sup_val, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_btn_sup_val,   1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_lbl_sup_pos,   0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_entry_sup_pos, 0, 3, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_btn_sup_pos,   1, 3, 1, 1);
    gtk_widget_set_margin_top(l_lbl_sup_pos, 4);

    g_signal_connect(l_btn_sup_val, "clicked", G_CALLBACK(on_sup_val), NULL);
    g_signal_connect(l_btn_sup_pos, "clicked", G_CALLBACK(on_sup_pos), NULL);
    g_signal_connect(l_entry_sup_val, "activate", G_CALLBACK(on_sup_val), NULL);
    g_signal_connect(l_entry_sup_pos, "activate", G_CALLBACK(on_sup_pos), NULL);
    return g;
}

static GtkWidget *l_panneau_rechercher(void)
{
    GtkWidget *g = nouvelle_grille();

    l_lbl_rech = nouveau_label(NULL);
    l_entry_rech = gtk_entry_new();
    gtk_widget_set_hexpand(l_entry_rech, TRUE);
    l_btn_chercher = nouveau_bouton("secondaire");

    gtk_grid_attach(GTK_GRID(g), l_lbl_rech,   0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_entry_rech, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_btn_chercher, 1, 1, 1, 1);

    g_signal_connect(l_btn_chercher, "clicked", G_CALLBACK(on_chercher), NULL);
    g_signal_connect(l_entry_rech, "activate", G_CALLBACK(on_chercher), NULL);
    return g;
}

static GtkWidget *l_panneau_parcourir(void)
{
    GtkWidget *g = nouvelle_grille();

    l_btn_av = nouveau_bouton("secondaire");
    l_btn_ar = nouveau_bouton("secondaire");
    gtk_grid_attach(GTK_GRID(g), l_btn_av, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_btn_ar, 1, 0, 1, 1);

    g_signal_connect(l_btn_av, "clicked", G_CALLBACK(on_av), NULL);
    g_signal_connect(l_btn_ar, "clicked", G_CALLBACK(on_ar), NULL);
    return g;
}

static GtkWidget *l_panneau_trier(void)
{
    GtkWidget *g = nouvelle_grille();

    l_lbl_methode = nouveau_label(NULL);
    l_combo_methode = gtk_combo_box_text_new();
    l_lbl_ordre = nouveau_label(NULL);
    l_combo_ordre = gtk_combo_box_text_new();
    gtk_widget_set_hexpand(l_combo_methode, TRUE);
    gtk_widget_set_hexpand(l_combo_ordre, TRUE);
    l_btn_trier = nouveau_bouton("principal");

    gtk_grid_attach(GTK_GRID(g), l_lbl_methode,   0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_combo_methode, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_lbl_ordre,     1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_combo_ordre,   1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), l_btn_trier,     2, 1, 1, 1);

    g_signal_connect(l_btn_trier, "clicked", G_CALLBACK(on_trier), NULL);
    return g;
}

static GtkWidget *creer_page_listes(void)
{
    int i;
    GtkWidget *page, *menu, *principal, *haut, *panneau, *visu, *entete, *espace;

    liste = liste_creer(LISTE_SIMPLE);

    page = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
    gtk_container_set_border_width(GTK_CONTAINER(page), 14);

    /* ===== menu des etapes (a gauche) ===== */
    menu = nouvelle_carte();
    gtk_widget_set_size_request(menu, 250, -1);
    l_lbl_etapes = nouveau_label("titre-section");
    AJOUTER(menu, l_lbl_etapes);
    for (i = 0; i < NB_ETAPES_L; i++) {
        l_btn_etape[i] = nouveau_bouton("etape");
        g_signal_connect(l_btn_etape[i], "clicked", G_CALLBACK(on_etape_lis), GINT_TO_POINTER(i));
        AJOUTER(menu, l_btn_etape[i]);
    }
    espace = gtk_label_new("");
    REMPLIR(menu, espace);
    l_btn_vider = nouveau_bouton("discret");
    g_signal_connect(l_btn_vider, "clicked", G_CALLBACK(on_vider), NULL);
    AJOUTER(menu, l_btn_vider);

    /* ===== partie principale ===== */
    principal = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_hexpand(principal, TRUE);

    l_lbl_statut = nouveau_label("banniere");
    gtk_label_set_line_wrap(GTK_LABEL(l_lbl_statut), TRUE);
    AJOUTER(principal, l_lbl_statut);

    panneau = nouvelle_carte();
    haut = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    l_lbl_etape_titre = nouveau_label("titre-section");
    l_lbl_etape_hint = nouveau_label("statut");
    gtk_label_set_line_wrap(GTK_LABEL(l_lbl_etape_hint), TRUE);
    gtk_widget_set_valign(l_lbl_etape_hint, GTK_ALIGN_CENTER);
    AJOUTER(haut, l_lbl_etape_titre);
    REMPLIR(haut, l_lbl_etape_hint);
    AJOUTER(panneau, haut);

    l_stack = gtk_stack_new();
    gtk_stack_set_homogeneous(GTK_STACK(l_stack), FALSE);
    gtk_stack_add_named(GTK_STACK(l_stack), l_panneau_creer(),      "l0");
    gtk_stack_add_named(GTK_STACK(l_stack), l_panneau_inserer(),    "l1");
    gtk_stack_add_named(GTK_STACK(l_stack), l_panneau_supprimer(),  "l2");
    gtk_stack_add_named(GTK_STACK(l_stack), l_panneau_rechercher(), "l3");
    gtk_stack_add_named(GTK_STACK(l_stack), l_panneau_parcourir(),  "l4");
    gtk_stack_add_named(GTK_STACK(l_stack), l_panneau_trier(),      "l5");
    AJOUTER(panneau, l_stack);
    AJOUTER(principal, panneau);

    /* ===== la liste : toujours visible sous l'etape en cours ===== */
    visu = nouvelle_carte();
    entete = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    l_lbl_visu = nouveau_label("titre-section");
    l_lbl_type = nouveau_label(NULL);
    l_combo_type = gtk_combo_box_text_new();                           /* rempli dans appliquer_langue */
    gtk_widget_set_valign(l_lbl_type, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(l_lbl_visu, GTK_ALIGN_CENTER);
    espace = gtk_label_new("");
    AJOUTER(entete, l_lbl_visu);
    REMPLIR(entete, espace);
    AJOUTER(entete, l_lbl_type);
    AJOUTER(entete, l_combo_type);
    AJOUTER(visu, entete);

    l_zone = gtk_drawing_area_new();
    gtk_widget_set_size_request(l_zone, 420, 220);
    gtk_widget_set_hexpand(l_zone, TRUE);
    gtk_widget_set_vexpand(l_zone, TRUE);
    g_signal_connect(l_zone, "draw", G_CALLBACK(l_on_draw), NULL);
    REMPLIR(visu, l_zone);

    l_lbl_taille = nouveau_label(NULL);
    l_lbl_cout = nouveau_label("statut");
    l_lbl_parcours = nouveau_label(NULL);
    gtk_label_set_line_wrap(GTK_LABEL(l_lbl_parcours), TRUE);
    gtk_label_set_selectable(GTK_LABEL(l_lbl_parcours), TRUE);
    AJOUTER(visu, l_lbl_taille);
    AJOUTER(visu, l_lbl_cout);
    AJOUTER(visu, l_lbl_parcours);
    REMPLIR(principal, visu);

    g_signal_connect(l_combo_type, "changed", G_CALLBACK(on_type), NULL);

    AJOUTER(page, menu);
    REMPLIR(page, principal);
    return page;
}

/* ================= 5b. PAGE ARBRE ================= */

static void a_statut(const char *message)
{
    gtk_label_set_text(GTK_LABEL(a_lbl_statut), message);
}

/* Les types qui reequilibrent leur structure (et comptent donc des rotations, ou des eclatements/fusions pour le B+) */
static int a_equilibre(void)
{
    return abr->type == ARBRE_AVL || abr->type == ARBRE_RN || abr->type == ARBRE_BPLUS;
}

/* Message dont le texte contient 0, 1 ou 2 "%d" (le 2e argument est ignore s'il n'y a qu'un %d).
   Si l'operation a fait des rotations (AVL, rouge-noir), on les signale a la fin du message. */
static void a_statut_fin(char *m)                /* m est libere ici */
{
    if (abr->rotations > 0) {
        char *rot = g_strdup_printf(abr->type == ARBRE_BPLUS ? TXT(T_A_ROT_B) : TXT(T_A_ROT), abr->rotations);
        char *tout = g_strconcat(m, rot, NULL);
        a_statut(tout);
        g_free(tout);
        g_free(rot);
    } else {
        a_statut(m);
    }
    g_free(m);
}

static void a_statut_format(const char *format, int a, int b)
{
    a_statut_fin(g_strdup_printf(format, a, b));
}

/* Message avec 1 ou 2 "%s" qui sont des CLES (leur texte depend du type de donnees) ; c2 < 0 = pas de 2e cle */
static void a_statut_cles(const char *format, int c1, int c2)
{
    a_statut_fin(g_strdup_printf(format, arbre_cle_texte(c1), c2 >= 0 ? arbre_cle_texte(c2) : ""));
}

/* Message avec une cle ("%s") puis un nombre ("%d") */
static void a_statut_cle_n(const char *format, int c, int n)
{
    a_statut_fin(g_strdup_printf(format, arbre_cle_texte(c), n));
}

/* Lit une cle dans une zone de saisie, selon le type de donnees choisi (retour 1 si valide) */
static int a_lire_cle(GtkWidget *entry, int *cle)
{
    return arbre_cle_depuis_texte(abr, gtk_entry_get_text(GTK_ENTRY(entry)), cle) == 1;
}

/* Efface tout ce qui est surligne dans le dessin : chemin et numerotation d'un parcours */
static void a_effacer_marques(void)
{
    a_nchemin = 0;
    a_trouve = 0;
    a_nvisite = 0;
    a_tri_ordre = 0;
    a_orig_visible = 0;
}

static void a_aller_etape(int e)
{
    char nom[8];
    int i;

    etape_arb = e;
    snprintf(nom, sizeof nom, "a%d", e);
    gtk_stack_set_visible_child_name(GTK_STACK(a_stack), nom);
    for (i = 0; i < NB_ETAPES_A; i++) {
        if (i == e) ajouter_classe(a_btn_etape[i], "actif");
        else        retirer_classe(a_btn_etape[i], "actif");
    }
    gtk_label_set_text(GTK_LABEL(a_lbl_etape_titre), TXT(T_S_A_CONSTRUIRE + e));
    gtk_label_set_text(GTK_LABEL(a_lbl_etape_hint), TXT(T_H_A0 + e));
}

static void on_etape_arb(GtkWidget *b, gpointer d)
{
    a_aller_etape(GPOINTER_TO_INT(d));
}

/* Les boutons non applicables sont desactives (arbre vide : rien a supprimer, chercher, parcourir, trier) */
static void a_maj_boutons(void)
{
    int i, vide = (abr->taille == 0);

    gtk_widget_set_sensitive(a_btn_vider, !vide);
    gtk_widget_set_sensitive(a_entry_sup, !vide);
    gtk_widget_set_sensitive(a_btn_supprimer, !vide);
    gtk_widget_set_sensitive(a_entry_rech, !vide);
    gtk_widget_set_sensitive(a_btn_chercher, !vide);
    for (i = 0; i < 4; i++) gtk_widget_set_sensitive(a_btn_parc[i], !vide);
    gtk_widget_set_sensitive(a_combo_ordre, !vide);
    gtk_widget_set_sensitive(a_btn_trier, !vide);
    gtk_widget_set_sensitive(a_entry_mod, !vide);
    gtk_widget_set_sensitive(a_entry_mod2, !vide);
    gtk_widget_set_sensitive(a_btn_modifier, !vide);
    gtk_widget_set_sensitive(a_btn_transf, !vide && abr->type == ARBRE_NAIRE);
}

/* Parcours : "Parcours infixe : 20 30 35 ..." sous le dessin ; tri : "Tri croissant : ..." sur sa propre ligne */
static void a_maj_parcours(void)
{
    GString *s;
    int i;

    gtk_label_set_text(GTK_LABEL(a_lbl_parcours), "");
    gtk_label_set_text(GTK_LABEL(a_lbl_tri), "");
    if (a_nvisite == 0) return;
    if (a_tri_ordre > 0) s = g_string_new(TXT(T_A_TRI_CROISS + a_tri_ordre - 1));   /* "Tri croissant (...)" */
    else                 s = g_string_new(TXT(T_A_PREFIXE + a_type_parcours));
    g_string_append(s, " :");
    for (i = 0; i < a_nvisite; i++) g_string_append_printf(s, " %s", arbre_cle_texte(a_visite[i]));
    if (a_tri_ordre > 0 && abr->type == ARBRE_NAIRE) { g_string_free(s, TRUE); return; }   /* dessine sous l'arbre */
    gtk_label_set_text(GTK_LABEL(a_tri_ordre > 0 ? a_lbl_tri : a_lbl_parcours), s->str);
    g_string_free(s, TRUE);
}

/* Met a jour les compteurs, les boutons et le dessin */
static void a_rafraichir(void)
{
    char *t;

    t = g_strdup_printf(abr->type == ARBRE_BPLUS ? TXT(T_A_STATS_B) : TXT(T_A_STATS),
                        abr->taille, arbre_hauteur(abr), arbre_nb_feuilles(abr));
    gtk_label_set_text(GTK_LABEL(a_lbl_stats), t);
    g_free(t);
    if (!a_equilibre())                  t = g_strdup_printf(TXT(T_A_COUT), abr->etapes);
    else if (abr->type == ARBRE_BPLUS)   t = g_strdup_printf(TXT(T_A_COUT_B), abr->etapes, abr->rotations);
    else                                 t = g_strdup_printf(TXT(T_A_COUT_ROT), abr->etapes, abr->rotations);
    gtk_label_set_text(GTK_LABEL(a_lbl_cout), t);
    g_free(t);
    gtk_label_set_text(GTK_LABEL(a_lbl_visu), TXT(T_A_TYPE_ABR + (int)abr->type));    /* titre = nom de la variante */
    gtk_label_set_text(GTK_LABEL(a_lbl_note), TXT(T_A_NOTE_ABR + (int)abr->type));
    gtk_widget_set_visible(a_lbl_par, abr->type == ARBRE_NAIRE);       /* le parent n'a de sens que pour l'arbre n-aire */
    gtk_widget_set_visible(a_entry_par, abr->type == ARBRE_NAIRE);
    gtk_widget_set_visible(a_lbl_n, abr->type == ARBRE_NAIRE);           /* N : arbre n-aire seulement */
    gtk_widget_set_visible(a_spin_n, abr->type == ARBRE_NAIRE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(a_entry_cles), EXEMPLES_A[(int)abr->donnee]);

    if (a_orig_visible && (abr->type != ARBRE_BINAIRE || abr->taille != a_orig_taille)) a_orig_visible = 0;
    gtk_widget_set_visible(a_boite_orig, a_orig_visible);
    gtk_widget_set_visible(a_lbl_bin, a_orig_visible);
    gtk_label_set_text(GTK_LABEL(a_lbl_orig), TXT(T_A_ORIGINAL));
    gtk_label_set_text(GTK_LABEL(a_lbl_bin), TXT(T_A_RESULTAT_BIN));

    a_maj_parcours();
    a_maj_boutons();
    gtk_widget_queue_draw(a_zone);
    gtk_widget_queue_draw(a_zone_orig);
}

static void a_remplacer(Arbre *nouvel)
{
    arbre_detruire(abr);
    abr = nouvel;
    abr->etapes = 0;
    abr->rotations = 0;
    a_effacer_marques();
}

/* Le nouvel arbre (construction) garde la variante, le type de donnees et N de l'arbre actuel */
static void a_copier_config(Arbre *n)
{
    arbre_definir_type(n, abr->type);
    arbre_definir_donnee(n, abr->donnee);
    n->degre = abr->degre;
}

/* ----- choix de la variante : ABR, AVL, rouge-noir, binaire, n-aire ou B+ (l'arbre est vide apres un changement) ----- */
static void on_a_type(GtkWidget *w, gpointer d)
{
    int t = gtk_combo_box_get_active(GTK_COMBO_BOX(a_combo_type));
    char *m;

    if (t < 0 || t == (int)abr->type) return;
    arbre_definir_type(abr, (TypeArbre)t);
    a_effacer_marques();
    a_rafraichir();
    m = g_strdup_printf(TXT(T_A_MSG_TYPE), TXT(T_A_TYPE_ABR + t));
    a_statut(m);
    g_free(m);
    a_aller_etape(0);                                           /* on repart de la construction */
}

/* ----- choix du type de donnees des cles : entier, reel, caractere ou chaine (l'arbre est vide apres un changement) ----- */
static void on_a_donnee(GtkWidget *w, gpointer d)
{
    int t = gtk_combo_box_get_active(GTK_COMBO_BOX(a_combo_donnee));
    char *m;

    if (t < 0 || t == (int)abr->donnee) return;
    arbre_definir_donnee(abr, (TypeDonnee)t);
    a_effacer_marques();
    gtk_entry_set_text(GTK_ENTRY(a_entry_cles), "");           /* les anciennes saisies ne sont plus du bon type */
    gtk_entry_set_text(GTK_ENTRY(a_entry_ins), "");
    gtk_entry_set_text(GTK_ENTRY(a_entry_par), "");
    gtk_entry_set_text(GTK_ENTRY(a_entry_sup), "");
    gtk_entry_set_text(GTK_ENTRY(a_entry_rech), "");
    a_rafraichir();
    m = g_strdup_printf(TXT(T_A_MSG_DONNEE), TXT(T_A_DONNEE_ENT + t));
    a_statut(m);
    g_free(m);
    a_aller_etape(0);
}

/* ----- choix de N (arbre n-aire) : l'arbre est vide apres un changement ----- */
static void on_a_degre(GtkWidget *w, gpointer d)
{
    int n = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(a_spin_n));
    char *m;

    if (n == abr->degre) return;
    arbre_definir_degre(abr, n);
    a_effacer_marques();
    a_rafraichir();
    m = g_strdup_printf(TXT(T_A_MSG_DEGRE), n);
    a_statut(m);
    g_free(m);
    a_aller_etape(0);
}

/* ----- modification : une cle est remplacee par une nouvelle valeur ----- */
static void on_a_modifier(GtkWidget *b, gpointer d)
{
    int v, w, r;

    if (!a_lire_cle(a_entry_mod, &v) || !a_lire_cle(a_entry_mod2, &w)) { a_statut(TXT(T_A_ERR_CLE)); return; }
    a_effacer_marques();
    r = arbre_modifier(abr, v, w);
    if (r == 0) {                                               /* ancienne cle absente */
        arbre_chemin(abr, v, a_chemin, ARBRE_MAX_NOEUDS, &a_nchemin);
        a_trouve = 0;
        a_rafraichir();
        a_statut_cles(TXT(T_A_ERR_ABSENTE), v, -1);
        return;
    }
    if (r == -2) { a_rafraichir(); a_statut_cles(TXT(T_A_ERR_DOUBLON), w, -1); return; }
    if (r < 0)   { a_statut(TXT(T_L_ERR_MEMOIRE)); return; }
    arbre_chemin(abr, w, a_chemin, ARBRE_MAX_NOEUDS, &a_nchemin);   /* on surligne la nouvelle cle */
    a_trouve = 1;
    a_rafraichir();
    a_statut_cles(TXT(T_A_MSG_MODIF), v, w);
    gtk_entry_set_text(GTK_ENTRY(a_entry_mod), "");
    gtk_entry_set_text(GTK_ENTRY(a_entry_mod2), "");
}

/* ----- transformation arbre n-aire -> arbre binaire ----- */
static void on_a_transformer(GtkWidget *b, gpointer d)
{
    if (!arbre_transformer_binaire(abr)) return;
    a_effacer_marques();
    a_orig_visible = 1;                                         /* l'arbre n-aire d'origine reste affiche a cote du binaire */
    a_orig_taille = abr->taille;
    g_signal_handlers_block_by_func(a_combo_type, G_CALLBACK(on_a_type), NULL);   /* pas de remise a zero de l'arbre */
    gtk_combo_box_set_active(GTK_COMBO_BOX(a_combo_type), (int)abr->type);
    g_signal_handlers_unblock_by_func(a_combo_type, G_CALLBACK(on_a_type), NULL);
    a_rafraichir();
    a_statut(TXT(T_A_MSG_TRANSF));
}

/* ----- construction ----- */
static void on_a_construire(GtkWidget *b, gpointer d)
{
    int code, doublons = 0;
    Arbre *n = arbre_creer();

    if (n == NULL) { a_statut(TXT(T_L_ERR_MEMOIRE)); return; }
    a_copier_config(n);                           /* meme variante que l'arbre actuel */
    code = arbre_remplir_texte(n, gtk_entry_get_text(GTK_ENTRY(a_entry_cles)), &doublons);
    if (code == 1 || code == 2) { arbre_detruire(n); a_statut(TXT(T_L_ERR_SAISIE)); return; }
    if (code == 3) { arbre_detruire(n); a_statut(TXT(T_L_ERR_MEMOIRE)); return; }

    a_remplacer(n);
    a_rafraichir();
    if (doublons > 0) a_statut_format(TXT(T_A_MSG_CONSTRUIT_DBL), abr->taille, doublons);
    else              a_statut_format(TXT(T_A_MSG_CONSTRUIT), abr->taille, 0);
    if (abr->taille > 0) a_aller_etape(1);                      /* etape suivante : inserer */
}

static void on_a_alea(GtkWidget *b, gpointer d)
{
    Arbre *n = arbre_creer();

    if (n == NULL) { a_statut(TXT(T_L_ERR_MEMOIRE)); return; }
    a_copier_config(n);
    arbre_remplir_alea(n, gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(a_spin_nb)));

    a_remplacer(n);
    a_rafraichir();
    a_statut_format(TXT(T_A_MSG_CONSTRUIT), abr->taille, 0);
    if (abr->taille > 0) a_aller_etape(1);
}

/* ----- insertion : le chemin de la racine jusqu'a la nouvelle cle est surligne ----- */
static void on_a_inserer(GtkWidget *b, gpointer d)
{
    int v, r, p;
    const char *txt_parent = gtk_entry_get_text(GTK_ENTRY(a_entry_par));

    if (!a_lire_cle(a_entry_ins, &v)) { a_statut(TXT(T_A_ERR_CLE)); return; }
    if (abr->type == ARBRE_NAIRE && txt_parent[0] != '\0') {      /* arbre n-aire : parent choisi par l'utilisateur */
        if (!a_lire_cle(a_entry_par, &p)) { a_statut(TXT(T_A_ERR_CLE)); return; }
        r = arbre_inserer_sous(abr, v, p);
        if (r == -3) { a_statut_cles(TXT(T_A_ERR_PARENT), p, -1); return; }
        if (r == -4) { a_statut_cle_n(TXT(T_A_ERR_PARENT_PLEIN), p, abr->degre); return; }
    } else {
        r = arbre_inserer(abr, v);
    }
    if (r == -1) { a_statut(TXT(T_L_ERR_MEMOIRE)); return; }
    if (r == -2) { a_statut_format(TXT(T_A_ERR_PLEIN), ARBRE_MAX_NOEUDS, 0); return; }

    a_nvisite = 0;
    a_trouve = 1;
    arbre_chemin(abr, v, a_chemin, ARBRE_MAX_NOEUDS, &a_nchemin);   /* chemin jusqu'a la cle (nouvelle ou deja presente) */
    a_rafraichir();
    if (r == 0) {                                                   /* doublon : refuse */
        a_statut_cles(TXT(T_A_ERR_DOUBLON), v, -1);
        return;
    }
    a_statut_cle_n(TXT(T_A_MSG_INSERE), v, a_nchemin);
    gtk_entry_set_text(GTK_ENTRY(a_entry_ins), "");                 /* pret pour la cle suivante */
}

/* ----- suppression : le message indique lequel des 3 cas a ete traite ----- */
static void on_a_supprimer(GtkWidget *b, gpointer d)
{
    int v, succ = 0, cas;

    if (!a_lire_cle(a_entry_sup, &v)) { a_statut(TXT(T_A_ERR_CLE)); return; }
    a_effacer_marques();
    cas = arbre_supprimer(abr, v, &succ);

    if (cas == 0) {                                                 /* cle absente : on montre le chemin suivi */
        arbre_chemin(abr, v, a_chemin, ARBRE_MAX_NOEUDS, &a_nchemin);
        a_trouve = 0;
        a_rafraichir();
        a_statut_cles(TXT(T_A_ERR_ABSENTE), v, -1);
        return;
    }
    if (cas == 3 || cas == 6) {                                     /* on surligne le noeud dont la cle a pris la place */
        arbre_chemin(abr, succ, a_chemin, ARBRE_MAX_NOEUDS, &a_nchemin);
        a_trouve = 1;
    }
    a_rafraichir();
    if (cas == 1)      a_statut_cles(TXT(T_A_MSG_SUP1), v, -1);
    else if (cas == 2) a_statut_cles(TXT(T_A_MSG_SUP2), v, -1);
    else if (cas == 3) a_statut_cles(TXT(T_A_MSG_SUP3), v, succ);
    else if (cas == 4) a_statut_cles(TXT(T_A_MSG_SUP4), v, -1);
    else if (cas == 5) a_statut_cles(TXT(T_A_MSG_SUP5), v, -1);
    else               a_statut_cles(TXT(T_A_MSG_SUP6), v, succ);
    gtk_entry_set_text(GTK_ENTRY(a_entry_sup), "");
}

/* ----- recherche : le chemin suivi depuis la racine est surligne ----- */
static void on_a_chercher(GtkWidget *b, gpointer d)
{
    int v;

    if (!a_lire_cle(a_entry_rech, &v)) { a_statut(TXT(T_A_ERR_CLE)); return; }
    a_nvisite = 0;
    a_trouve = arbre_rechercher(abr, v, a_chemin, ARBRE_MAX_NOEUDS, &a_nchemin);
    a_rafraichir();
    if (a_trouve) a_statut_cle_n(TXT(T_A_MSG_TROUVE), v, abr->etapes);
    else          a_statut_cles(TXT(T_A_ERR_ABSENTE), v, -1);
}

/* ----- parcours : les noeuds sont numerotes dans l'ordre de visite ----- */
static void on_a_parcours(GtkWidget *b, gpointer d)
{
    TypeParcours t = (TypeParcours)GPOINTER_TO_INT(d);
    char *m;

    a_nchemin = 0;
    a_trouve = 0;
    a_type_parcours = (int)t;
    a_tri_ordre = 0;
    a_nvisite = arbre_parcours(abr, t, a_visite, ARBRE_MAX_NOEUDS);
    a_rafraichir();
    m = g_strdup_printf(TXT(T_A_MSG_PARC), TXT(T_A_PREFIXE + (int)t), a_nvisite);
    a_statut(m);
    g_free(m);
}

/* ----- tri : on lit l'arbre en infixe (croissant) ou en infixe inverse (decroissant) ----- */
static void on_a_trier(GtkWidget *b, gpointer d)
{
    int ordre = gtk_combo_box_get_active(GTK_COMBO_BOX(a_combo_ordre));   /* 0 croissant, 1 decroissant */
    char *m;

    if (ordre < 0) ordre = 0;
    a_nchemin = 0;
    a_trouve = 0;
    a_tri_ordre = ordre + 1;
    a_nvisite = arbre_trier(abr, ordre == 0, a_visite, ARBRE_MAX_NOEUDS);
    a_rafraichir();
    m = g_strdup_printf(TXT(T_A_MSG_TRIE), TXT(T_A_TRI_CROISS + ordre), a_nvisite);
    a_statut(m);
    g_free(m);
}

static void on_a_vider(GtkWidget *b, gpointer d)
{
    arbre_vider(abr);
    a_effacer_marques();
    a_rafraichir();
    a_statut(TXT(T_A_MSG_VIDE));
}

/* ----- dessin ----- */
static gboolean a_on_draw(GtkWidget *w, cairo_t *cr, gpointer d)
{
    int larg = gtk_widget_get_allocated_width(w), haut = gtk_widget_get_allocated_height(w);
    int bande = (abr->type == ARBRE_NAIRE && a_tri_ordre > 0 && a_nvisite > 0) ? 48 : 0;

    arbre_dessiner(cr, larg, haut - bande, abr, a_chemin, a_nchemin, a_trouve, a_visite, a_nvisite, TXT(T_A_VIDE));
    if (bande > 0) {                            /* arbre n-aire : les valeurs triees sont ecrites juste sous l'arbre */
        GString *t = g_string_new(TXT(T_A_TRI_CROISS + a_tri_ordre - 1));
        GString *ligne = g_string_new("");
        cairo_text_extents_t ext;
        const char *mot;
        char **mots;
        int i, nl = 0;
        double y = haut - bande + 18;

        g_string_append(t, " :");
        for (i = 0; i < a_nvisite; i++) g_string_append_printf(t, " %s", arbre_cle_texte(a_visite[i]));
        cairo_set_source_rgb(cr, 0.89, 0.39, 0.08);
        cairo_set_line_width(cr, 1.5);
        cairo_move_to(cr, 8, haut - bande + 2);
        cairo_line_to(cr, larg - 8, haut - bande + 2);
        cairo_stroke(cr);
        cairo_set_source_rgb(cr, 0.12, 0.12, 0.12);
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 13);
        mots = g_strsplit(t->str, " ", -1);
        for (i = 0; mots[i] != NULL && nl < 2; i++) {
            mot = mots[i];
            if (mot[0] == '\0') continue;
            if (ligne->len > 0) g_string_append_c(ligne, ' ');
            g_string_append(ligne, mot);
            cairo_text_extents(cr, ligne->str, &ext);
            if (ext.x_advance > larg - 20 && ligne->len > strlen(mot)) {       /* ligne pleine : on passe a la suivante */
                g_string_truncate(ligne, ligne->len - strlen(mot) - 1);
                cairo_move_to(cr, 10, y);
                cairo_show_text(cr, ligne->str);
                y += 17;
                nl++;
                g_string_assign(ligne, mot);
            }
        }
        if (nl < 2 && ligne->len > 0) { cairo_move_to(cr, 10, y); cairo_show_text(cr, ligne->str); }
        else if (nl >= 2) { cairo_move_to(cr, larg - 24, y - 17); cairo_show_text(cr, "..."); }
        g_strfreev(mots);
        g_string_free(ligne, TRUE);
        g_string_free(t, TRUE);
    }
    return FALSE;
}

/* arbre n-aire d'origine : memes noeuds, relus comme "premier enfant / frere suivant" */
static gboolean a_on_draw_orig(GtkWidget *w, cairo_t *cr, gpointer d)
{
    arbre_dessiner_naire(cr, gtk_widget_get_allocated_width(w), gtk_widget_get_allocated_height(w), abr);
    return FALSE;
}

/* ----- panneaux d'etapes ----- */
static GtkWidget *a_panneau_construire(void)
{
    GtkWidget *g = nouvelle_grille();

    a_lbl_cles = nouveau_label(NULL);
    a_entry_cles = gtk_entry_new();
    gtk_widget_set_hexpand(a_entry_cles, TRUE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(a_entry_cles), "50 30 70 20 40 60 80");
    a_btn_construire = nouveau_bouton("principal");
    a_lbl_nb = nouveau_label(NULL);
    a_spin_nb = gtk_spin_button_new_with_range(1, 40, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(a_spin_nb), 12);
    a_btn_alea = nouveau_bouton("secondaire");

    gtk_grid_attach(GTK_GRID(g), a_lbl_cles,       0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_entry_cles,     0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_btn_construire, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_lbl_nb,         2, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_spin_nb,        2, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_btn_alea,       3, 1, 1, 1);

    g_signal_connect(a_btn_construire, "clicked", G_CALLBACK(on_a_construire), NULL);
    g_signal_connect(a_entry_cles, "activate", G_CALLBACK(on_a_construire), NULL);
    g_signal_connect(a_btn_alea, "clicked", G_CALLBACK(on_a_alea), NULL);
    return g;
}

static GtkWidget *a_panneau_inserer(void)
{
    GtkWidget *g = nouvelle_grille();

    a_lbl_ins = nouveau_label(NULL);
    a_entry_ins = gtk_entry_new();
    gtk_widget_set_hexpand(a_entry_ins, TRUE);
    a_btn_inserer = nouveau_bouton("principal");
    a_lbl_par = nouveau_label(NULL);                            /* parent : visible seulement pour l'arbre n-aire */
    a_entry_par = gtk_entry_new();
    gtk_widget_set_hexpand(a_entry_par, TRUE);
    gtk_widget_set_no_show_all(a_lbl_par, TRUE);
    gtk_widget_set_no_show_all(a_entry_par, TRUE);

    gtk_grid_attach(GTK_GRID(g), a_lbl_ins,     0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_entry_ins,   0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_lbl_par,     1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_entry_par,   1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_btn_inserer, 2, 1, 1, 1);

    g_signal_connect(a_btn_inserer, "clicked", G_CALLBACK(on_a_inserer), NULL);
    g_signal_connect(a_entry_ins, "activate", G_CALLBACK(on_a_inserer), NULL);
    g_signal_connect(a_entry_par, "activate", G_CALLBACK(on_a_inserer), NULL);
    return g;
}

static GtkWidget *a_panneau_supprimer(void)
{
    GtkWidget *g = nouvelle_grille();

    a_lbl_sup = nouveau_label(NULL);
    a_entry_sup = gtk_entry_new();
    gtk_widget_set_hexpand(a_entry_sup, TRUE);
    a_btn_supprimer = nouveau_bouton("secondaire");

    gtk_grid_attach(GTK_GRID(g), a_lbl_sup,       0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_entry_sup,     0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_btn_supprimer, 1, 1, 1, 1);

    g_signal_connect(a_btn_supprimer, "clicked", G_CALLBACK(on_a_supprimer), NULL);
    g_signal_connect(a_entry_sup, "activate", G_CALLBACK(on_a_supprimer), NULL);
    return g;
}

static GtkWidget *a_panneau_rechercher(void)
{
    GtkWidget *g = nouvelle_grille();

    a_lbl_rech = nouveau_label(NULL);
    a_entry_rech = gtk_entry_new();
    gtk_widget_set_hexpand(a_entry_rech, TRUE);
    a_btn_chercher = nouveau_bouton("secondaire");

    gtk_grid_attach(GTK_GRID(g), a_lbl_rech,     0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_entry_rech,   0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_btn_chercher, 1, 1, 1, 1);

    g_signal_connect(a_btn_chercher, "clicked", G_CALLBACK(on_a_chercher), NULL);
    g_signal_connect(a_entry_rech, "activate", G_CALLBACK(on_a_chercher), NULL);
    return g;
}

static GtkWidget *a_panneau_parcours(void)
{
    int i;
    GtkWidget *g = nouvelle_grille();

    gtk_grid_set_column_homogeneous(GTK_GRID(g), TRUE);
    for (i = 0; i < 4; i++) {
        a_btn_parc[i] = nouveau_bouton("secondaire");
        gtk_grid_attach(GTK_GRID(g), a_btn_parc[i], i % 2, i / 2, 1, 1);      /* 2 x 2 boutons */
        g_signal_connect(a_btn_parc[i], "clicked", G_CALLBACK(on_a_parcours), GINT_TO_POINTER(i));
    }
    return g;
}

static GtkWidget *a_panneau_trier(void)
{
    GtkWidget *g = nouvelle_grille();

    a_lbl_ordre = nouveau_label(NULL);
    a_combo_ordre = gtk_combo_box_text_new();                   /* rempli dans appliquer_langue_arbre */
    gtk_widget_set_hexpand(a_combo_ordre, TRUE);
    a_btn_trier = nouveau_bouton("principal");

    gtk_grid_attach(GTK_GRID(g), a_lbl_ordre,   0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_combo_ordre, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_btn_trier,   1, 1, 1, 1);

    g_signal_connect(a_btn_trier, "clicked", G_CALLBACK(on_a_trier), NULL);
    return g;
}

static GtkWidget *a_panneau_modifier(void)
{
    GtkWidget *g = nouvelle_grille();

    a_lbl_mod = nouveau_label(NULL);
    a_entry_mod = gtk_entry_new();
    gtk_widget_set_hexpand(a_entry_mod, TRUE);
    a_lbl_mod2 = nouveau_label(NULL);
    a_entry_mod2 = gtk_entry_new();
    gtk_widget_set_hexpand(a_entry_mod2, TRUE);
    a_btn_modifier = nouveau_bouton("principal");

    gtk_grid_attach(GTK_GRID(g), a_lbl_mod,      0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_entry_mod,    0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_lbl_mod2,     1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_entry_mod2,   1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_btn_modifier, 2, 1, 1, 1);

    g_signal_connect(a_btn_modifier, "clicked", G_CALLBACK(on_a_modifier), NULL);
    g_signal_connect(a_entry_mod, "activate", G_CALLBACK(on_a_modifier), NULL);
    g_signal_connect(a_entry_mod2, "activate", G_CALLBACK(on_a_modifier), NULL);
    return g;
}

static GtkWidget *a_panneau_transformer(void)
{
    GtkWidget *g = nouvelle_grille();

    a_lbl_transf = nouveau_label("statut");
    a_btn_transf = nouveau_bouton("principal");
    gtk_grid_attach(GTK_GRID(g), a_lbl_transf, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), a_btn_transf, 0, 1, 1, 1);
    g_signal_connect(a_btn_transf, "clicked", G_CALLBACK(on_a_transformer), NULL);
    return g;
}

static GtkWidget *creer_page_arbre(void)
{
    int i;
    GtkWidget *page, *menu, *principal, *haut, *panneau, *visu, *entete, *espace;

    abr = arbre_creer();

    page = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
    gtk_container_set_border_width(GTK_CONTAINER(page), 14);

    /* ===== menu des etapes (a gauche) ===== */
    menu = nouvelle_carte();
    gtk_widget_set_size_request(menu, 250, -1);
    a_lbl_type = nouveau_label("titre-section");
    AJOUTER(menu, a_lbl_type);
    a_combo_type = gtk_combo_box_text_new();                    /* rempli dans appliquer_langue_arbre */
    g_signal_connect(a_combo_type, "changed", G_CALLBACK(on_a_type), NULL);
    AJOUTER(menu, a_combo_type);

    a_lbl_donnee = nouveau_label("titre-section");
    AJOUTER(menu, a_lbl_donnee);
    a_combo_donnee = gtk_combo_box_text_new();                  /* rempli dans appliquer_langue_arbre */
    g_signal_connect(a_combo_donnee, "changed", G_CALLBACK(on_a_donnee), NULL);
    AJOUTER(menu, a_combo_donnee);

    a_lbl_n = nouveau_label("titre-section");                   /* N : visible seulement pour l'arbre n-aire */
    a_spin_n = gtk_spin_button_new_with_range(ARBRE_N_MIN, ARBRE_N_MAX, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(a_spin_n), ARBRE_N_DEFAUT);
    gtk_widget_set_no_show_all(a_lbl_n, TRUE);
    gtk_widget_set_no_show_all(a_spin_n, TRUE);
    g_signal_connect(a_spin_n, "value-changed", G_CALLBACK(on_a_degre), NULL);
    AJOUTER(menu, a_lbl_n);
    AJOUTER(menu, a_spin_n);

    a_lbl_etapes = nouveau_label("titre-section");
    AJOUTER(menu, a_lbl_etapes);
    for (i = 0; i < NB_ETAPES_A; i++) {
        a_btn_etape[i] = nouveau_bouton("etape");
        g_signal_connect(a_btn_etape[i], "clicked", G_CALLBACK(on_etape_arb), GINT_TO_POINTER(i));
        AJOUTER(menu, a_btn_etape[i]);
    }
    espace = gtk_label_new("");
    REMPLIR(menu, espace);
    a_btn_vider = nouveau_bouton("discret");
    g_signal_connect(a_btn_vider, "clicked", G_CALLBACK(on_a_vider), NULL);
    AJOUTER(menu, a_btn_vider);

    /* ===== partie principale ===== */
    principal = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_hexpand(principal, TRUE);

    a_lbl_statut = nouveau_label("banniere");
    gtk_label_set_line_wrap(GTK_LABEL(a_lbl_statut), TRUE);
    AJOUTER(principal, a_lbl_statut);

    panneau = nouvelle_carte();
    haut = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    a_lbl_etape_titre = nouveau_label("titre-section");
    a_lbl_etape_hint = nouveau_label("statut");
    gtk_label_set_line_wrap(GTK_LABEL(a_lbl_etape_hint), TRUE);
    gtk_widget_set_valign(a_lbl_etape_hint, GTK_ALIGN_CENTER);
    AJOUTER(haut, a_lbl_etape_titre);
    REMPLIR(haut, a_lbl_etape_hint);
    AJOUTER(panneau, haut);

    a_stack = gtk_stack_new();
    gtk_stack_set_homogeneous(GTK_STACK(a_stack), FALSE);
    gtk_stack_add_named(GTK_STACK(a_stack), a_panneau_construire(),  "a0");
    gtk_stack_add_named(GTK_STACK(a_stack), a_panneau_inserer(),     "a1");
    gtk_stack_add_named(GTK_STACK(a_stack), a_panneau_supprimer(),   "a2");
    gtk_stack_add_named(GTK_STACK(a_stack), a_panneau_rechercher(),  "a3");
    gtk_stack_add_named(GTK_STACK(a_stack), a_panneau_parcours(),    "a4");
    gtk_stack_add_named(GTK_STACK(a_stack), a_panneau_trier(),       "a5");
    gtk_stack_add_named(GTK_STACK(a_stack), a_panneau_modifier(),    "a6");
    gtk_stack_add_named(GTK_STACK(a_stack), a_panneau_transformer(), "a7");
    AJOUTER(panneau, a_stack);
    AJOUTER(principal, panneau);

    /* ===== l'arbre : toujours visible sous l'etape en cours ===== */
    visu = nouvelle_carte();
    entete = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    a_lbl_visu = nouveau_label("titre-section");
    gtk_widget_set_valign(a_lbl_visu, GTK_ALIGN_CENTER);
    AJOUTER(entete, a_lbl_visu);
    AJOUTER(visu, entete);

    {
        GtkWidget *dessins = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        GtkWidget *col_bin = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);

        a_boite_orig = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);     /* arbre n-aire d'origine (apres la transformation) */
        a_lbl_orig = nouveau_label("titre-section");
        a_zone_orig = gtk_drawing_area_new();
        gtk_widget_set_size_request(a_zone_orig, 300, 260);
        gtk_widget_set_hexpand(a_zone_orig, TRUE);
        gtk_widget_set_vexpand(a_zone_orig, TRUE);
        g_signal_connect(a_zone_orig, "draw", G_CALLBACK(a_on_draw_orig), NULL);
        AJOUTER(a_boite_orig, a_lbl_orig);
        REMPLIR(a_boite_orig, a_zone_orig);
        gtk_widget_show_all(a_boite_orig);
        gtk_widget_set_no_show_all(a_boite_orig, TRUE);               /* cache tant qu'il n'y a pas eu de transformation */
        gtk_widget_set_visible(a_boite_orig, FALSE);

        a_lbl_bin = nouveau_label("titre-section");
        gtk_widget_set_no_show_all(a_lbl_bin, TRUE);
        a_zone = gtk_drawing_area_new();
        gtk_widget_set_size_request(a_zone, 420, 260);
        gtk_widget_set_hexpand(a_zone, TRUE);
        gtk_widget_set_vexpand(a_zone, TRUE);
        g_signal_connect(a_zone, "draw", G_CALLBACK(a_on_draw), NULL);
        AJOUTER(col_bin, a_lbl_bin);
        REMPLIR(col_bin, a_zone);

        REMPLIR(dessins, a_boite_orig);
        REMPLIR(dessins, col_bin);
        REMPLIR(visu, dessins);
    }

    a_lbl_stats = nouveau_label(NULL);
    a_lbl_cout = nouveau_label("statut");
    a_lbl_parcours = nouveau_label(NULL);
    gtk_label_set_line_wrap(GTK_LABEL(a_lbl_parcours), TRUE);
    gtk_label_set_selectable(GTK_LABEL(a_lbl_parcours), TRUE);
    AJOUTER(visu, a_lbl_stats);
    AJOUTER(visu, a_lbl_cout);
    AJOUTER(visu, a_lbl_parcours);
    a_lbl_tri = nouveau_label(NULL);                            /* valeurs triees : ligne a part, sous le dessin */
    gtk_label_set_line_wrap(GTK_LABEL(a_lbl_tri), TRUE);
    gtk_label_set_selectable(GTK_LABEL(a_lbl_tri), TRUE);
    AJOUTER(visu, a_lbl_tri);
    a_lbl_note = nouveau_label("statut");                       /* rappel des regles de la variante choisie */
    gtk_label_set_line_wrap(GTK_LABEL(a_lbl_note), TRUE);
    AJOUTER(visu, a_lbl_note);
    REMPLIR(principal, visu);

    AJOUTER(page, menu);
    REMPLIR(page, principal);
    return page;
}

/* ================= 5c. PAGE GRAPHE ================= */
#define NB_ETAPES_G  4        /* etapes du graphe : construire, sommets, aretes, chemin minimum */

static Graphe *gr = NULL;                       /* le graphe manipule */
static int    gr_chemin[GR_MAX];                /* chemin minimum affiche (sommets dans l'ordre) */
static int    gr_nchemin = 0;                   /* 0 = aucun chemin */
static double gr_dist[GR_MAX];                  /* distances depuis gr_src */
static int    gr_prec[GR_MAX];                  /* predecesseurs */
static int    gr_src = -1;                      /* origine du calcul affiche (-1 = aucun calcul) */
static int    etape_gr = 0;
static const char *const EXEMPLES_G[GR_NB_TYPES] = { "1 2 3 4 5", "1.5 2.5 3.5 4.5", "A B C D E", "Rabat Fes Oujda Agadir Tanger" };

static GtkWidget *gr_lbl_etapes, *gr_btn_etape[NB_ETAPES_G], *gr_btn_vider;
static GtkWidget *gr_lbl_statut, *gr_lbl_etape_titre, *gr_lbl_etape_hint, *gr_stack;
static GtkWidget *gr_lbl_orient, *gr_combo_orient, *gr_lbl_donnee, *gr_combo_donnee;
static GtkWidget *gr_lbl_noms, *gr_entry_noms, *gr_btn_construire, *gr_lbl_nb, *gr_spin_nb, *gr_btn_alea;
static GtkWidget *gr_lbl_som, *gr_entry_som, *gr_btn_aj_som, *gr_btn_sup_som;
static GtkWidget *gr_lbl_org, *gr_entry_org, *gr_lbl_dst, *gr_entry_dst, *gr_lbl_pds, *gr_entry_pds, *gr_btn_aj_ar, *gr_btn_sup_ar;
static GtkWidget *gr_lbl_algo, *gr_combo_algo, *gr_lbl_src, *gr_entry_src, *gr_lbl_dest, *gr_entry_dest, *gr_btn_calc, *gr_btn_cmp;
static GtkWidget *gr_lbl_visu, *gr_zone, *gr_lbl_stats, *gr_lbl_res, *gr_lbl_dist, *gr_lbl_note;

static void gr_statut(const char *message)
{
    gtk_label_set_text(GTK_LABEL(gr_lbl_statut), message);
}

static void gr_statut_libre(char *message)       /* message est libere ici */
{
    gr_statut(message);
    g_free(message);
}

/* Dans un graphe oriente, le tiret des messages d'arete devient une fleche */
static char *gr_orienter(char *m)
{
    char **morceaux;
    char *r;

    if (!gr->oriente) return m;
    morceaux = g_strsplit(m, "\xE2\x80\x94", -1);
    r = g_strjoinv("\xE2\x86\x92", morceaux);
    g_strfreev(morceaux);
    g_free(m);
    return r;
}

/* distance en texte : le symbole infini si le sommet est inatteignable */
static void gr_dist_texte(double v, char *buf, size_t taille)
{
    if (v >= GR_INF) snprintf(buf, taille, "\xE2\x88\x9E");
    else             graphe_poids_texte(v, buf, taille);
}

/* On a modifie le graphe : le chemin et les distances affiches ne sont plus valables */
static void gr_effacer_marques(void)
{
    gr_nchemin = 0;
    gr_src = -1;
    gtk_label_set_text(GTK_LABEL(gr_lbl_res), "");
    gtk_label_set_text(GTK_LABEL(gr_lbl_dist), "");
}

/* Les boutons non applicables sont desactives (pas assez de sommets) */
static void gr_maj_boutons(void)
{
    int n = gr->n;

    gtk_widget_set_sensitive(gr_btn_vider, n > 0);
    gtk_widget_set_sensitive(gr_entry_som, TRUE);
    gtk_widget_set_sensitive(gr_btn_sup_som, n > 0);
    gtk_widget_set_sensitive(gr_entry_org, n >= 2);
    gtk_widget_set_sensitive(gr_entry_dst, n >= 2);
    gtk_widget_set_sensitive(gr_entry_pds, n >= 2);
    gtk_widget_set_sensitive(gr_btn_aj_ar, n >= 2);
    gtk_widget_set_sensitive(gr_btn_sup_ar, n >= 2);
    gtk_widget_set_sensitive(gr_combo_algo, n > 0);
    gtk_widget_set_sensitive(gr_entry_src, n > 0);
    gtk_widget_set_sensitive(gr_entry_dest, n > 0);
    gtk_widget_set_sensitive(gr_btn_calc, n > 0);
    gtk_widget_set_sensitive(gr_btn_cmp, n > 0);
}

static void gr_rafraichir(void)
{
    char *t = g_strdup_printf(TXT(T_G_STATS), gr->n, graphe_nb_aretes(gr));

    gtk_label_set_text(GTK_LABEL(gr_lbl_stats), t);
    g_free(t);
    gtk_label_set_text(GTK_LABEL(gr_lbl_visu), TXT(T_G_VISU));
    gtk_label_set_text(GTK_LABEL(gr_lbl_note), TXT(T_G_NOTE));
    gtk_entry_set_placeholder_text(GTK_ENTRY(gr_entry_noms), EXEMPLES_G[(int)gr->type]);
    gr_maj_boutons();
    gtk_widget_queue_draw(gr_zone);
}

static void gr_aller_etape(int e)
{
    char nom[8];
    int i;

    etape_gr = e;
    snprintf(nom, sizeof nom, "g%d", e);
    gtk_stack_set_visible_child_name(GTK_STACK(gr_stack), nom);
    for (i = 0; i < NB_ETAPES_G; i++) {
        if (i == e) ajouter_classe(gr_btn_etape[i], "actif");
        else        retirer_classe(gr_btn_etape[i], "actif");
    }
    gtk_label_set_text(GTK_LABEL(gr_lbl_etape_titre), TXT(T_S_G_CONSTRUIRE + e));
    gtk_label_set_text(GTK_LABEL(gr_lbl_etape_hint), TXT(T_H_G0 + e));
}

static void on_etape_gr(GtkWidget *b, gpointer d)
{
    gr_aller_etape(GPOINTER_TO_INT(d));
}

/* ----- orientation et type des sommets : le graphe est vide apres un changement ----- */
static void on_gr_orient(GtkWidget *w, gpointer d)
{
    int o = gtk_combo_box_get_active(GTK_COMBO_BOX(gr_combo_orient));

    if (o < 0 || o == gr->oriente) return;
    graphe_definir_oriente(gr, o);
    gr_effacer_marques();
    gr_rafraichir();
    gr_statut_libre(g_strdup_printf(TXT(T_G_MSG_ORIENT), TXT(T_G_NONORIENTE + o)));
    gr_aller_etape(0);
}

static void on_gr_donnee(GtkWidget *w, gpointer d)
{
    int t = gtk_combo_box_get_active(GTK_COMBO_BOX(gr_combo_donnee));

    if (t < 0 || t == (int)gr->type) return;
    graphe_definir_type(gr, (TypeSommet)t);
    gr_effacer_marques();
    gr_rafraichir();
    gr_statut_libre(g_strdup_printf(TXT(T_G_MSG_TYPE), TXT(T_A_DONNEE_ENT + t)));
    gr_aller_etape(0);
}

static void on_gr_vider(GtkWidget *b, gpointer d)
{
    graphe_vider(gr);
    gr_effacer_marques();
    gr_rafraichir();
    gr_statut(TXT(T_G_MSG_VIDE));
}

/* ----- etape 1 : construire ----- */
static void on_gr_construire(GtkWidget *b, gpointer d)
{
    Graphe *n = graphe_creer();
    int doublons = 0;

    if (n == NULL) { gr_statut(TXT(T_L_ERR_MEMOIRE)); return; }
    n->type = gr->type;
    n->oriente = gr->oriente;
    if (graphe_remplir_texte(n, gtk_entry_get_text(GTK_ENTRY(gr_entry_noms)), &doublons) != 0) {
        graphe_detruire(n);
        gr_statut(TXT(T_G_ERR_SAISIE));
        return;
    }
    graphe_detruire(gr);
    gr = n;
    gr_effacer_marques();
    gr_rafraichir();
    if (doublons > 0) gr_statut_libre(g_strdup_printf(TXT(T_G_MSG_CONSTRUIT_DBL), gr->n, doublons));
    else              gr_statut_libre(g_strdup_printf(TXT(T_G_MSG_CONSTRUIT), gr->n));
    gr_aller_etape(gr->n >= 2 ? 2 : 1);              /* etape suivante : les aretes */
}

static void on_gr_alea(GtkWidget *b, gpointer d)
{
    graphe_remplir_alea(gr, gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(gr_spin_nb)));
    gr_effacer_marques();
    gr_rafraichir();
    gr_statut_libre(g_strdup_printf(TXT(T_G_MSG_CONSTRUIT), gr->n));
    gr_aller_etape(3);                               /* le graphe aleatoire a deja ses aretes : chemin minimum */
}

/* ----- etape 2 : sommets ----- */
static void on_gr_aj_som(GtkWidget *b, gpointer d)
{
    const char *txt = gtk_entry_get_text(GTK_ENTRY(gr_entry_som));
    int code = graphe_ajouter_sommet(gr, txt);
    char nom[GR_NOM];

    if (code == 1) { gr_statut(TXT(T_G_ERR_SOMMET)); return; }
    if (code == 2) { gr_statut(TXT(T_G_ERR_DOUBLON)); return; }
    if (code == 3) { gr_statut(TXT(T_G_ERR_PLEIN)); return; }
    graphe_normaliser(gr->type, txt, nom);
    gr_effacer_marques();
    gr_rafraichir();
    gr_statut_libre(g_strdup_printf(TXT(T_G_MSG_AJ_SOMMET), nom));
    gtk_entry_set_text(GTK_ENTRY(gr_entry_som), "");
}

static void on_gr_sup_som(GtkWidget *b, gpointer d)
{
    const char *txt = gtk_entry_get_text(GTK_ENTRY(gr_entry_som));
    char nom[GR_NOM];

    if (graphe_indice(gr, txt) < 0) { gr_statut(TXT(T_G_ERR_ABSENT)); return; }
    graphe_normaliser(gr->type, txt, nom);
    graphe_supprimer_sommet(gr, txt);
    gr_effacer_marques();
    gr_rafraichir();
    gr_statut_libre(g_strdup_printf(TXT(T_G_MSG_SUP_SOMMET), nom));
    gtk_entry_set_text(GTK_ENTRY(gr_entry_som), "");
}

/* ----- etape 3 : aretes ----- */
static int gr_lire_poids(double *w)
{
    char tmp[48], *fin;
    const char *t = gtk_entry_get_text(GTK_ENTRY(gr_entry_pds));
    size_t i;

    if (t[0] == '\0' || strlen(t) >= sizeof tmp) return 0;
    snprintf(tmp, sizeof tmp, "%s", t);
    for (i = 0; tmp[i]; i++) if (tmp[i] == ',') tmp[i] = '.';       /* virgule decimale acceptee */
    *w = strtod(tmp, &fin);
    return (*fin == '\0' && isfinite(*w));
}

static void on_gr_aj_ar(GtkWidget *b, gpointer d)
{
    const char *a = gtk_entry_get_text(GTK_ENTRY(gr_entry_org)), *c = gtk_entry_get_text(GTK_ENTRY(gr_entry_dst));
    int i = graphe_indice(gr, a), j = graphe_indice(gr, c), code;
    char pt[48];
    double w;

    if (i < 0 || j < 0) { gr_statut(TXT(T_G_ERR_ABSENT)); return; }
    if (i == j) { gr_statut(TXT(T_G_ERR_BOUCLE)); return; }
    if (!gr_lire_poids(&w)) { gr_statut(TXT(T_G_ERR_POIDS)); return; }
    code = graphe_ajouter_arete(gr, a, c, w);
    graphe_poids_texte(w, pt, sizeof pt);
    gr_effacer_marques();
    gr_rafraichir();
    gr_statut_libre(gr_orienter(g_strdup_printf(TXT(code == 4 ? T_G_MSG_MAJ_ARETE : T_G_MSG_AJ_ARETE), gr->nom[i], gr->nom[j], pt)));
}

static void on_gr_sup_ar(GtkWidget *b, gpointer d)
{
    const char *a = gtk_entry_get_text(GTK_ENTRY(gr_entry_org)), *c = gtk_entry_get_text(GTK_ENTRY(gr_entry_dst));
    int i = graphe_indice(gr, a), j = graphe_indice(gr, c), code;

    if (i < 0 || j < 0) { gr_statut(TXT(T_G_ERR_ABSENT)); return; }
    code = graphe_supprimer_arete(gr, a, c);
    if (code != 0) { gr_statut(TXT(T_G_ERR_ARETE)); return; }
    gr_effacer_marques();
    gr_rafraichir();
    gr_statut_libre(gr_orienter(g_strdup_printf(TXT(T_G_MSG_SUP_ARETE), gr->nom[i], gr->nom[j])));
}

/* ----- etape 4 : chemin minimum ----- */
static void gr_afficher_distances(void)
{
    GString *s = g_string_new(NULL);
    char buf[48];
    char *t = g_strdup_printf(TXT(T_G_DISTANCES), gr->nom[gr_src]);
    int i;

    g_string_append(s, t);
    g_free(t);
    for (i = 0; i < gr->n; i++) {
        gr_dist_texte(gr_dist[i], buf, sizeof buf);
        g_string_append_printf(s, "    %s = %s", gr->nom[i], buf);
    }
    gtk_label_set_text(GTK_LABEL(gr_lbl_dist), s->str);
    g_string_free(s, TRUE);
}

/* Le chemin "A → B → C" dans gr_chemin */
static char *gr_texte_chemin(void)
{
    GString *s = g_string_new(NULL);
    int i;

    for (i = 0; i < gr_nchemin; i++)
        g_string_append_printf(s, "%s%s", i > 0 ? " \xE2\x86\x92 " : "", gr->nom[gr_chemin[i]]);
    return g_string_free(s, FALSE);
}

/* Lit l'origine et la destination ; retourne 1 si valides */
static int gr_lire_src_dst(int *s, int *d)
{
    if (gr->n == 0) { gr_statut(TXT(T_G_ERR_AUCUN)); return 0; }
    *s = graphe_indice(gr, gtk_entry_get_text(GTK_ENTRY(gr_entry_src)));
    *d = graphe_indice(gr, gtk_entry_get_text(GTK_ENTRY(gr_entry_dest)));
    if (*s < 0 || *d < 0) { gr_statut(TXT(T_G_ERR_ABSENT)); return 0; }
    return 1;
}

static void on_gr_calculer(GtkWidget *b, gpointer d)
{
    int s, t, algo = gtk_combo_box_get_active(GTK_COMBO_BOX(gr_combo_algo)), code;
    char buf[48], *chemin, *m;
    const char *nom_algo = TXT(T_G_DIJKSTRA + algo);

    if (!gr_lire_src_dst(&s, &t)) return;
    gr_effacer_marques();
    code = (algo == 0) ? graphe_dijkstra(gr, s, gr_dist, gr_prec) : graphe_bellman_ford(gr, s, gr_dist, gr_prec);
    if (code == -1) { gr_statut(TXT(T_G_ERR_NEG)); gtk_widget_queue_draw(gr_zone); return; }
    if (code == 0)  { gr_statut_libre(g_strdup_printf(TXT(T_G_ERR_CYCLE), gr->nom[s])); gtk_widget_queue_draw(gr_zone); return; }

    gr_src = s;
    gr_nchemin = graphe_chemin(gr_dist, gr_prec, s, t, gr_chemin);
    if (gr_nchemin > 0) {
        chemin = gr_texte_chemin();
        gr_dist_texte(gr_dist[t], buf, sizeof buf);
        m = g_strdup_printf(TXT(T_G_RES_CHEMIN), nom_algo, gr->nom[s], gr->nom[t], chemin, buf, gr->operations);
        g_free(chemin);
    } else {
        m = g_strdup_printf(TXT(T_G_RES_AUCUN), nom_algo, gr->nom[s], gr->nom[t], gr->operations);
    }
    gtk_label_set_text(GTK_LABEL(gr_lbl_res), m);
    g_free(m);
    gr_afficher_distances();
    gr_statut(TXT(T_PRET));
    gtk_widget_queue_draw(gr_zone);
}

/* Lance les deux algorithmes avec la meme origine : memes distances, mais pas le meme nombre d'operations */
static void on_gr_comparer(GtkWidget *b, gpointer d)
{
    double dist_d[GR_MAX];
    int prec_d[GR_MAX], s, t, code_d, code_b;
    long ops_d, ops_b;
    char txt_d[48], txt_b[48];

    if (!gr_lire_src_dst(&s, &t)) return;
    gr_effacer_marques();
    code_d = graphe_dijkstra(gr, s, dist_d, prec_d);
    ops_d = gr->operations;
    code_b = graphe_bellman_ford(gr, s, gr_dist, gr_prec);
    ops_b = gr->operations;

    if (code_d == 1) gr_dist_texte(dist_d[t], txt_d, sizeof txt_d);
    else             snprintf(txt_d, sizeof txt_d, "%s", TXT(T_G_IMPOSSIBLE));
    if (code_b == 1) gr_dist_texte(gr_dist[t], txt_b, sizeof txt_b);
    else             snprintf(txt_b, sizeof txt_b, "%s", TXT(T_G_IMPOSSIBLE));

    gr_statut_libre(g_strdup_printf(TXT(T_G_COMPARE), txt_d, ops_d, txt_b, ops_b));
    if (code_b == 1) {                                  /* on dessine le resultat de Bellman-Ford (il accepte tous les poids) */
        gr_src = s;
        gr_nchemin = graphe_chemin(gr_dist, gr_prec, s, t, gr_chemin);
        gr_afficher_distances();
    } else {
        char *m = g_strdup_printf(TXT(T_G_ERR_CYCLE), gr->nom[s]);
        gtk_label_set_text(GTK_LABEL(gr_lbl_res), m);
        g_free(m);
    }
    gtk_widget_queue_draw(gr_zone);
}

/* ----- dessin ----- */
static gboolean gr_on_draw(GtkWidget *w, cairo_t *cr, gpointer d)
{
    graphe_dessiner(cr, gtk_widget_get_allocated_width(w), gtk_widget_get_allocated_height(w), gr,
                    gr_chemin, gr_nchemin, gr_src >= 0 ? gr_dist : NULL, gr_src, TXT(T_G_VIDE));
    return FALSE;
}

/* ----- panneaux des etapes ----- */
static GtkWidget *gr_panneau_construire(void)
{
    GtkWidget *g = nouvelle_grille();

    gr_lbl_noms = nouveau_label(NULL);
    gr_entry_noms = gtk_entry_new();
    gtk_widget_set_hexpand(gr_entry_noms, TRUE);
    gr_btn_construire = nouveau_bouton("principal");
    gr_lbl_nb = nouveau_label(NULL);
    gr_spin_nb = gtk_spin_button_new_with_range(1, GR_MAX, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(gr_spin_nb), 7);
    gr_btn_alea = nouveau_bouton("secondaire");

    gtk_grid_attach(GTK_GRID(g), gr_lbl_noms,       0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_entry_noms,     0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_btn_construire, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_lbl_nb,         2, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_spin_nb,        2, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_btn_alea,       3, 1, 1, 1);

    g_signal_connect(gr_btn_construire, "clicked", G_CALLBACK(on_gr_construire), NULL);
    g_signal_connect(gr_entry_noms, "activate", G_CALLBACK(on_gr_construire), NULL);
    g_signal_connect(gr_btn_alea, "clicked", G_CALLBACK(on_gr_alea), NULL);
    return g;
}

static GtkWidget *gr_panneau_sommets(void)
{
    GtkWidget *g = nouvelle_grille();

    gr_lbl_som = nouveau_label(NULL);
    gr_entry_som = gtk_entry_new();
    gtk_widget_set_hexpand(gr_entry_som, TRUE);
    gr_btn_aj_som = nouveau_bouton("principal");
    gr_btn_sup_som = nouveau_bouton("secondaire");

    gtk_grid_attach(GTK_GRID(g), gr_lbl_som,     0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_entry_som,   0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_btn_aj_som,  1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_btn_sup_som, 2, 1, 1, 1);

    g_signal_connect(gr_btn_aj_som, "clicked", G_CALLBACK(on_gr_aj_som), NULL);
    g_signal_connect(gr_entry_som, "activate", G_CALLBACK(on_gr_aj_som), NULL);
    g_signal_connect(gr_btn_sup_som, "clicked", G_CALLBACK(on_gr_sup_som), NULL);
    return g;
}

static GtkWidget *gr_panneau_aretes(void)
{
    GtkWidget *g = nouvelle_grille();

    gr_lbl_org = nouveau_label(NULL);
    gr_entry_org = gtk_entry_new();
    gtk_widget_set_hexpand(gr_entry_org, TRUE);
    gr_lbl_dst = nouveau_label(NULL);
    gr_entry_dst = gtk_entry_new();
    gtk_widget_set_hexpand(gr_entry_dst, TRUE);
    gr_lbl_pds = nouveau_label(NULL);
    gr_entry_pds = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(gr_entry_pds), 8);
    gr_btn_aj_ar = nouveau_bouton("principal");
    gr_btn_sup_ar = nouveau_bouton("secondaire");

    gtk_grid_attach(GTK_GRID(g), gr_lbl_org,     0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_entry_org,   0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_lbl_dst,     1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_entry_dst,   1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_lbl_pds,     2, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_entry_pds,   2, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_btn_aj_ar,   3, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_btn_sup_ar,  4, 1, 1, 1);

    g_signal_connect(gr_btn_aj_ar, "clicked", G_CALLBACK(on_gr_aj_ar), NULL);
    g_signal_connect(gr_entry_pds, "activate", G_CALLBACK(on_gr_aj_ar), NULL);
    g_signal_connect(gr_btn_sup_ar, "clicked", G_CALLBACK(on_gr_sup_ar), NULL);
    return g;
}

static GtkWidget *gr_panneau_chemin(void)
{
    GtkWidget *g = nouvelle_grille();

    gr_lbl_algo = nouveau_label(NULL);
    gr_combo_algo = gtk_combo_box_text_new();                  /* rempli dans appliquer_langue_graphe */
    gr_lbl_src = nouveau_label(NULL);
    gr_entry_src = gtk_entry_new();
    gtk_widget_set_hexpand(gr_entry_src, TRUE);
    gr_lbl_dest = nouveau_label(NULL);
    gr_entry_dest = gtk_entry_new();
    gtk_widget_set_hexpand(gr_entry_dest, TRUE);
    gr_btn_calc = nouveau_bouton("principal");
    gr_btn_cmp = nouveau_bouton("secondaire");

    gtk_grid_attach(GTK_GRID(g), gr_lbl_algo,   0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_combo_algo, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_lbl_src,    1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_entry_src,  1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_lbl_dest,   2, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_entry_dest, 2, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_btn_calc,   3, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(g), gr_btn_cmp,    4, 1, 1, 1);

    g_signal_connect(gr_btn_calc, "clicked", G_CALLBACK(on_gr_calculer), NULL);
    g_signal_connect(gr_entry_dest, "activate", G_CALLBACK(on_gr_calculer), NULL);
    g_signal_connect(gr_btn_cmp, "clicked", G_CALLBACK(on_gr_comparer), NULL);
    return g;
}

static GtkWidget *creer_page_graphe(void)
{
    int i;
    GtkWidget *page, *menu, *principal, *haut, *panneau, *visu, *espace;

    gr = graphe_creer();

    page = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
    gtk_container_set_border_width(GTK_CONTAINER(page), 14);

    /* ===== menu des etapes (a gauche) ===== */
    menu = nouvelle_carte();
    gtk_widget_set_size_request(menu, 250, -1);
    gr_lbl_orient = nouveau_label("titre-section");
    AJOUTER(menu, gr_lbl_orient);
    gr_combo_orient = gtk_combo_box_text_new();                 /* rempli dans appliquer_langue_graphe */
    g_signal_connect(gr_combo_orient, "changed", G_CALLBACK(on_gr_orient), NULL);
    AJOUTER(menu, gr_combo_orient);

    gr_lbl_donnee = nouveau_label("titre-section");
    AJOUTER(menu, gr_lbl_donnee);
    gr_combo_donnee = gtk_combo_box_text_new();
    g_signal_connect(gr_combo_donnee, "changed", G_CALLBACK(on_gr_donnee), NULL);
    AJOUTER(menu, gr_combo_donnee);

    gr_lbl_etapes = nouveau_label("titre-section");
    AJOUTER(menu, gr_lbl_etapes);
    for (i = 0; i < NB_ETAPES_G; i++) {
        gr_btn_etape[i] = nouveau_bouton("etape");
        g_signal_connect(gr_btn_etape[i], "clicked", G_CALLBACK(on_etape_gr), GINT_TO_POINTER(i));
        AJOUTER(menu, gr_btn_etape[i]);
    }
    espace = gtk_label_new("");
    REMPLIR(menu, espace);
    gr_btn_vider = nouveau_bouton("discret");
    g_signal_connect(gr_btn_vider, "clicked", G_CALLBACK(on_gr_vider), NULL);
    AJOUTER(menu, gr_btn_vider);

    /* ===== partie principale ===== */
    principal = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_hexpand(principal, TRUE);

    gr_lbl_statut = nouveau_label("banniere");
    gtk_label_set_line_wrap(GTK_LABEL(gr_lbl_statut), TRUE);
    AJOUTER(principal, gr_lbl_statut);

    panneau = nouvelle_carte();
    haut = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gr_lbl_etape_titre = nouveau_label("titre-section");
    gr_lbl_etape_hint = nouveau_label("statut");
    gtk_label_set_line_wrap(GTK_LABEL(gr_lbl_etape_hint), TRUE);
    gtk_widget_set_valign(gr_lbl_etape_hint, GTK_ALIGN_CENTER);
    AJOUTER(haut, gr_lbl_etape_titre);
    REMPLIR(haut, gr_lbl_etape_hint);
    AJOUTER(panneau, haut);

    gr_stack = gtk_stack_new();
    gtk_stack_set_homogeneous(GTK_STACK(gr_stack), FALSE);
    gtk_stack_add_named(GTK_STACK(gr_stack), gr_panneau_construire(), "g0");
    gtk_stack_add_named(GTK_STACK(gr_stack), gr_panneau_sommets(),    "g1");
    gtk_stack_add_named(GTK_STACK(gr_stack), gr_panneau_aretes(),     "g2");
    gtk_stack_add_named(GTK_STACK(gr_stack), gr_panneau_chemin(),     "g3");
    AJOUTER(panneau, gr_stack);
    AJOUTER(principal, panneau);

    /* ===== le graphe : toujours visible sous l'etape en cours ===== */
    visu = nouvelle_carte();
    gr_lbl_visu = nouveau_label("titre-section");
    AJOUTER(visu, gr_lbl_visu);
    gr_zone = gtk_drawing_area_new();
    gtk_widget_set_size_request(gr_zone, 520, 340);
    gtk_widget_set_hexpand(gr_zone, TRUE);
    gtk_widget_set_vexpand(gr_zone, TRUE);
    g_signal_connect(gr_zone, "draw", G_CALLBACK(gr_on_draw), NULL);
    REMPLIR(visu, gr_zone);

    gr_lbl_stats = nouveau_label(NULL);
    gr_lbl_res = nouveau_label(NULL);
    gtk_label_set_line_wrap(GTK_LABEL(gr_lbl_res), TRUE);
    gtk_label_set_selectable(GTK_LABEL(gr_lbl_res), TRUE);
    gr_lbl_dist = nouveau_label(NULL);
    gtk_label_set_line_wrap(GTK_LABEL(gr_lbl_dist), TRUE);
    gtk_label_set_selectable(GTK_LABEL(gr_lbl_dist), TRUE);
    gr_lbl_note = nouveau_label("statut");
    gtk_label_set_line_wrap(GTK_LABEL(gr_lbl_note), TRUE);
    AJOUTER(visu, gr_lbl_stats);
    AJOUTER(visu, gr_lbl_res);
    AJOUTER(visu, gr_lbl_dist);
    AJOUTER(visu, gr_lbl_note);
    REMPLIR(principal, visu);

    AJOUTER(page, menu);
    REMPLIR(page, principal);
    return page;
}

static void appliquer_langue_graphe(void)
{
    int i;

    gtk_label_set_text(GTK_LABEL(gr_lbl_etapes), TXT(T_ETAPES));
    for (i = 0; i < NB_ETAPES_G; i++) texte_etape(gr_btn_etape[i], i + 1, T_S_G_CONSTRUIRE + i);
    gtk_button_set_label(GTK_BUTTON(gr_btn_vider), TXT(T_G_VIDER));

    gtk_label_set_text(GTK_LABEL(gr_lbl_orient), TXT(T_G_ORIENTATION));
    g_signal_handlers_block_by_func(gr_combo_orient, G_CALLBACK(on_gr_orient), NULL);   /* pas de remise a zero du graphe */
    remplir_combo(gr_combo_orient, T_G_NONORIENTE, 2);
    gtk_combo_box_set_active(GTK_COMBO_BOX(gr_combo_orient), gr->oriente);
    g_signal_handlers_unblock_by_func(gr_combo_orient, G_CALLBACK(on_gr_orient), NULL);

    gtk_label_set_text(GTK_LABEL(gr_lbl_donnee), TXT(T_A_DONNEE));
    g_signal_handlers_block_by_func(gr_combo_donnee, G_CALLBACK(on_gr_donnee), NULL);
    remplir_combo(gr_combo_donnee, T_A_DONNEE_ENT, GR_NB_TYPES);
    gtk_combo_box_set_active(GTK_COMBO_BOX(gr_combo_donnee), (int)gr->type);
    g_signal_handlers_unblock_by_func(gr_combo_donnee, G_CALLBACK(on_gr_donnee), NULL);

    gtk_label_set_text(GTK_LABEL(gr_lbl_noms), TXT(T_G_NOMS));
    gtk_button_set_label(GTK_BUTTON(gr_btn_construire), TXT(T_G_CONSTRUIRE));
    gtk_label_set_text(GTK_LABEL(gr_lbl_nb), TXT(T_L_NB));
    gtk_button_set_label(GTK_BUTTON(gr_btn_alea), TXT(T_L_ALEA));

    gtk_label_set_text(GTK_LABEL(gr_lbl_som), TXT(T_G_SOMMET));
    gtk_button_set_label(GTK_BUTTON(gr_btn_aj_som), TXT(T_G_AJ_SOMMET));
    gtk_button_set_label(GTK_BUTTON(gr_btn_sup_som), TXT(T_G_SUP_SOMMET));

    gtk_label_set_text(GTK_LABEL(gr_lbl_org), TXT(T_G_ORIGINE));
    gtk_label_set_text(GTK_LABEL(gr_lbl_dst), TXT(T_G_DESTINATION));
    gtk_label_set_text(GTK_LABEL(gr_lbl_pds), TXT(T_G_POIDS));
    gtk_button_set_label(GTK_BUTTON(gr_btn_aj_ar), TXT(T_G_AJ_ARETE));
    gtk_button_set_label(GTK_BUTTON(gr_btn_sup_ar), TXT(T_G_SUP_ARETE));

    gtk_label_set_text(GTK_LABEL(gr_lbl_algo), TXT(T_G_ALGO));
    remplir_combo(gr_combo_algo, T_G_DIJKSTRA, 2);
    gtk_label_set_text(GTK_LABEL(gr_lbl_src), TXT(T_G_ORIGINE));
    gtk_label_set_text(GTK_LABEL(gr_lbl_dest), TXT(T_G_DESTINATION));
    gtk_button_set_label(GTK_BUTTON(gr_btn_calc), TXT(T_G_CALCULER));
    gtk_button_set_label(GTK_BUTTON(gr_btn_cmp), TXT(T_G_COMPARER));

    gr_effacer_marques();                                        /* les anciens textes de resultat sont dans l'ancienne langue */
    gr_rafraichir();
    gr_aller_etape(etape_gr);
    gr_statut(gr->n > 0 ? TXT(T_PRET) : TXT(T_G_MSG_INIT));
}

void interface_liberer(void)
{
    graphe_detruire(gr);
    gr = NULL;
    liste_detruire(liste);
    liste = NULL;
    arbre_detruire(abr);
    abr = NULL;
    free(donnees);
    free(triees);
    donnees = triees = NULL;
}

/* ================= 7. FENETRE, LANGUE, MODE SOMBRE ================= */

/* Arabe = ecriture de droite a gauche : on le fait pour tous les widgets */
static void definir_direction(GtkWidget *w, gpointer dir)
{
    gtk_widget_set_direction(w, (GtkTextDirection)GPOINTER_TO_INT(dir));
    if (GTK_IS_CONTAINER(w))
        gtk_container_forall(GTK_CONTAINER(w), definir_direction, dir);
}

/* Sous-titre de l'en-tete et bouton "Accueil" selon la page affichee */
static void maj_entete(void)
{
    static const int ids[] = {T_SOUS_TITRE, T_C_TABLEAU, T_C_LISTE, T_C_ARBRE, T_C_GRAPHE};
    int i;

    gtk_label_set_text(GTK_LABEL(lbl_sous_titre), TXT(ids[page_courante]));
    for (i = 0; i < 5; i++) {
        if (i == (int)page_courante) ajouter_classe(btn_item_menu[i], "actif");
        else                         retirer_classe(btn_item_menu[i], "actif");
    }
}

static void appliquer_langue_accueil(void)
{
    int k;

    gtk_label_set_text(GTK_LABEL(lbl_hero_titre), TXT(T_H_TITRE));
    gtk_label_set_text(GTK_LABEL(lbl_hero_sous), TXT(T_H_SOUS));
    for (k = 0; k < 4; k++) {
        gtk_label_set_text(GTK_LABEL(lbl_carte_nom[k]), TXT(T_C_TABLEAU + k));
        gtk_label_set_text(GTK_LABEL(lbl_carte_desc[k]), TXT(T_C_D_TABLEAU + k));
        if (lbl_badge[k] != NULL) gtk_label_set_text(GTK_LABEL(lbl_badge[k]), TXT(T_BIENTOT));
    }
}

static void appliquer_langue_tableau(void)
{
    int i;

    gtk_label_set_text(GTK_LABEL(lbl_etapes_t), TXT(T_ETAPES));
    for (i = 0; i < NB_ETAPES_T; i++) texte_etape(btn_etape_tab[i], i + 1, T_S_DONNEES + i);
    gtk_button_set_label(GTK_BUTTON(btn_reinit), TXT(T_S_REINIT));

    /* etape 1 */
    gtk_label_set_text(GTK_LABEL(lbl_type), TXT(T_TYPE));
    gtk_label_set_text(GTK_LABEL(lbl_nombre), TXT(T_NOMBRE));
    gtk_label_set_text(GTK_LABEL(lbl_ordre), TXT(T_ORDRE));
    remplir_combo(combo_ordre, T_ORD_ALEA, 3);
    gtk_button_set_label(GTK_BUTTON(btn_generer), TXT(T_GENERER));
    gtk_label_set_text(GTK_LABEL(lbl_manuel), TXT(T_MANUEL));
    gtk_button_set_label(GTK_BUTTON(btn_manuel), TXT(T_UTILISER));
    /* etape 2 */
    gtk_button_set_label(GTK_BUTTON(check_tout), TXT(T_TOUT));
    for (i = 0; i < NB_TRIS; i++)
        gtk_button_set_label(GTK_BUTTON(check_tri_sort[i]), TXT(T_SELECTION + i));
    gtk_button_set_label(GTK_BUTTON(btn_trier_tab), TXT(T_BTN_TRIER_TAB));
    /* etape 3 */
    for (i = 0; i < NB_TRIS; i++)
        gtk_button_set_label(GTK_BUTTON(check_tris[i]), TXT(T_SELECTION + i));
    gtk_label_set_text(GTK_LABEL(lbl_rep), TXT(T_REPETITIONS));
    gtk_button_set_label(GTK_BUTTON(btn_lancer), TXT(T_LANCER));
    /* etape 4 */
    gtk_label_set_text(GTK_LABEL(lbl_echelle), TXT(T_ECHELLE));
    remplir_combo(combo_echelle, T_LINEAIRE, 2);
    gtk_button_set_label(GTK_BUTTON(btn_csv), TXT(T_EXPORT_CSV));
    gtk_button_set_label(GTK_BUTTON(btn_csv2), TXT(T_EXPORT_CSV));
    gtk_button_set_label(GTK_BUTTON(btn_img), TXT(T_EXPORT_IMG));

    /* apercu et resultats */
    gtk_label_set_text(GTK_LABEL(lbl_v_tableau), TXT(T_V_TABLEAU));
    gtk_label_set_text(GTK_LABEL(lbl_v_mesures), TXT(T_V_COMPARAISON));
    gtk_label_set_text(GTK_LABEL(lbl_v_courbes), TXT(T_V_COURBES));
    gtk_label_set_text(GTK_LABEL(lbl_v_aide), TXT(T_V_AIDE));
    gtk_label_set_text(GTK_LABEL(lbl_t_gen), TXT(T_TAB_GENERE));
    gtk_label_set_text(GTK_LABEL(lbl_t_tri), TXT(T_TAB_TRIE));
    gtk_tree_view_column_set_title(col_gen_i, TXT(T_COL_INDICE));
    gtk_tree_view_column_set_title(col_gen_v, TXT(T_COL_VALEUR));
    gtk_tree_view_column_set_title(col_tri_i, TXT(T_COL_INDICE));
    gtk_tree_view_column_set_title(col_tri_v, TXT(T_COL_VALEUR));
    gtk_button_set_label(GTK_BUTTON(btn_afficher), TXT(T_AFFICHER));
    gtk_button_set_label(GTK_BUTTON(btn_prec), TXT(T_PRECEDENTES));
    gtk_button_set_label(GTK_BUTTON(btn_suiv), TXT(T_SUIVANTES));
    gtk_label_set_text(GTK_LABEL(lbl_aide), TXT(T_AIDE));
    gtk_tree_view_column_set_title(col_mesure[0], TXT(T_COL_ALGO));
    gtk_tree_view_column_set_title(col_mesure[1], TXT(T_COL_TYPE));
    gtk_tree_view_column_set_title(col_mesure[2], TXT(T_COL_ORDRE));
    gtk_tree_view_column_set_title(col_mesure[3], TXT(T_COL_N));
    gtk_tree_view_column_set_title(col_mesure[4], TXT(T_COL_REPS));
    gtk_tree_view_column_set_title(col_mesure[5], TXT(T_COL_TEMPS));
    gtk_tree_view_column_set_title(col_mesure[6], TXT(T_COL_TRIE));
    gtk_widget_queue_draw(vue_resultats);
    gtk_widget_queue_draw(zone_dessin);

    afficher_valeurs();
    maj_info_trie();
    maj_etapes_tab();
    aller_etape_tab(etape_tab);                       /* on garde l'etape affichee */
    if (!calcul_en_cours && !tri_en_cours)
        statut(donnees != NULL ? TXT(T_PRET) : TXT(T_MSG_AUCUN));
}

static void appliquer_langue_listes(void)
{
    int i, actif = gtk_combo_box_get_active(GTK_COMBO_BOX(l_combo_type));

    if (actif < 0) actif = 0;
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(l_combo_type));
    for (i = 0; i < 3; i++)
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(l_combo_type), TXT(T_L_SIMPLE + i));
    gtk_combo_box_set_active(GTK_COMBO_BOX(l_combo_type), actif);

    gtk_label_set_text(GTK_LABEL(l_lbl_etapes), TXT(T_ETAPES));
    for (i = 0; i < NB_ETAPES_L; i++) texte_etape(l_btn_etape[i], i + 1, T_S_L_CREER + i);
    gtk_button_set_label(GTK_BUTTON(l_btn_vider), TXT(T_L_VIDER));

    gtk_label_set_text(GTK_LABEL(l_lbl_valeurs), TXT(T_L_VALEURS));
    gtk_button_set_label(GTK_BUTTON(l_btn_creer), TXT(T_L_CREER));
    gtk_label_set_text(GTK_LABEL(l_lbl_nb), TXT(T_L_NB));
    gtk_button_set_label(GTK_BUTTON(l_btn_alea), TXT(T_L_ALEA));

    gtk_label_set_text(GTK_LABEL(l_lbl_ins_val), TXT(T_L_VALEUR));
    gtk_label_set_text(GTK_LABEL(l_lbl_ins_pos), TXT(T_L_POSITION));
    gtk_button_set_label(GTK_BUTTON(l_btn_ins_debut), TXT(T_L_INS_DEBUT));
    gtk_button_set_label(GTK_BUTTON(l_btn_ins_fin), TXT(T_L_INS_FIN));
    gtk_button_set_label(GTK_BUTTON(l_btn_ins_pos), TXT(T_L_INS_POS));

    gtk_label_set_text(GTK_LABEL(l_lbl_sup_val), TXT(T_L_VALEUR));
    gtk_label_set_text(GTK_LABEL(l_lbl_sup_pos), TXT(T_L_POSITION));
    gtk_button_set_label(GTK_BUTTON(l_btn_sup_val), TXT(T_L_SUP_VAL));
    gtk_button_set_label(GTK_BUTTON(l_btn_sup_pos), TXT(T_L_SUP_POS));

    gtk_label_set_text(GTK_LABEL(l_lbl_rech), TXT(T_L_VALEUR));
    gtk_button_set_label(GTK_BUTTON(l_btn_chercher), TXT(T_L_CHERCHER));

    gtk_button_set_label(GTK_BUTTON(l_btn_av), TXT(T_L_PARC_AV));
    gtk_button_set_label(GTK_BUTTON(l_btn_ar), TXT(T_L_PARC_AR));

    gtk_label_set_text(GTK_LABEL(l_lbl_methode), TXT(T_ALGO_CHOIX));
    remplir_combo(l_combo_methode, T_SELECTION, 3);          /* selection, insertion, bulles */
    gtk_label_set_text(GTK_LABEL(l_lbl_ordre), TXT(T_L_ORDRE));
    remplir_combo(l_combo_ordre, T_L_CROISSANT, 2);
    gtk_button_set_label(GTK_BUTTON(l_btn_trier), TXT(T_L_TRIER));

    gtk_label_set_text(GTK_LABEL(l_lbl_visu), TXT(T_L_VISU));
    gtk_label_set_text(GTK_LABEL(l_lbl_type), TXT(T_L_TYPE));

    rafraichir();
    aller_etape_lis(etape_lis);
    l_statut(liste->taille > 0 ? TXT(T_PRET) : TXT(T_L_MSG_INIT));
}

static void appliquer_langue_arbre(void)
{
    int i;

    gtk_label_set_text(GTK_LABEL(a_lbl_etapes), TXT(T_ETAPES));
    for (i = 0; i < NB_ETAPES_A; i++) texte_etape(a_btn_etape[i], i + 1, T_S_A_CONSTRUIRE + i);
    gtk_button_set_label(GTK_BUTTON(a_btn_vider), TXT(T_A_VIDER));

    gtk_label_set_text(GTK_LABEL(a_lbl_cles), TXT(T_A_CLES));
    gtk_button_set_label(GTK_BUTTON(a_btn_construire), TXT(T_A_CONSTRUIRE));
    gtk_label_set_text(GTK_LABEL(a_lbl_nb), TXT(T_L_NB));
    gtk_button_set_label(GTK_BUTTON(a_btn_alea), TXT(T_L_ALEA));

    gtk_label_set_text(GTK_LABEL(a_lbl_ins), TXT(T_A_CLE));
    gtk_label_set_text(GTK_LABEL(a_lbl_par), TXT(T_A_PARENT));
    gtk_button_set_label(GTK_BUTTON(a_btn_inserer), TXT(T_A_INSERER));
    gtk_label_set_text(GTK_LABEL(a_lbl_sup), TXT(T_A_CLE));
    gtk_button_set_label(GTK_BUTTON(a_btn_supprimer), TXT(T_A_SUPPRIMER));
    gtk_label_set_text(GTK_LABEL(a_lbl_rech), TXT(T_A_CLE));
    gtk_button_set_label(GTK_BUTTON(a_btn_chercher), TXT(T_A_CHERCHER));
    for (i = 0; i < 4; i++) gtk_button_set_label(GTK_BUTTON(a_btn_parc[i]), TXT(T_A_PREFIXE + i));

    gtk_label_set_text(GTK_LABEL(a_lbl_ordre), TXT(T_L_ORDRE));
    remplir_combo(a_combo_ordre, T_L_CROISSANT, 2);
    gtk_button_set_label(GTK_BUTTON(a_btn_trier), TXT(T_L_TRIER));

    gtk_label_set_text(GTK_LABEL(a_lbl_mod), TXT(T_A_ANCIENNE));
    gtk_label_set_text(GTK_LABEL(a_lbl_mod2), TXT(T_A_NOUVELLE));
    gtk_button_set_label(GTK_BUTTON(a_btn_modifier), TXT(T_A_MODIFIER));
    gtk_label_set_text(GTK_LABEL(a_lbl_transf), TXT(T_A_NOTE_TRANSF));
    gtk_button_set_label(GTK_BUTTON(a_btn_transf), TXT(T_A_TRANSFORMER));

    gtk_label_set_text(GTK_LABEL(a_lbl_type), TXT(T_A_TYPE));
    g_signal_handlers_block_by_func(a_combo_type, G_CALLBACK(on_a_type), NULL);   /* pas de remise a zero de l'arbre */
    remplir_combo(a_combo_type, T_A_TYPE_ABR, NB_TYPES_A);
    gtk_combo_box_set_active(GTK_COMBO_BOX(a_combo_type), (int)abr->type);
    g_signal_handlers_unblock_by_func(a_combo_type, G_CALLBACK(on_a_type), NULL);

    gtk_label_set_text(GTK_LABEL(a_lbl_donnee), TXT(T_A_DONNEE));
    g_signal_handlers_block_by_func(a_combo_donnee, G_CALLBACK(on_a_donnee), NULL);
    remplir_combo(a_combo_donnee, T_A_DONNEE_ENT, NB_DONNEES);
    gtk_combo_box_set_active(GTK_COMBO_BOX(a_combo_donnee), (int)abr->donnee);
    g_signal_handlers_unblock_by_func(a_combo_donnee, G_CALLBACK(on_a_donnee), NULL);
    gtk_label_set_text(GTK_LABEL(a_lbl_n), TXT(T_A_DEGRE));

    a_rafraichir();
    a_aller_etape(etape_arb);
    a_statut(abr->taille > 0 ? TXT(T_PRET) : TXT(T_A_MSG_INIT));
}

static void appliquer_langue(void)
{
    int i;
    GtkTextDirection dir = (langue_actuelle() == LANGUE_AR) ? GTK_TEXT_DIR_RTL
                                                            : GTK_TEXT_DIR_LTR;

    gtk_window_set_title(GTK_WINDOW(fenetre), TXT(T_TITRE_APP));
    gtk_label_set_text(GTK_LABEL(lbl_titre), TXT(T_TITRE_APP));
    gtk_label_set_text(GTK_LABEL(lbl_langue), TXT(T_LANGUE));
    for (i = 0; i < 5; i++) {                       /* le menu ☰ : Accueil, Tableau, Liste, Arbre, Graphe */
        gtk_button_set_label(GTK_BUTTON(btn_item_menu[i]),
                             TXT(i == 0 ? T_H_ACCUEIL : T_C_TABLEAU + i - 1));
        gtk_widget_set_halign(gtk_bin_get_child(GTK_BIN(btn_item_menu[i])), GTK_ALIGN_START);
    }
    gtk_button_set_label(GTK_BUTTON(btn_sombre), mode_sombre ? TXT(T_CLAIR) : TXT(T_SOMBRE));

    maj_langue_en_cours = 1;
    for (i = 0; i < NB_LANGUES; i++)
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(btn_lang[i]), i == (int)langue_actuelle());
    maj_langue_en_cours = 0;

    appliquer_langue_accueil();
    appliquer_langue_tableau();
    appliquer_langue_listes();
    appliquer_langue_arbre();
    appliquer_langue_graphe();
    maj_entete();

    gtk_widget_set_default_direction(dir);
    definir_direction(fenetre, GINT_TO_POINTER(dir));
}

static void on_lang_toggle(GtkToggleButton *b, gpointer d)
{
    int i = GPOINTER_TO_INT(d);

    if (maj_langue_en_cours) return;
    if (!gtk_toggle_button_get_active(b)) {          /* on ne peut pas "decocher" la langue active */
        if ((int)langue_actuelle() == i) {
            maj_langue_en_cours = 1;
            gtk_toggle_button_set_active(b, TRUE);
            maj_langue_en_cours = 0;
        }
        return;
    }
    langue_definir((Langue)i);
    appliquer_langue();
}

static void on_sombre(GtkToggleButton *b, gpointer d)
{
    mode_sombre = gtk_toggle_button_get_active(b);
    if (mode_sombre) ajouter_classe(fenetre, "sombre");
    else             retirer_classe(fenetre, "sombre");
    gtk_button_set_label(GTK_BUTTON(btn_sombre), mode_sombre ? TXT(T_CLAIR) : TXT(T_SOMBRE));
    gtk_widget_queue_draw(fenetre);                   /* les icones de l'accueil changent de couleur */
}

/* ----- style (theme.css) ----- */
static void charger_theme(void)
{
    const char *chemins[] = { "theme.css", "../theme.css", "../../theme.css" };
    int i;
    GtkCssProvider *fournisseur = gtk_css_provider_new();
    int trouve = 0;

    for (i = 0; i < 3 && !trouve; i++) {
        if (g_file_test(chemins[i], G_FILE_TEST_EXISTS)) {
            gtk_css_provider_load_from_path(fournisseur, chemins[i], NULL);
            gtk_style_context_add_provider_for_screen(
                gdk_screen_get_default(), GTK_STYLE_PROVIDER(fournisseur),
                GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
            trouve = 1;
        }
    }
    if (!trouve) g_warning("theme.css introuvable (verifier le dossier d'execution)");
    g_object_unref(fournisseur);
}

/* ----- menu ☰ : permet de passer d'une structure a l'autre sans revenir a l'accueil ----- */
static gboolean on_draw_hamburger(GtkWidget *w, cairo_t *cr, gpointer d)
{
    double largeur = gtk_widget_get_allocated_width(w);
    double hauteur = gtk_widget_get_allocated_height(w);
    int i;

    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_set_line_width(cr, 3);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    for (i = -1; i <= 1; i++) {                          /* les trois traits */
        cairo_move_to(cr, largeur / 2.0 - 12, hauteur / 2.0 + i * 7);
        cairo_line_to(cr, largeur / 2.0 + 12, hauteur / 2.0 + i * 7);
        cairo_stroke(cr);
    }
    return FALSE;
}

static void on_ouvrir_menu(GtkWidget *b, gpointer d)
{
    gtk_popover_popup(GTK_POPOVER(pop_menu));
}

static void on_item_menu(GtkWidget *b, gpointer d)
{
    gtk_popover_popdown(GTK_POPOVER(pop_menu));
    aller_page((Page)GPOINTER_TO_INT(d));
}

static void creer_menu(GtkWidget *entete)
{
    int i;
    GtkWidget *icone, *liste_items;

    btn_menu = nouveau_bouton("entete-btn");
    gtk_widget_set_valign(btn_menu, GTK_ALIGN_CENTER);
    icone = gtk_drawing_area_new();
    gtk_widget_set_size_request(icone, 34, 26);
    g_signal_connect(icone, "draw", G_CALLBACK(on_draw_hamburger), NULL);
    gtk_container_add(GTK_CONTAINER(btn_menu), icone);
    g_signal_connect(btn_menu, "clicked", G_CALLBACK(on_ouvrir_menu), NULL);
    AJOUTER(entete, btn_menu);

    pop_menu = gtk_popover_new(btn_menu);
    liste_items = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_container_set_border_width(GTK_CONTAINER(liste_items), 10);
    for (i = 0; i < 5; i++) {
        btn_item_menu[i] = nouveau_bouton("item-menu");
        gtk_widget_set_size_request(btn_item_menu[i], 260, -1);
        g_signal_connect(btn_item_menu[i], "clicked", G_CALLBACK(on_item_menu), GINT_TO_POINTER(i));
        AJOUTER(liste_items, btn_item_menu[i]);
    }
    gtk_container_add(GTK_CONTAINER(pop_menu), liste_items);
    gtk_widget_show_all(liste_items);
}

/* ================= CONSTRUCTION DE LA FENETRE ================= */
GtkWidget *interface_creer(void)
{
    int i;
    GtkWidget *racine, *entete, *bloc_titre, *boite_langues;

    charger_theme();

    fenetre = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_default_size(GTK_WINDOW(fenetre), 1500, 900);
    gtk_window_maximize(GTK_WINDOW(fenetre));            /* utilise tout l'ecran */
    g_signal_connect(fenetre, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    racine = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(fenetre), racine);

    /* ---------- en-tete : [Accueil] titre ........ langue, FR EN AR, mode sombre ---------- */
    entete = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    ajouter_classe(entete, "entete");

    creer_menu(entete);                                  /* le bouton ☰ (trois traits) */

    bloc_titre = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    lbl_titre = nouveau_label("titre-app");
    lbl_sous_titre = nouveau_label("sous-titre");
    AJOUTER(bloc_titre, lbl_titre);
    AJOUTER(bloc_titre, lbl_sous_titre);
    REMPLIR(entete, bloc_titre);

    lbl_langue = nouveau_label("sous-titre");
    gtk_widget_set_valign(lbl_langue, GTK_ALIGN_CENTER);
    AJOUTER(entete, lbl_langue);

    boite_langues = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_valign(boite_langues, GTK_ALIGN_CENTER);
    {
        static const char *noms_langues[NB_LANGUES] = {"FR", "EN", "\xD8\xB9\xD8\xB1\xD8\xA8\xD9\x8A"};
        for (i = 0; i < NB_LANGUES; i++) {
            btn_lang[i] = gtk_toggle_button_new_with_label(noms_langues[i]);
            ajouter_classe(btn_lang[i], "langue-btn");
            g_signal_connect(btn_lang[i], "toggled", G_CALLBACK(on_lang_toggle), GINT_TO_POINTER(i));
            AJOUTER(boite_langues, btn_lang[i]);
        }
    }
    AJOUTER(entete, boite_langues);

    btn_sombre = gtk_toggle_button_new();
    ajouter_classe(btn_sombre, "entete-btn");
    gtk_widget_set_valign(btn_sombre, GTK_ALIGN_CENTER);
    g_signal_connect(btn_sombre, "toggled", G_CALLBACK(on_sombre), NULL);
    AJOUTER(entete, btn_sombre);
    AJOUTER(racine, entete);

    /* ---------- les pages : accueil / tableau / listes / arbre / graphe ---------- */
    pages = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(pages), GTK_STACK_TRANSITION_TYPE_CROSSFADE);
    gtk_stack_set_transition_duration(GTK_STACK(pages), 180);
    gtk_stack_add_named(GTK_STACK(pages), creer_accueil(),       "accueil");
    gtk_stack_add_named(GTK_STACK(pages), creer_page_tableau(),  "tableau");
    gtk_stack_add_named(GTK_STACK(pages), creer_page_listes(),   "listes");
    gtk_stack_add_named(GTK_STACK(pages), creer_page_arbre(),    "arbre");
    gtk_stack_add_named(GTK_STACK(pages), creer_page_graphe(),   "graphe");
    REMPLIR(racine, pages);

    /* ---------- signaux restants et textes ---------- */
    g_signal_connect(combo_echelle, "changed", G_CALLBACK(on_echelle), NULL);
    appliquer_langue();
    aller_etape_tab(0);
    aller_etape_lis(0);
    a_aller_etape(0);
    gr_aller_etape(0);
    gtk_stack_set_visible_child_name(GTK_STACK(pages), "accueil");
    maj_entete();

    return fenetre;
}
