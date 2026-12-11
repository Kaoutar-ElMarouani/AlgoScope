#ifndef ARBRE_H
#define ARBRE_H

#include <stddef.h>

/* Module ARBRES (TP2) : arbres de cles (entier, reel, caractere ou chaine de caracteres).
   Six variantes : ABR simple, AVL, rouge-noir, arbre binaire (sans ordre), arbre n-aire
   (au plus N enfants par noeud) et arbre B+ (ordre 4). Les 5 premieres partagent la meme structure de noeud.
   Une cle est representee par un ENTIER (le numero de sa valeur) : son texte et son ordre s'obtiennent
   avec arbre_cle_texte et arbre_cle_comparer. Ne jamais comparer deux cles avec < ou >.
   Ce module ne contient AUCUN code d'interface : il peut etre teste seul. */

/* Au-dela de ce nombre de noeuds, l'arbre ne tiendrait plus lisiblement a l'ecran */
#define ARBRE_MAX_NOEUDS 100

/* La variante d'arbre */
typedef enum {
    ARBRE_ABR,       /* arbre binaire de recherche simple : aucun reequilibrage */
    ARBRE_AVL,       /* AVL : |hauteur gauche - hauteur droite| <= 1 pour chaque noeud */
    ARBRE_RN,        /* rouge-noir : couleurs + rotations garantissent un arbre equilibre */
    ARBRE_BINAIRE,   /* arbre binaire quelconque : au plus 2 enfants, AUCUN ordre (insertion en largeur) */
    ARBRE_NAIRE,     /* arbre n-aire : un noeud a AU PLUS N enfants (N = a->degre, de 2 a 9), sans ordre.
                        Representation "premier enfant / frere suivant" : gauche = premier enfant,
                        droite = frere suivant, parent = pere */
    ARBRE_BPLUS      /* arbre B+ : plusieurs cles par noeud, toutes les cles sont dans les feuilles,
                        feuilles chainees (structure NoeudB, voir ci-dessous) */
} TypeArbre;

/* Arbre B+ d'ordre 4 : un noeud contient au plus BP_MAX cles (donc BP_MAX + 1 enfants).
   Feuille : au moins BP_MIN_F cles. Noeud interne : au moins BP_MIN_I cle (donc 2 enfants).
   Regle : les cles de enf[i] sont < cles[i], celles de enf[i+1] sont >= cles[i]. */
#define BP_MAX    3
#define BP_MIN_F  2
#define BP_MIN_I  1

/* Arbre n-aire : N = nombre maximal d'enfants par noeud (modifiable avec arbre_definir_degre) */
#define ARBRE_N_MIN    2
#define ARBRE_N_MAX    9
#define ARBRE_N_DEFAUT 3
/* Longueur maximale (en octets) du texte d'une cle de type chaine */
#define ARBRE_TXT_MAX  24

/* Le type des cles : toutes les cles d'un arbre sont du meme type */
typedef enum { DONNEE_ENTIER, DONNEE_REEL, DONNEE_CAR, DONNEE_CHAINE } TypeDonnee;
#define NB_DONNEES 4

typedef struct NoeudB {
    int nb;                              /* nombre de cles */
    int cles[BP_MAX + 1];                /* (une place de plus : debordement avant eclatement) */
    struct NoeudB *enf[BP_MAX + 2];      /* enfants (noeud interne seulement) */
    int feuille;                         /* 1 = feuille */
    struct NoeudB *suivant;              /* feuille suivante (chainage des feuilles) */
} NoeudB;

/* Un noeud de l'arbre.
   - cle    : l'entier stocke
   - gauche : sous-arbre des cles plus PETITES (NULL s'il n'y en a pas)
   - droite : sous-arbre des cles plus GRANDES (NULL s'il n'y en a pas)
   - parent : utilise seulement par l'arbre rouge-noir
   - hauteur: utilise seulement par l'AVL (nombre de niveaux du sous-arbre, feuille = 1)
   - rouge  : utilise seulement par l'arbre rouge-noir (1 = rouge, 0 = noir)
   Un ABR ne contient pas de doublons. */
typedef struct NoeudArbre {
    int cle;
    struct NoeudArbre *gauche;
    struct NoeudArbre *droite;
    struct NoeudArbre *parent;
    int hauteur;
    int rouge;
} NoeudArbre;

/* L'arbre lui-meme.
   - racine    : premier noeud (NULL = arbre vide)
   - taille    : nombre de noeuds
   - type      : la variante (ABR, AVL ou rouge-noir)
   - etapes    : cout de la derniere operation (nombre de noeuds examines)
   - rotations : nombre de rotations faites par la derniere insertion ou suppression
                 (arbre B+ : nombre d'eclatements, fusions et redistributions)
   - bracine   : racine de l'arbre B+ (utilisee seulement par ARBRE_BPLUS ; racine reste NULL alors)
   - taille    : nombre de noeuds (arbre B+ : nombre de CLES) */
typedef struct {
    NoeudB *bracine;
    NoeudArbre *racine;
    int taille;
    TypeArbre type;
    int etapes;
    int rotations;
    TypeDonnee donnee;   /* type des cles : entier, reel, caractere ou chaine */
    int degre;           /* arbre n-aire : nombre maximal d'enfants par noeud (N) */
} Arbre;

/* Les 4 parcours demandes */
typedef enum {
    PARCOURS_PREFIXE,     /* racine, gauche, droite */
    PARCOURS_INFIXE,      /* gauche, racine, droite : cles dans l'ordre croissant */
    PARCOURS_POSTFIXE,    /* gauche, droite, racine */
    PARCOURS_LARGEUR      /* niveau par niveau, de gauche a droite */
} TypeParcours;

/* Creation / destruction (un arbre neuf est un ABR simple) */
Arbre *arbre_creer(void);
void   arbre_vider(Arbre *a);          /* libere tous les noeuds (le type est conserve) */
void   arbre_detruire(Arbre *a);       /* vide puis libere l'arbre */
void   arbre_definir_type(Arbre *a, TypeArbre type);   /* change la variante : l'arbre est vide */
void arbre_definir_donnee(Arbre *a, TypeDonnee d);   /* change le type des cles : l'arbre est vide */
void arbre_definir_degre(Arbre *a, int n);           /* change N (arbre n-aire, 2 a 9) : l'arbre est vide */

/* Cles. arbre_cle_depuis_texte lit une cle du type de l'arbre : 1 = ok (*id = la cle), 0 = texte invalide
   pour ce type, -1 = memoire. arbre_cle_texte donne le texte a afficher. arbre_cle_comparer : <0, 0 ou >0. */
int         arbre_cle_depuis_texte(const Arbre *a, const char *texte, int *id);
const char *arbre_cle_texte(int cle);
int         arbre_cle_comparer(int x, int y);

/* Remplissage.
   arbre_remplir_texte : 0 ok, 1 saisie invalide, 2 trop de valeurs (> 100), 3 memoire.
   *doublons (peut etre NULL) = nombre de valeurs ignorees car deja presentes. */
int  arbre_remplir_texte(Arbre *a, const char *texte, int *doublons);
void arbre_remplir_alea(Arbre *a, int n);            /* n cles distinctes (entiers 0-99, reels, lettres ou mots) */

/* Insertion dans un arbre N-AIRE sous le noeud de cle 'parent' (les autres types ignorent 'parent').
   Retour comme arbre_inserer, plus -3 = parent absent, -4 = parent deja plein (N enfants).
   Avec arbre_inserer sur un arbre n-aire, la cle est placee sous le premier noeud (en largeur)
   qui a moins de N enfants. */
int arbre_inserer_sous(Arbre *a, int cle, int parent);

/* Insertion : 1 = ok, 0 = cle deja presente, -1 = memoire, -2 = arbre plein.
   AVL et rouge-noir se reequilibrent tout seuls (a->rotations = nombre de rotations). */
int arbre_inserer(Arbre *a, int cle);

/* Recherche : renvoie 1 si la cle existe, 0 sinon.
   chemin[0..*nb-1] = les cles rencontrees depuis la racine (le chemin suivi).
   arbre_chemin ne touche pas a a->etapes, arbre_rechercher y met *nb. */
int arbre_chemin(const Arbre *a, int cle, int *chemin, int max, int *nb);
int arbre_rechercher(Arbre *a, int cle, int *chemin, int max, int *nb);

/* Suppression : renvoie 0 = cle absente, sinon le cas traite :
     1 = feuille
     2 = noeud avec un seul enfant (remplace par cet enfant)
     3 = noeud avec deux enfants (remplace par son successeur infixe,
         c'est-a-dire le plus petit noeud du sous-arbre droit ; sa cle est mise dans *successeur)
     4 = arbre B+ : cle retiree de sa feuille (redistribution ou fusion si la feuille devient trop vide)
     5 = (inutilise)
     6 = arbre binaire ou n-aire : le noeud est remplace par le DERNIER noeud en largeur (sa cle est dans *successeur) ;
         dans l'arbre n-aire un noeud ne depasse ainsi jamais N enfants
   AVL, rouge-noir et B+ se reequilibrent ensuite. */
int arbre_supprimer(Arbre *a, int cle, int *successeur);

/* Modification : remplace la cle 'ancienne' par 'nouvelle'. 1 = ok, 0 = ancienne absente, -2 = nouvelle deja presente,
   -1 = memoire. Arbre ordonne (ABR, AVL, rouge-noir, B+) : suppression puis insertion ; arbre binaire ou n-aire : la cle
   est changee sur place. */
int arbre_modifier(Arbre *a, int ancienne, int nouvelle);

/* Transforme un arbre n-aire en arbre binaire (representation premier enfant = gauche, frere suivant = droite) :
   les noeuds restent les memes, l'arbre devient de type ARBRE_BINAIRE. Retour 1 = ok, 0 = l'arbre n'est pas n-aire. */
int arbre_transformer_binaire(Arbre *a);

/* Parcours : ecrit les cles dans out (max valeurs), renvoie leur nombre.
   a->etapes = nombre de noeuds visites. */
int arbre_parcours(Arbre *a, TypeParcours type, int *out, int max);

/* Tri : un ABR est deja trie, il suffit de le lire dans le bon ordre.
   (ABR, AVL, rouge-noir : lecture de l'arbre ; arbre binaire et n-aire : on collecte les cles puis on les
    trie ; arbre B+ : on suit les feuilles chainees)
   croissant = 1 : parcours infixe (gauche, racine, droite)  -> cles de la plus petite a la plus grande
   croissant = 0 : parcours infixe inverse (droite, racine, gauche) -> de la plus grande a la plus petite
   Ecrit les cles dans out (max valeurs), renvoie leur nombre. a->etapes = nombre de noeuds visites. */
int arbre_trier(Arbre *a, int croissant, int *out, int max);

/* Informations. La hauteur est le nombre de NIVEAUX : arbre vide = 0, racine seule = 1. */
int arbre_hauteur(const Arbre *a);
int arbre_nb_feuilles(const Arbre *a);
int arbre_est_abr(const Arbre *a);       /* verification : 1 si l'ordre gauche < cle < droite est respecte */
int arbre_verifier(const Arbre *a);      /* verification complete : ordre + regles propres a la variante
                                            (AVL : equilibres et hauteurs ; rouge-noir : couleurs et parents) */

#endif
