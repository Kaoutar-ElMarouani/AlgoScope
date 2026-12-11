#ifndef INTERFACE_H
#define INTERFACE_H

#include <gtk/gtk.h>

/* Construit la fenetre principale (une seule fenetre, plusieurs panneaux) */
GtkWidget *interface_creer(void);

/* Libere la memoire (liste chainee) a la fermeture du programme */
void interface_liberer(void);

#endif
