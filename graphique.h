#ifndef GRAPHIQUE_H
#define GRAPHIQUE_H

#include <cairo.h>
#include "mesure.h"
#include "tri.h"
#include "liste.h"
#include "arbre.h"
#include "graphe.h"

/* Dessine les courbes dans le contexte cairo 'cr' (taille largeur x hauteur).
   noms[algo] = nom affiche dans la legende. elog = 1 pour l'echelle logarithmique. */
void graphique_dessiner(cairo_t *cr, int largeur, int hauteur,
                        const Resultat *res, int nb, int elog,
                        const char *titre, const char *axe_x, const char *axe_y,
                        const char *const *noms);

/* Meme dessin, enregistre dans une image PNG (retour 1 si ok) */
int graphique_exporter_png(const char *fichier,
                           const Resultat *res, int nb, int elog,
                           const char *titre, const char *axe_x, const char *axe_y,
                           const char *const *noms);

/* Dessine une liste chainee : des cases reliees par des fleches.
   - vals / nvals : valeurs a dessiner (copie de la liste), total : taille reelle
   - type         : simple, double (fleches dans les 2 sens) ou circulaire (retour vers la tete)
   - surligne     : position a mettre en orange (-1 = aucune)
   - txt_plus     : texte affiche si la liste est trop longue pour tenir a l'ecran */
void liste_dessiner(cairo_t *cr, int largeur, int hauteur,
                    const int *vals, int nvals, int total,
                    TypeListe type, int surligne,
                    const char *txt_tete, const char *txt_queue,
                    const char *txt_vide, const char *txt_plus);

/* Dessine un arbre binaire de recherche : des noeuds ronds avec la cle, relies a leurs enfants.
   - chemin / nchemin : cles du chemin suivi par une recherche (nchemin = 0 : pas de chemin)
   - trouve           : 1 = la cle cherchee est le dernier noeud du chemin (vert), 0 = absente (orange)
   - visite / nvisite : cles dans l'ordre d'un parcours : on affiche 1, 2, 3... a cote des noeuds
   - txt_vide         : texte affiche si l'arbre est vide */
void arbre_dessiner(cairo_t *cr, int largeur, int hauteur, const Arbre *a,
                    const int *chemin, int nchemin, int trouve,
                    const int *visite, int nvisite, const char *txt_vide);

/* Dessine les noeuds de l'arbre comme un arbre n-aire (premier enfant / frere suivant), quel que soit son type :
   montre l'arbre n-aire d'origine a cote de l'arbre binaire obtenu. */
void arbre_dessiner_naire(cairo_t *cr, int largeur, int hauteur, const Arbre *a);

/* Dessine un graphe : sommets sur un cercle, aretes avec leur poids (fleches si oriente).
   - chemin / nchemin : sommets du chemin minimum, dessine en vert (nchemin = 0 : aucun)
   - dist / src       : distances depuis le sommet src, ecrites sous chaque sommet (dist = NULL : rien)
   - txt_vide         : texte affiche si le graphe est vide */
void graphe_dessiner(cairo_t *cr, int largeur, int hauteur, const Graphe *g,
                     const int *chemin, int nchemin, const double *dist, int src,
                     const char *txt_vide);

/* Icone d'un module pour la page d'accueil (0 tableau, 1 liste, 2 arbre, 3 graphe) */
void icone_dessiner(cairo_t *cr, int type, int largeur, int hauteur);

#endif
