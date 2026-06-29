# NanoCOM

## Solution (FR)
### Flag 1
Quand on arrive à la table qui contient la station de contrôle, on tombe face à ça:
![Station](images/station.png)

On y trouve également la documentation de la station de contrôle ainsi que les instructions pour manipuler le matériel. 

En lisant la documentation, on tombe sur plusieurs informations intéressantes:
- Il existe plusieurs zones mémoires
  - Dont une zone de mémoire protégée
  - Une zone read-only qui est xored avec le contenu de la zone protégée
- Il y à différentes commandes pour manipuler les zones mémoires
- Le contenu envoyé par ESPNOW est xored avec un stream de 105 bytes généré au boot.

Avec ces informations, on peut commencer par essayer d'extraire les données de la zone protégée.

Avant ça, il faut commencer avec les fonctions de base pour communiquer avec le microcontrôleur. Le squelette offert donne déjà une partie de ces fonctions, dont la communication ESPNOW, la gestion du signal de clock ainsi que le pinout.

J'ai décidé d'y aller avec une machine à état pour gérer les différentes étapes de l'exploit. J'ai donc codé une base qui gère les états de l'execution pour chaque fonction tick par tick, et j'ai fait une liste des états pour chaque commande. Ensuite, j'ajoute toute les fonctions ainsi que leurs inputs dans une queue et la machine à état s'occupe de les exécuter tick par tick.

Maintenant que j'ai une base pour exécuter les commandes, on peut commencer à penser a notre exploit.

L'objectif pour cette partie est d'extraire le contenu de la zone protégée. Avant ça, il faut d'abord leak le stream de 105 bytes utilisé pour encrypter les données envoyées par ESPNOW. 

Étant donné que le XOR est reversible, en envoyant des null bytes, ESPNOW nous leak le stream après 4 envois. Nous pouvons donc juste appeler "write_data" avec 32 null bytes, puis appeller "move_data" 2 fois pour remplir les 32 bytes du output register, 16 bytes à la fois. Il y a cependant une subtilité. La section 6.1 de la documentation indique que le output register est rempli de bytes random après 2 sends sans commande entre les deux. Il faut donc executer des commandes entre les envois pour éviter de randomiser le output register. La commande NOP est parfaite pour ça.

Une fois que nous avons le stream, il est possible de décoder le contenu que nous recevons par ESPNOW. Dans la documentation, la clée pour décoder les données est indiquée donc nous pouvons utiliser la fonction write_data pour écrire la clée en memoire puis utiliser la commande protected_read pour lire le contenu de la zone protégée dans le output register. 

Au prochain send, nous recevons le contenu de la zone protégée xored avec la clée et le stream. C'est notre premier flag!

`DCI{ee6bc962-fb68-46c2-ad0e-45}`

### Flag 2

Maintenant que nous avons le contenu de la zone protégée, il est possible de lire le contenu de la zone read-only. Étant donné qu'il est xored avec la zone protégée, il suffit de faire un xor entre le contenu de la zone protégée et ce que nous lisons de la zone read-only pour obtenir le contenu non-encrypté.

On peut utiliser les commandes de move_data pour lire la zone read-only 32 bytes à la fois, puis xor avec le premier flag, la clée de la zone protégée ainsi que le stream de 105 bytes pour obtenir le second flag. 

`DCI{9b53da43-6f2d-4fe4-81a8-b2}`

## Solution (EN)
### Flag 1
When we arrive at the table that contains the control station, we are faced with this:
![Station](images/station.png)

We also find the documentation of the control station as well as the instructions to manipulate the hardware.

By reading the documentation, we come across several interesting pieces of information:
- There are several memory zones
  - Including a protected memory zone
- A read-only zone that is xored with the content of the protected zone
- There are different commands to manipulate the memory zones
- The content sent by ESPNOW is xored with a stream of 105 bytes generated at boot.

With this information, we can start by trying to extract the data from the protected zone.

Before that, we need to start with the basic functions to communicate with the microcontroller. The provided skeleton already gives part of these functions, including ESPNOW communication, clock signal management, and pinout.

I decided to go with a state machine to manage the different stages of the exploit. So I coded a base that manages the execution states for each function tick by tick, and I made a list of states for each command. Then, I add all the functions and their inputs in a queue and the state machine takes care of executing them tick by tick.
Now that I have a base to execute the commands, we can start thinking about our exploit.

The goal for this part is to extract the content of the protected zone. Before that, we need to leak the stream of 105 bytes used to encrypt the data sent by ESPNOW.

Since XOR is reversible, by sending null bytes, ESPNOW leaks the stream after 4 sends. We can then just call "write_data" with 32 null bytes, then call "move_data" 2 times to fill the 32 bytes of the output register, 16 bytes at a time. However, there is a subtlety. Section 6.1 of the documentation indicates that the output register is filled with random bytes after 2 sends without a command between the two. So we need to execute commands between the sends to avoid randomizing the output register. The NOP command is perfect for that.

Once we have the stream, it is possible to decode the content we receive via ESPNOW. In the documentation, the key to decode the data is indicated so we can use the write_data function to write the key in memory then use the protected_read command to read the content of the protected zone into the output register.

At the next send, we receive the content of the protected zone xored with the key and the stream. This is our first flag!

`DCI{ee6bc962-fb68-46c2-ad0e-45}`

### Flag 2
Now that we have the content of the protected zone, it is possible to read the content of the read-only zone. Since it is xored with the protected zone, we just need to do an xor between the content of the protected zone and what we read from the read-only zone to get the unencrypted content.

We can use the move_data commands to read the read-only zone 32 bytes at a time, then xor with the first flag, the key of the protected zone as well as the stream of 105 bytes to get the second flag.

`DCI{9b53da43-6f2d-4fe4-81a8-b2}`