#ifndef LISTE_H
#define LISTE_H

#include <stddef.h>

/* Les 3 types de listes demandes dans le TP2 */
typedef enum { LISTE_SIMPLE, LISTE_DOUBLE, LISTE_CIRCULAIRE } TypeListe;

/* Un noeud de la liste.
   - valeur    : l'entier stocke
   - suivant   : noeud suivant (NULL a la fin, sauf pour la liste circulaire
                 ou le dernier noeud pointe vers la tete)
   - precedent : noeud precedent (utilise seulement par la liste doublement chainee) */
typedef struct Noeud {
    int valeur;
    struct Noeud *suivant;
    struct Noeud *precedent;
} Noeud;

/* La liste elle-meme.
   - tete   : premier noeud
   - queue  : dernier noeud (on le garde pour inserer a la fin en O(1))
   - taille : nombre d'elements
   - etapes : cout de la derniere operation (nombre de noeuds parcourus) */
typedef struct {
    TypeListe type;
    Noeud *tete;
    Noeud *queue;
    int taille;
    int etapes;
} Liste;

/* Creation / destruction */
Liste *liste_creer(TypeListe type);
void   liste_vider(Liste *l);          /* libere tous les noeuds */
void   liste_detruire(Liste *l);       /* vide puis libere la liste */
Liste *liste_changer_type(Liste *l, TypeListe type);  /* garde les valeurs */

/* Remplissage */
int  liste_remplir_texte(Liste *l, const char *texte);  /* 0 ok, 1 invalide, 2 trop de valeurs, 3 memoire */
void liste_remplir_alea(Liste *l, int n);

/* Insertion : retour 1 = ok, 0 = position invalide, -1 = memoire */
int liste_inserer_debut(Liste *l, int valeur);
int liste_inserer_fin(Liste *l, int valeur);
int liste_inserer_position(Liste *l, int position, int valeur);

/* Suppression : retour 1 = supprime, 0 = valeur absente ou position invalide */
int liste_supprimer_valeur(Liste *l, int valeur);
int liste_supprimer_position(Liste *l, int position);

/* Recherche : renvoie la position (a partir de 0) ou -1 si absente */
int liste_rechercher(Liste *l, int valeur);

/* Tri de la liste : on echange les valeurs des noeuds (les liens ne changent pas).
   Apres le tri, l->etapes = nombre de comparaisons effectuees. */
typedef enum { LISTE_TRI_SELECTION, LISTE_TRI_INSERTION, LISTE_TRI_BULLES } MethodeTriListe;
void liste_trier(Liste *l, MethodeTriListe methode, int croissant);
int  liste_est_triee(const Liste *l, int croissant);

/* Parcours */
int  liste_vers_tableau(const Liste *l, int *tab, int max);   /* copie les valeurs, renvoie le nombre copie */
void liste_parcours_texte(Liste *l, int inverse, char *buf, size_t taille);

#endif
