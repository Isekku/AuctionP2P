#ifndef DISPARITION_SUPERVISEUR_H
#define DISPARITION_SUPERVISEUR_H

#include "structures/structures-message.h"

int disparition_superviseur(int sock_perso, int sock_enchere, struct sockaddr_in6 addr_enchere, int id, uint32_t numv, struct liste_infos *infos, int code);

#endif