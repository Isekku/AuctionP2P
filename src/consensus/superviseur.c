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
#include<gestion_code.h>
#include "structures/structures-message.h"
#include "messages.h"
#include"structures/structures-fonctions.h"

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



int superviseur_en_attente(int socketUdp, struct liste_pairs **pairs){

    char buf[MAXBUF];

    printf("SocketUdp après : %d \n",socketUdp);

    

    struct timeval timeout;
    timeout.tv_sec = TIMEOUT;
    timeout.tv_usec = 0;

    fd_set lecture, templecture = {0};
    FD_ZERO(&lecture);
    FD_SET(socketUdp,&lecture);

    templecture = lecture;

    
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
                    validation((uint8_t *)buf,pairs);
                }
            }
        }
    }

    return 0;
    //TODO : Bien gerer les erreur , en sachant que les erreur de reception considere que la paire na rien envoyé
    error:
        return -1;

}


int reponse_superviseur(uint16_t id, int socketUdp,uint8_t *sig, struct sockaddr_in6 *addr_liaison, uint8_t *firstmessage, size_t firstmessagelength, struct liste_pairs *pairs){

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

int consensus_superviseur(uint16_t id, int socketUdp, uint8_t *sig, struct sockaddr_in6 *addr_enchere, uint8_t *firstmessage, size_t length_firstmessage){
    
    struct liste_pairs *pairs = NULL;
    int result = 0;
    
    // Attendre les messages des pairs
    if(superviseur_en_attente(socketUdp, &pairs) < 0) {
        result = -1;
        goto cleanup;
    }
    
    // Envoyer la réponse
    if(reponse_superviseur(id, socketUdp, sig, addr_enchere, firstmessage, length_firstmessage, pairs) < 0) {
        result = -1;
        goto cleanup;
    }

    cleanup:
        if(pairs != NULL) {
            free_liste_pair(pairs);
        }
    
    return result;
}

