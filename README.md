# AlgoScope

Comparaison experimentale des algorithmes de tri (selection, insertion, bulles,
fusion, Shell, rapide) et visualisation de structures de donnees (listes chainees,
arbres) avec une interface graphique GTK3 en une seule fenetre.
Structures de Donnees Avancees - FST Casablanca (TP1 : tris, TP2 : listes et arbres).

## Fonctionnalites
- Page d'accueil (Tableau, Liste chainee, Arbre, Graphe) et menu a trois traits pour changer de module, dans une seule fenetre (le module Graphe est encore en construction)
- Interface en francais, anglais et arabe (mode sombre disponible)

### Module Tableau (TP1)
- Barre d'actions : Generer, Saisir, Algorithme, Trier, Comparer, Courbes, Reinitialiser ; le tableau genere reste affiche, et avec Courbes on voit aussi les mesures et les courbes
- Generation de tableaux (int, float, char, double) : aleatoire, deja trie, decroissant
- Saisie manuelle de petits tableaux (10 a 30 valeurs)
- Mesure du temps moyen de chaque tri (sur plusieurs repetitions)
- Courbes (echelle lineaire ou logarithmique), tableau des mesures, aide
- Export CSV et image PNG

### Module Liste (TP2)
- Listes simplement chainees, doublement chainees et circulaires
- Etapes : creer, inserer, supprimer, rechercher, parcourir, trier (selection, insertion, bulles ; croissant ou decroissant), vider

### Module Arbre (TP2)
- Trois variantes au choix : arbre binaire de recherche (ABR) simple, AVL et rouge-noir
  (l'arbre est vide quand on change de variante)
- Etapes :
  1. Construire : saisie de cles entieres separees par des espaces, ou arbre aleatoire
  2. Inserer une cle (le chemin suivi est surligne)
  3. Supprimer une cle (le message indique le cas : feuille, un enfant, deux enfants)
  4. Rechercher une cle (chemin vert si trouvee, orange si absente)
  5. Parcours : prefixe, infixe, postfixe, en largeur (ordre de visite numerote sur l'arbre)
  6. Trier : croissant (parcours infixe) ou decroissant (parcours infixe inverse),
     les cles triees s'affichent sous l'arbre
- Pour l'AVL et le rouge-noir : nombre de rotations affiche apres chaque operation ;
  facteur d'equilibre (AVL) et couleurs (rouge-noir) dessines sur les noeuds
- Statistiques : nombre de noeuds, hauteur (en niveaux), nombre de feuilles, cout de la derniere operation
- Limite : 100 noeuds au maximum (pour rester lisible a l'ecran) ; pas de doublons

## Organisation du code
| Fichier | Role |
|---|---|
| `tableau.c/.h` | generation, copie et lecture des tableaux |
| `tri.c/.h` | les 6 algorithmes de tri |
| `mesure.c/.h` | chronometre et export CSV |
| `langue.c/.h`, `textes.def` | les 3 langues (toutes les phrases sont dans `textes.def`) |
| `graphique.c/.h` | dessin des courbes, des listes et des arbres (cairo) |
| `interface.c/.h` | la fenetre GTK : accueil, pages Tableau, Liste et Arbre |
| `liste.c/.h` | listes chainees (simple, double, circulaire) et leur tri : logique sans interface |
| `arbre.c/.h` | arbres ABR, AVL et rouge-noir, parcours et tri : logique sans interface |
| `principal.c` | point d'entree |
| `theme.css` | couleurs et style |

Les modules `liste` et `arbre` ne contiennent aucun code d'interface : on peut les tester seuls.

## Compilation (Windows, MSYS2 MinGW64)
```
gcc *.c -o algoscope.exe `pkg-config --cflags --libs gtk+-3.0` -lm
./algoscope.exe
```
Lancer le programme depuis le dossier du projet (pour trouver `theme.css`).
Avec Code::Blocks : ouvrir `AlgoScope.cbp`.

## Ajouter une phrase ou une langue
Ajouter une ligne `X(T_IDENTIFIANT, "francais", "english", "arabe")` dans `textes.def`.
Attention : certains groupes de lignes doivent rester dans le meme ordre (voir le commentaire
en haut de la partie "Interface a etapes" de `textes.def`).
