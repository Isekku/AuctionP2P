#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h> 
#include <sys/time.h>  
#include <unistd.h>   
#include "../include/consensus/supervise.h"
#include "../include/consensus/superviseur.h"

#include "../include/messages.h"
#include "../include/gestion_envoi_message.h"

#include "../include/rejoindre-enchere/nouveau-pair.h"
#include "../include/rejoindre-enchere/pair-deja-present.h"

#include "../include/suppression-enchere/pair-encore-present.h"
#include "../include/suppression-enchere/pair-quittant.h"

#include "../include/finalisation-enchere/superviseur-warning.h"

#include "../include/deroulement-enchere/participant-enchere.h"
#include "../include/deroulement-enchere/superviseur-enchere.h"

#include "../include/structures/structures-affichage.h"
#include "../include/structures/structures-fonctions.h"
#include "../include/structures/structures-message.h"

#define BUFSIZE 1024

#include <signal.h>

volatile sig_atomic_t stop = 0;

void sigint_handler(int sig) {
    (void)sig;  // suppress unused param warning
    stop = 1;
}

/**
 * Fonction permettant de comparer deux struct sockaddr_in6 et renvoie 1 s'ils sont égaux.
 */
int compare_sockaddr_in6(struct sockaddr_in6 *addr1, struct sockaddr_in6 *addr2) {
    if (memcmp(&addr1->sin6_addr, &addr2->sin6_addr, sizeof(struct in6_addr)) != 0) {
        return 0; 
    }

    if (addr1->sin6_port != addr2->sin6_port) {
        return 0;
    }

    return 1;
}

void affiche_etat_courant(int id, struct liste_infos *infos){
    puts("Affichage état courant :");
    printf("ID : %d\n", id);
    puts("Liste Infos :");
    afficher_liste_infos(infos);
}

void affiche_enchere_courant(struct liste_encheres *enchere_actif){
    puts("Affichage liste_enchere");
    afficher_liste_enchere(enchere_actif);
}

int gestion_message(int *id, struct liste_infos **infos, struct liste_encheres **encheres_actifs, int sock_perso_udp, int sock_perso_tcp, struct sockaddr_in6 addr_perso, int sock_liaison, struct sockaddr_in6 addr_liaison, int sock_enchere, struct sockaddr_in6 addr_enchere){
    struct info info_perso = {0};
    info_perso.id = *id;
    info_perso.ip = addr_perso.sin6_addr;
    info_perso.port = htons(addr_perso.sin6_port);
    strncpy(info_perso.cle, "Les sanglots longs des violons de l'automnes blessent mon coeur d'une longueur monotone tout suffoquant blemme quand sonne l'heure je me souviens des jours anciens et je pleures :(", KEY_SIZE);
    info_perso.cle[KEY_SIZE] = '\0';
    
    add_suivant_liste_infos(infos, &info_perso);
    affiche_enchere_courant(*encheres_actifs);

    struct message *reponse = NULL;

    fd_set initial, tempfds;
    FD_ZERO(&initial);
    
    FD_SET(STDIN_FILENO, &initial);
    FD_SET(sock_perso_tcp, &initial);
    FD_SET(sock_perso_udp, &initial);
    FD_SET(sock_liaison, &initial);
    FD_SET(sock_enchere, &initial);

    int max = sock_perso_tcp;
    if (sock_perso_udp > max) max = sock_perso_udp;
    if (sock_liaison > max) max = sock_liaison;
    if (sock_enchere > max) max = sock_enchere;

    tempfds = initial;

    int compte_warning = 0;
    int isSuperviseur = 0;

    char buffer[1024];
    int cur_size = 0;

    uint32_t numvSupervise = 0;
    int cpt = 0;

    struct timeval *delai_temp = NULL;
    
    signal(SIGINT, sigint_handler);
    while(!stop){
        tempfds = initial;
        affiche_etat_courant(*id, *infos);
        affiche_enchere_courant(*encheres_actifs);
        puts("Je vérifie si on m'a envoyé un message...");
        printf("Sockets surveillées: perso_udp=%d, perso_tcp=%d, liaison=%d, enchere=%d, max=%d\n", 
        sock_perso_udp, sock_perso_tcp, sock_liaison, sock_enchere, max);

// Juste avant le select
        printf("FD_ISSET avant select: ");
        printf("FD_ISSET avant select: ");
            for(int i = 0; i <= max; i++) {
            if(FD_ISSET(i, &tempfds)) printf("%d ", i);
                }
            printf("\n");

        int ready = select(max + 1, &tempfds, NULL, NULL, NULL);
        if(ready == -1) goto error;
        else if(ready == 0) {
            if(compte_warning == 1){
                if(envoi_fin_enchere(sock_perso_udp, addr_enchere, numvSupervise, encheres_actifs) < 0){
                    goto error;
                }
                compte_warning = 0;
                isSuperviseur = 0;
                delai_temp = NULL;
            }
            else {
                if(envoi_warning(sock_perso_udp, addr_enchere, *id, numvSupervise, *encheres_actifs) < 0){
                    goto error; 
                }
                compte_warning++;

                delai_temp->tv_sec = 30;
                delai_temp->tv_usec = 0;
            }
        } //TODO : Gérer peut être ce cas avec un protocole à suivre

        for(int sock = 0; sock < max+1; sock++){
            if(FD_ISSET(sock, &tempfds)){
                printf("Activité détectée sur socket %d", sock);
                if(sock == sock_liaison) printf(" (socket liaison multicast)");
                else if(sock == sock_perso_udp) printf(" (socket perso UDP)");
                else if(sock == sock_perso_tcp) printf(" (socket perso TCP)");
                else if(sock == sock_enchere) printf(" (socket enchère)");
                printf("\n");
                int recvlength;
                uint8_t mess_recv[BUFSIZE];
                struct sockaddr_in6 addr_pair = {0};
                socklen_t addr_pair_len = sizeof(addr_pair);

                if(sock == STDIN_FILENO){
                    int n;
                    if( (n = read(STDIN_FILENO, buffer+cur_size, BUFSIZE - cur_size - 1)) < 0){
                        perror("Erreur lors de l'écoute sur le terminal");
                        goto error;
                    }
                    for(int i = cur_size; i < cur_size+n; i++){
                        if(buffer[i] == '\n'){
                            buffer[i] = '\0';
                            int res = gestion_commande_terminal(buffer, sock_perso_udp, addr_enchere, *id, &numvSupervise, &isSuperviseur, &cpt, encheres_actifs, &delai_temp);
                            if(res == -1) fprintf(stderr, "Commande non valide.\n");
                            else if(res == 2){
                                goto cleanup;
                            }
                            cur_size = 0;
                            break;
                        }
                        else cur_size += n;
                    }
                    continue;
                }

                int sock_pair; //Cas TCP

                printf("Message détecté de la socket %d !\n", sock);

                if(sock == sock_perso_tcp){
                    sock_pair = accept(sock, NULL, NULL);
                    if(recv(sock_pair, mess_recv, BUFSIZE, 0) < 0){
                        perror("Erreur lors de la réception du message sur socket TCP");
                        goto error;
                    }
                }
                else {
                    recvlength = recvfrom(sock, mess_recv, BUFSIZE, 0,(struct sockaddr *) &addr_pair, &addr_pair_len);
                    printf("Reçu %d octets de ", recvlength);
                    if( recvlength< 0){
                        perror("Erreur lors de la réception du message sur les socket UDP");
                        goto error;
                    }
                }
                
                reponse = reseau_to_structure(mess_recv);

                if(reponse->code != 9 && compare_sockaddr_in6(&addr_perso, &addr_pair) == 1){
                    puts("Ah merde, c'est moi...");
                    continue;
                }

                printf("Il s'agit d'un message de code %d\n", reponse->code);

                switch(reponse->code){
                    case 1: break;
                    case 2: {
                        printf("j'ai recu un code 2 !");
                        printf("Contenu brut du message (%d octets) :\n",recvlength);
                        for(int i = 0; i < recvlength; i++) {
                            printf("%02x ", mess_recv[i]);
                            if((i + 1) % 16 == 0) printf("\n"); // Nouvelle ligne tous les 16 octets
                        }
                        printf("\n");
                        break;
                    }
                    case 3: {
                        if((nouveau_participant(sock_perso_udp, *id, addr_perso, addr_pair)) == -1) goto error;
                        else break;
                    }
                    case 4: break; //C'est le message des autres pairs lorsqu'on voulait rejoindre l'enchère. Donc on ignore
                    case 5: {
                        if((envoi_information_vers_nouveau_pair(sock_pair, reponse->message->rejoindre_enchere, infos, id, addr_enchere)) == -1) goto error;
                        else break;
                    }
                    case 50: {
                        printf("La réception de ce message hors contexte n'est pas possible (code : %d)\n", reponse->code);
                        goto error;
                    }
                    case 51: {
                        printf("La réception de ce message hors contexte n'est pas possible (code : %d)\n", reponse->code);
                        goto error;
                    }
                    case 6: {
                        if((ajouts_nouveau_pair_dans_liste(infos, reponse->message->rejoindre_enchere->info)) == -1) goto error;
                        else break;
                    }
                    case 7: {
                        printf("La réception de ce message hors contexte n'est pas possible (code : %d)\n", reponse->code);
                        goto error;
                    }
                    case 8: {
                        supervise_consensus(*id,sock_perso_udp,&addr_pair,mess_recv,recvlength);
                        if(mise_en_place_enchere(encheres_actifs, reponse->message->enchere) == -1) goto error;
                        else break;
                    }
                    case 9: {
                        supervise_consensus(*id,sock_perso_udp,&addr_pair,mess_recv,recvlength);
                        if(isSuperviseur && numvSupervise == reponse->message->enchere->numero){
                            verifier_validite_nouveau_prix(sock_perso_udp, addr_enchere, encheres_actifs, reponse->message->enchere);
                            compte_warning = 0;
                        }
                        else break; 
                    }
                    case 10: {
                        supervise_consensus(*id,sock_perso_udp,&addr_pair,mess_recv,recvlength);
                        if(mise_a_jour_enchere(encheres_actifs, reponse->message->enchere) == -1) goto error;
                        else break;
                    }
                    case 11: {
                        supervise_consensus(*id,sock_perso_udp,&addr_pair,mess_recv,recvlength);
                        puts("Bon, j'ai reçu un warning du superviseur... Je devrais peut être miser encore juste au cas où...");
                        break;
                    }
                    case 12: {
                        supervise_consensus(*id,sock_perso_udp,&addr_pair,mess_recv,recvlength);
                        remove_suivant_liste_encheres(encheres_actifs, reponse->message->enchere->numero);
                        puts("Bah c'est bon j'ai enlevé l'enchère de mon truc");
                        break;
                    }
                    case 13: {
                        supervise_consensus(*id,sock_perso_udp,&addr_pair,mess_recv,recvlength);
                        puts("Au revoir la pair !");
                        retirer_pair_liste(infos, encheres_actifs, reponse->message->enchere);
                        break;
                    }
                    case 14: {
                        supervise_consensus(*id,sock_perso_udp,&addr_pair,mess_recv,recvlength);
                        puts("Le pair à refusé le message car concurrence");
                        break;
                    }
                    case 15: {
                        supervise_consensus(*id,sock_perso_udp,&addr_pair,mess_recv,recvlength);
                        puts("Le pair à refusé le message mais je l'ajoute quand même à la liste au cas où y'a un gars qui quitte t'as capté");
                        change_prix_liste_encheres(encheres_actifs, reponse->message->enchere->numero, reponse->message->enchere->prix, reponse->message->enchere->id);
                        break;
                    }
                    case 16: {
                        supervise_consensus(*id,sock_perso_udp,&addr_pair,mess_recv,recvlength);
                        break;
                    };
                    case 17: {
                        supervise_consensus(*id,sock_perso_udp,&addr_pair,mess_recv,recvlength);
                        break;
                    };
                    case 18: {
                        printf("Message code 18 reçu ! ID superviseur : %d, Nombre de pairs: %d\n", reponse->message->enchere->id, reponse->message->enchere->numero);
                        supervise_consensus(*id,sock_perso_udp,&addr_pair,mess_recv,recvlength);
                        break;
                    };
                    case 20: {
                        break;
                    }
                }
            }
        }

        tempfds = initial;
        if(delai_temp != NULL){
            delai_temp->tv_sec = 30;
            delai_temp->tv_usec = 0;
        }
    }

    if(infos != NULL && *infos != NULL) free_liste_infos(*infos);
    if(reponse != NULL) free_message(reponse);
    close(sock_perso_tcp);
    close(sock_perso_udp);
    close(sock_liaison);
    close(sock_enchere);

    return 0;

    error:
        if(infos != NULL && *infos != NULL) free_liste_infos(*infos);
        if(reponse != NULL) free_message(reponse);
        close(sock_perso_tcp);
        close(sock_perso_udp);
        close(sock_liaison);
        close(sock_enchere);
        return -1;

    cleanup:
        if(infos != NULL && *infos != NULL) free_liste_infos(*infos);
        if(reponse != NULL) free_message(reponse);
        close(sock_perso_tcp);
        close(sock_perso_udp);
        close(sock_liaison);
        close(sock_enchere);
        return 1;
}