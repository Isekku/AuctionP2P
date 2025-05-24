#ifndef GESTION_ENVOI_MESSAGE_H
#define GESTION_ENVOI_MESSAGE_H

#include <netinet/in.h> 
#include "structures/structures-message.h"

int gestion_commande_terminal(char *buffer, int sock_perso_udp, struct sockaddr_in6 addr_enchere, int id, uint32_t *numvSupervise, int *isSuperviseur, int *cpt, struct liste_encheres **encheres_actifs, struct timeval **delai, struct liste_infos *infos);

#endif