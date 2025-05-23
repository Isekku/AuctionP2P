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

#include "../../include/messages.h"

#include "../../include/rejoindre-enchere/nouveau-pair.h"
#include "../../include/rejoindre-enchere/pair-deja-present.h"

#include "../../include/structures/structures-affichage.h"
#include "../../include/structures/structures-fonctions.h"
#include "../../include/structures/structures-message.h"

#define BUFSIZE 1024

#include <signal.h>


int retirer_pair_liste(struct liste_infos **liste_pairs, struct liste_encheres **encheres_actif, struct enchere *message){
    puts("you suppose to be the man");
    printf("Le pair avec l'id %u veut quitter l'enchère :(. Au revoir matelot !\n", message->id);
    puts("mais affiche toi merde");
    if(remove_suivant_liste_infos(liste_pairs, message->id) == 0){
        puts("La pair n'était déjà pas dans l'enchère !");
    }
    else puts("Le pair à bien été retiré de la liste des pairs actif !");
    retirer_prix_dans_enchere(*encheres_actif, message->numero, message->id);
    return 0;
}