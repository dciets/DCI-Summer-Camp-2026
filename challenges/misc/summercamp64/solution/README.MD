# SummerCamp64

## FR:
### Challenge 1:
L'objectif de ce challenge est juste de finir le jeu en single player. Le flag apparait quand tu bat le niveau 3.

### Flag
`DCI{U_F1NISH3D_TH3_G4ME_1E8C49A}`

### Challenge 2:
Un flag est caché dans le jeu. Il y a plusieurs étapes pour le trouver. Premièrement, il y a des panneaux qui contiennent du texte dans un font illisible. Le premier panneau qu'on peut lire dans le niveau "glitch" entre texte lisible et illisible. On peut voir que le username du joueur est écrit dans le texte, ce qui nous permet de traduire tout les charactère individuellement. Il y a 8 panneaux dans, une bonne partie d'entre eux sont des trolls, mais il y en a quelques uns qui contiennent des indices. 

Un d'entre eux contient les lignes suivantes:

```
MY MOM ALWAYS TOLD ME
TO LOOK BOTH WAYS
BEFORE CROSSING THE
STREET
THAT IS WHY I LOOK
RIGHT LEFT LEFT LEFT
RIGHT LEFT LEFT LEFT
RIGHT LEFT LEFT LEFT
```

Si le joueur fait cette séquence avec le DPAD, le flag apparaitra.

### Flag:
`DCI{S3CR3T_031F3AE0}`

### Challenge 3 - 4:

La description du challenge 3 donne un post-it qui parle d'un "Niveau 4" et contient des gribouillis qui donnent un indice qu'il faut faire une séquence pour débloquer ce niveau 4.

![gribouillis](postit.png)

Ce qu'on peut remarquer, c'est qu'il y a un début de séquence avec le 'A' encerclé et 2 autres débuts de séquence qui commencent par 'A'.

Une fois le jeu fini, dans le end screen, si nous appuyons sur A au lieu de Start, un flash blanc apparait sur l'écran. Ensuite, dépendant du prochain input, un flash blanc ou rouge apparaitra. En faisant la bonne séquence, le niveau multijoueur est débloqué.

La séquence pour débloquer le niveau multijoueur est: A, L, B, A, R, B, B, L, L

Le mode multijoueur contient 2 flags.

Le 3ème flag est débloqué quand le niveau multijoueur est battu. Il est plus difficile que les niveaux en single player, et il si un joueur meurt, il doit recommencer le jeu depuis le début.

Le 4ème flag est le flag du traitre. Dans les panneaux du premier niveau, il y en a un qui a le texte suivant:

```
CLAUDEGPT IS A
TRAITOR
TRAITORS DONT GET
FLAGS
DEATH TO THE TRAITOR
THE EXECUTIONNER
GETS A FLAG
```

Dans le niveau multijoueur, il y à un panneau qui contient soit "YOU ARE A TRAITOR" soit "$PLAYER_NAME IS NOT A TRAITOR" selon le nom du joueur.

En se nommant le nom du traitre et en se faisant tuer par l'autre joueur, le flag du traitre apparaitra sur l'écran de mort.


### Flags:
`DCI{T3AMWORK_1S_K3Y_3E01A0C6}`
`DCI{TRA1T0R_9B1F32AE}`

## EN: 
### Challenge 1:
The goal of this challenge is just to finish the game in single player. The flag appears when you beat level 3.

### Flag
`DCI{U_F1NISH3D_TH3_G4ME_1E8C49A}`

### Challenge 2:
A flag is hidden in the game. There are several steps to find it. First, there are signs that contain text in an unreadable font. The first sign we can read in the "glitch" level between readable and unreadable text. We can see that the player's username is written in the text, which allows us to translate all the characters individually. There are 8 signs in, a good part of them are trolls, but there are some that contain clues.

One of them contains the following lines:

```MY MOM ALWAYS TOLD ME
TO LOOK BOTH WAYS
BEFORE CROSSING THE
STREET
THAT IS WHY I LOOK
RIGHT LEFT LEFT LEFT
RIGHT LEFT LEFT LEFT
RIGHT LEFT LEFT LEFT
```

If the player does this sequence with the DPAD, the flag will appear.

### Flag:
`DCI{S3CR3T_031F3AE0}`

### Challenge 3 - 4:

The description of challenge 3 gives a post-it note that talks about a "Level 4" and contains scribbles that give a hint that you need to do a sequence to unlock this level 4.

![scribbles](postit.png)

What we can notice, is that there is a start of a sequence with the 'A' circled and 2 other starts of sequence that start with 'A'.

Once the game is finished, in the end screen, if we press A instead of Start, a white flash appears on the screen. Then, depending on the next input, a white or red flash will appear. By doing the right sequence, the multiplayer level is unlocked.

The sequence to unlock the multiplayer level is: A, L, B, A, R, B, B, L, L

The multiplayer mode contains 2 flags.

The 3rd flag is unlocked when the multiplayer level is beaten. It is harder than the single player levels, and if a player dies, they have to restart the game from the beginning.

The 4th flag is the traitor flag. In the signs of the first level, there is one that has the following text:

```CLAUDEGPT IS A
TRAITOR
TRAITORS DONT GET
FLAGS
DEATH TO THE TRAITOR
THE EXECUTIONNER
GETS A FLAG
```
In the multiplayer level, there is a sign that contains either "YOU ARE A TRAITOR" or "$PLAYER_NAME IS NOT A TRAITOR" depending on the player's name.

By naming yourself the traitor's name and getting killed by the other player, the traitor flag will appear on the death screen.

### Flags:
`DCI{T3AMWORK_1S_K3Y_3E01A0C6}`
`DCI{TRA1T0R_9B1F32AE}`