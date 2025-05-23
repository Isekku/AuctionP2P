#ifndef GESTION_CODE_H
#define GESTION_CODE_H

#include <netinet/in.h> 
#include "structures/structures-message.h"

int gestion_message(int *id, uint32_t *isSuperviseur, struct liste_infos **infos, struct liste_encheres **encheres_actifs, int sock_perso_udp, int sock_perso_tcp, struct sockaddr_in6 addr_perso, int sock_liaison, struct sockaddr_in6 addr_liaison, int sock_enchere, struct sockaddr_in6 addr_enchere);

#endif