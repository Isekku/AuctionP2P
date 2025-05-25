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

#include "suppression-enchere/pair-encore-present.h"

#include "messages.h"

#include "rejoindre-enchere/nouveau-pair.h"
#include "rejoindre-enchere/pair-deja-present.h"

#include "structures/structures-affichage.h"
#include "structures/structures-fonctions.h"
#include "structures/structures-message.h"

#define BUFSIZE 1024

#include <signal.h>


int retirer_pair_liste(struct liste_infos **liste_pairs, struct liste_encheres **encheres_actif, struct enchere *message){
    remove_suivant_liste_infos(liste_pairs, message->id);
    retirer_prix_dans_enchere(*encheres_actif, message->id);
    return 0;
}