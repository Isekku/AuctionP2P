#ifndef REJOINDRE_ENCHERE_H
#define REJOINDRE_ENCHERE_H

#include "../include/messages.h"
#include "../include/structures/structures-affichage.h"
#include "../include/structures/structures-fonctions.h"
#include "../include/structures/structures-message.h"

int rejoindre_enchere(int sock_perso, struct sockaddr_in6 addr_perso, struct sockaddr_in6 addr_liaison, struct liste_infos **infos, int *id);
int nouveau_participant(int sock_perso, int id, struct sockaddr_in6 addr_perso, struct sockaddr_in6 nouveau);
int envoi_information_vers_nouveau_pair(int sock_tcp, struct rejoindre_enchere *reponse, struct liste_infos **infos, int *id, struct sockaddr_in6 addr_perso);
int ajouts_nouveau_pair_dans_liste(struct liste_infos **infos, struct info *info_nouv_pair);

#endif