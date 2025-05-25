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
#include <net/if.h>

#include "consensus/superviseur.h"

#include "gestion_code.h"

#include "structures/structures-message.h"
#include "messages.h"
#include "structures/structures-fonctions.h"

#define TIMEOUT 5
#define MAXBUF 1024

char *strdup(const char *src) {
    char *copy = malloc(strlen(src) + 1);
    if (copy != NULL) {
        strcpy(copy, src);
    }
    return copy;
}

uint8_t * validation(uint8_t *buf, struct liste_pairs **pairs){
    printf("on valide\n");
    struct message * mess = reseau_to_structure(buf);
    if(mess==NULL){
        perror("Erreur de structuration du message");
        goto error;
    }else{
        if(mess->code!=1){
            perror("Le message n'est pas de Code 1");
            goto error;
        }
        else {
            struct consensus *reponse = mess->message->consensus;
            uint16_t idPair = reponse->pair->id;
            
            // IMPORTANT: Copier la signature avant de libérer le message
            char *sigPair_copy = strdup(reponse->pair->sig);
            if(sigPair_copy == NULL) {
                perror("Erreur allocation signature");
                goto error;
            }

            // Maintenant on peut ajouter la copie à la liste
            add_suivant_liste_pairs(pairs, idPair, sigPair_copy);
            
            // Et libérer notre copie locale après l'ajout
            free(sigPair_copy);
            
            printf("Le message de code 1: %s de l'id: %d\n", buf, idPair);
            
            // Libérer le message maintenant
            free_message(mess);
        }
    }

    return buf;

error:
    if(mess != NULL) free_message(mess);
    return NULL;
}



int superviseur_en_attente(int socketUdp, struct liste_pairs **pairs, struct liste_infos *infos){

    char buf[MAXBUF];

    printf("SocketUdp après : %d \n",socketUdp);

    

    struct timeval timeout;
    timeout.tv_sec = TIMEOUT;
    timeout.tv_usec = 0;

    fd_set lecture, templecture = {0};
    FD_ZERO(&lecture);
    FD_SET(socketUdp,&lecture);

    templecture = lecture;
    int cpt = 0;
    
    while(1){
        templecture = lecture;

        timeout.tv_sec = TIMEOUT;
        timeout.tv_usec = 0;
        if(socketUdp < 0) {
            printf("ERREUR: Socket invalide!\n");
            return -1;
        }
        int ret = select(socketUdp+1,&templecture,NULL,NULL,&timeout);
        if(ret==0){
            printf("Le temps de + %ld + secondes est écoulé\n",timeout.tv_sec);
            break;
        }   
        else if(ret<0){
            perror("Probleme de select dans l'attente du superviseur du consensus ");
            goto error;
        } 
        else{
            if(FD_ISSET(socketUdp, &templecture)){
                ret = recvfrom(socketUdp,buf,sizeof(buf),0,NULL,NULL);
                
                if(ret<0){
                    perror("Erreur de reception message Code1");
                    goto error;
                }else{
                    printf("Message recu d'un Pair\n");
                    if(validation((uint8_t *)buf,pairs) != NULL){
                        cpt++;
                        if(cpt == size_liste_infos(infos) - 1) break;
                    }
                }
            }
        }
    }

    return 0;
    //TODO : Bien gerer les erreur , en sachant que les erreur de reception considere que la paire na rien envoyé
    error:
        return -1;

}


int reponse_superviseur(uint16_t id, int socketUdp,uint8_t *sig, struct sockaddr_in6 *addr_liaison, uint8_t *firstmessage, size_t firstmessagelength, struct liste_pairs *pairs, struct liste_infos *infos){

    int nbPairs = size_liste_pairs(pairs);
    size_t lenght; 

    uint8_t *mess = create_consensus_supervisor_message(&lenght,id,firstmessage,(uint8_t)firstmessagelength,nbPairs,(char *)sig,pairs);

    if (sendto(socketUdp, mess, lenght, 0, (struct sockaddr*)addr_liaison, sizeof(*addr_liaison)) < 0){
        perror("Erreur sendTo en multidifusion par le superviseur dans le consensus d'un message de CODE 2");
        goto error;
    }
    printf("Le superviseur envoie un Message de Code 2");



    free(mess);

    if(nbPairs>3){
        int tempPairs = nbPairs-3;//on a deja envoyé 3 pairs en code 2
        int pairIndex = 3; 
        while(tempPairs>0){
            size_t currentMessageSize = 5; // 5 octets pour l'entete de code 20

            struct liste_pairs *tempListePairs = NULL;

            int i;
            for(i=0;i<tempPairs;i++){
                struct consensus_pair *currentPair = get_pair_at_index(pairs, pairIndex + i);

                if(currentMessageSize+size_pair(*currentPair)>MAXBUF){
                    break;
                }
                add_suivant_liste_pairs(&tempListePairs,currentPair->id,currentPair->sig);
            }
            pairIndex += i;
            tempPairs -= i;

            //Iniatialiser le message 
            size_t length20;    

            uint16_t nb20 = (uint16_t) size_liste_pairs(tempListePairs);

            uint8_t *mess20 = create_large_consensus_supervisor_message(&length20,id,nb20,tempListePairs);

            free_liste_pair(tempListePairs);

            //L'envoyer 
            if (sendto(socketUdp, mess20, length20, 0, (struct sockaddr*)addr_liaison, sizeof(*addr_liaison)) < 0){
                perror("Erreur sendTo en multidifusion par le superviseur dans le consensus d'un message de CODE 20");
                goto error;
            } 

            free(mess20);
        }

    }
    return 0;

    error :
        return -1;

}

int perte_udp(uint16_t id, int socketUdp, uint8_t *sig, uint8_t *firstmessage, size_t firstmessagelength, struct liste_infos *infos, struct liste_pairs **pairs) {
    
    // Calculer le nombre de pairs qui devraient répondre (total - moi)
    int total_pairs = size_liste_infos(infos);
    int pairs_repondus = size_liste_pairs(*pairs);
    int pairs_attendus = total_pairs - 1; // -1 pour exclure le superviseur (moi)
    
    if(pairs_repondus >= pairs_attendus) {
        printf("Tous les pairs ont déjà répondu\n");
        return 0; // Tous les pairs ont répondu
    }
    
    // Faire maximum 2 tentatives
    for(int tentative = 1; tentative <= 2; tentative++) {
        printf("=== Tentative %d: Renvoi aux pairs manquants ===\n", tentative);
        
        // Identifier et renvoyer aux pairs manquants
        struct liste_infos *temp_l_infos = infos;
        int messages_envoyes = 0;
        
        while(temp_l_infos != NULL) {
  
            if((temp_l_infos->info.id != id) && (!in_liste_pairs(temp_l_infos->info.id, *pairs))) {
                
                printf("Renvoi message au pair ID %d\n", temp_l_infos->info.id);
                
                struct sockaddr_in6 addr_pair;
                memset(&addr_pair, 0, sizeof(addr_pair));
                addr_pair.sin6_family = AF_INET6;
                addr_pair.sin6_port = temp_l_infos->info.port;
                addr_pair.sin6_addr = temp_l_infos->info.ip;
                
                if (sendto(socketUdp, firstmessage, firstmessagelength, 0, (struct sockaddr*)&addr_pair, sizeof(addr_pair)) < 0) {
                    perror("Erreur sendTo vers pair manquant");
                } else {
                    messages_envoyes++;
                }
            }
            temp_l_infos = temp_l_infos->suivant;
        }
        
        printf("Messages renvoyés à %d pairs manquants\n", messages_envoyes);
        
        // Si aucun message à renvoyer, tous ont répondu
        if(messages_envoyes == 0) {
            printf("Aucun pair manquant trouvé\n");
            return 0;
        }
        
        // Attendre les réponses pendant 30 secondes maximum
        fd_set readfds, tempfds;
        struct timeval timeout;
        
        FD_ZERO(&readfds);
        FD_SET(socketUdp, &readfds);
        
        // Utiliser un timeout de 30 secondes pour cette tentative
        timeout.tv_sec = 30;
        timeout.tv_usec = 0;
        
        while(1) {
            tempfds = readfds;
            
            int ready = select(socketUdp + 1, &tempfds, NULL, NULL, &timeout);
            
            if(ready > 0 && FD_ISSET(socketUdp, &tempfds)){
                char buf[1024];
                int ret = recvfrom(socketUdp, buf, sizeof(buf), 0, NULL, NULL);
                if(ret > 0) {
                    if(validation((uint8_t *)buf, pairs) != NULL) {
                        printf("Réponse reçue d'un pair\n");
                        
                        // Vérifier si tous les pairs ont maintenant répondu
                        pairs_repondus = size_liste_pairs(*pairs);
                        if(pairs_repondus >= pairs_attendus) {
                            printf("Tous les pairs ont répondu après tentative %d\n", tentative);
                            return 0;
                        }
                    }
                }
                
                // Réinitialiser le timeout pour continuer à attendre
                timeout.tv_sec = 30;
                timeout.tv_usec = 0;
            }
            else if(ready == 0) {
                printf("Timeout de 30s atteint pour la tentative %d\n", tentative);
                break;
            }
            else if(ready < 0) {
                perror("Erreur select");
                break;
            }
        }
        
        pairs_repondus = size_liste_pairs(*pairs);
        printf("Après tentative %d: %d/%d pairs ont répondu\n", tentative, pairs_repondus, pairs_attendus);
    }
    
    return 0;
}

int consensus_superviseur(uint16_t id, int socketUdp,uint8_t *sig,struct sockaddr_in6 *addr_enchere, uint8_t *firstmessage,size_t length_firstmessage, struct liste_infos*infos ){

    struct liste_pairs *pairs = NULL;
    superviseur_en_attente(socketUdp,&pairs,infos);
    perte_udp(id,socketUdp,sig,firstmessage,length_firstmessage,infos,&pairs);
    reponse_superviseur(id,socketUdp,sig,addr_enchere,firstmessage,length_firstmessage,pairs,infos);
    free_liste_pair(pairs);

    return 0;
}



