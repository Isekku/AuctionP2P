#ifndef NOUVEAU_PAIR_H
#define NOUVEAU_PAIR_H

#include "structures/structures-message.h"


/**
 * Établit une connexion TCP vers un pair existant pour s'identifier et récupérer la liste des pairs.
 * Initialise également une socket UDP multicast pour recevoir les enchères.
 * 
 * @param id Pointeur vers l'identifiant souhaité, peut être modifié si refusé.
 * @param key Clé utilisée pour l'authentification.
 * @param info_pair Informations du pair distant (IP et port).
 * @param addr_perso Adresse locale utilisée dans le message d'identification.
 * @param info_pairs_liste Pointeur vers la liste des pairs connectés (mise à jour par la fonction).
 * @param sock_enchere Pointeur vers la socket UDP multicast créée.
 * @param addr_enchere Pointeur vers l'adresse IPv6 et port multicast configurés.
 * 
 * @return 1 en cas de succès, -1 sinon.
 */
int connexion_vers_client_present(int *id, char* key, struct info *info_pair, struct sockaddr_in6 addr_perso, struct liste_infos **info_pairs_liste, int *sock_enchere, struct sockaddr_in6 *addr_enchere, char *interface);

/**
 * Reçoit un message UDP contenant les informations d’un pair.
 * Si le message a le bon code, établit une connexion TCP avec ce pair
 * pour s’identifier, récupérer la liste des pairs, et configurer la socket enchère multicast.
 * 
 * @param sock Socket UDP utilisée pour recevoir les messages.
 * @param id Pointeur vers l’identifiant local (peut être modifié).
 * @param key Clé locale utilisée pour l’authentification.
 * @param addr_perso Adresse locale utilisée lors de la connexion.
 * @param infos Pointeur vers la liste des pairs connus (mise à jour par la fonction).
 * @param sock_enchere Pointeur vers la socket multicast créée (mise à jour par la fonction).
 * @param addr_enchere Pointeur vers l’adresse multicast configurée (mise à jour par la fonction).
 * 
 * @return 1 en cas de succès, -1 en cas d’erreur ou de message inattendu.
 */
int reception_info(int sock, int *id, char *key, struct sockaddr_in6 addr_perso, struct liste_infos **infos, int *sock_enchere, struct sockaddr_in6 *addr_enchere, char *interface);

/**
 * Tente de rejoindre une enchère en envoyant une requête de code 3 via UDP.
 * Attends la réponse pendant plusieurs essais avec un timeout.
 * Si une réponse valide est reçue, traite les informations reçues.
 * Sinon, initialise un nouveau système d’enchère en créant une socket multicast.
 * 
 * @param sock_perso Socket UDP utilisée pour envoyer la requête et recevoir les réponses.
 * @param addr_perso Adresse locale utilisée lors des communications.
 * @param addr_liaison Adresse du serveur ou pair auquel envoyer la requête.
 * @param infos Pointeur vers la liste des pairs connus (mise à jour par la fonction).
 * @param id Pointeur vers l’identifiant local (peut être modifié).
 * @param sock_enchere Pointeur vers la socket multicast créée (mise à jour par la fonction).
 * @param addr_enchere Pointeur vers l’adresse multicast configurée (mise à jour par la fonction).
 * @param interface L'interface utilisé.
 * 
 * @return  1 si la connexion à une enchère existante a réussi,
 *          2 si un nouveau système d’enchère a été créé,
 *         -1 en cas d’erreur.
 */
int rejoindre_enchere(int sock_perso, struct sockaddr_in6 addr_perso, struct sockaddr_in6 addr_liaison, struct liste_infos **infos, int *id, int *sock_enchere, struct sockaddr_in6 *addr_enchere, char *interface);

#endif