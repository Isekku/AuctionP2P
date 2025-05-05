#ifndef REJOINDRE_ENCHERE_H
#define REJOINDRE_ENCHERE_H

#include "../include/messages.h"
#include "../include/structures/structures-affichage.h"
#include "../include/structures/structures-fonctions.h"
#include "../include/structures/structures-message.h"

int rejoindre_enchere(int sockfd_send, int sockfd_recv, struct sockaddr_in6 addr_liaison, struct liste_infos **infos, int *id);
int nouveau_participant(int sockfd_send, int sockfd_recv, int id, struct sockaddr_in6 addr_perso, struct sockaddr_in6 addr_nouv);

#endif