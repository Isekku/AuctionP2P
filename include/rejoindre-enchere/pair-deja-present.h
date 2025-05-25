#ifndef PAIR_DEJA_PRESENT
#define PAIR_DEJA_PRESENT

#include "structures/structures-message.h"


/**
 * Informe un nouveau participant de l'identité et des informations du participant courant.
 * 
 * Cette fonction crée un message de code 4 contenant l'identifiant et l'adresse
 * du participant courant, puis l'envoie en UDP au nouveau participant.
 * 
 * @param sock_perso  Socket UDP utilisée pour envoyer le message.
 * @param id          Identifiant unique du participant courant.
 * @param addr_perso  Adresse IPv6 et port du participant courant.
 * @param nouveau     Adresse IPv6 et port du nouveau participant à notifier.
 * 
 * @return 1 en cas de succès, -1 en cas d'erreur lors de l'envoi.
 */
int nouveau_participant(int sock_perso, int id, struct sockaddr_in6 addr_perso, struct sockaddr_in6 nouveau);

/**
 * Gère l’intégration d’un nouveau pair dans le réseau d’enchère.
 * 
 * Cette fonction vérifie l’unicité de l’identifiant reçu du nouveau pair. Si l’identifiant est déjà pris,
 * elle en génère un nouveau et l’envoie au pair. Elle informe ensuite tous les pairs déjà présents de 
 * l’arrivée du nouveau pair en leur transmettant ses informations via TCP.
 * 
 * Ensuite, elle envoie au nouveau pair la liste complète des autres pairs présents dans le réseau.
 * Enfin, elle ajoute le nouveau pair à la liste locale des pairs connus.
 * 
 * @param sock_pair  Socket TCP ouverte vers le nouveau pair.
 * @param reponse    Structure contenant les informations du nouveau pair.
 * @param infos      Pointeur vers la liste des informations des pairs connus.
 * @param id         Pointeur vers l’identifiant local du participant.
 * @param addr_enchere Adresse du groupe d’enchère multicast.
 * 
 * @return  1 en cas de succès, -1 en cas d’erreur (création/envoi/connexion).
 */
int envoi_information_vers_nouveau_pair(int sock_pair, struct rejoindre_enchere *reponse, struct liste_infos **infos, int *id, struct sockaddr_in6 addr_perso);

/**
 * Ajoute un nouveau pair à la liste chaînée.
 * 
 * @param infos Pointeur vers la liste des pairs.
 * @param info_nouv_pair Infos du nouveau pair à ajouter.
 * 
 * @return 1 si l'ajout réussit, -1 en cas d'erreur.
 */
int ajouts_nouveau_pair_dans_liste(struct liste_infos **infos, struct info *info_nouv_pair);

#endif