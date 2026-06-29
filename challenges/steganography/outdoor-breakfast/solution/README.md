# Outdoor Breakfast
## Write-up (Fr)
En ouvrant le fichier texte, on voit ceci:

APPlE BACOn BagEl bEaNs BeETs BReAd brOTH
CHIpS clAMs crEAm frIEs gRApE GRavY HOneY
JElLY MANgo MElON OniOn pEACh rEsET rOBot
ROBot RobOt SALAD sPICe STeAK SUgar Sushi
SyRUP TOAsT TofUs TrouT WATeR YEAST ZESTs

Il semble clairement y avoir quelque chose avec la case des lettres.

Une des solution est de les remplacer avec des 0 et des 1 (Ou A et B si vous avez déjà compris l'indice).
Décoder à partir du binaire ne donnera rien. Mais qu'est-ce que ça pourrait être ?

On déjeune ! Avec une petite recherche en ligne (ou avec un outil comme dcode ou cyberchef), tu peux trouver quelque chose qui s'appelle le Bacon Cipher, chouette !

Le Bacon Cipher fonctionne avec des A et des B ou encore des 0 et des 1.

Si tu utilises l'outil de détection de dcode, le Bacon Cipher ne sera pas dans les premières suggestions, mais il sera dans les choix.
Si tu utilises Cyberchef, ça va être plus difficile à trouver si tu cherches quelque chose qui traduit des 0 et des 1.

Une manière rapide de résoudre le défi complètement est avec cette recette Cyberchef:

Find/Replace:  REGEX [A-Z] Replace 0 ou 1
Find/Replace:  REGEX [a-z] Replace (L'inverse du précédent)
Bacon Cipher Decode: Alphabet (complete, on veut un déjeuner complet !), utilises Invert Translation si nécessaire.

Tu vas arriver avec quelque chose comme ça:
**CBNVJFYCZZZSGGEDENRUTDNAREHPICNOCAB**

Tu remarque probablement que ça dit "BACON" à l'envers, à la fin. Tu peux ajouter un Reverse sur la chaine et voilà:
**BACONCIPHERANDTURNEDEGGSZZZCYFJVNBC**

On va avoir du Bacon cipher et des oeufs tounrés pour le déjeuner.
### Une recette Cyberchef
```
Find_/_Replace({'option':'Regex','string':'[A-Z]'},'A',true,false,true,false)
Find_/_Replace({'option':'Regex','string':'[a-z]'},'B',true,false,true,false)
Bacon_Cipher_Decode('Complete','A/B',false)
Reverse('Character')
```
## Flag
`DCI{BACONCIPHERANDTURNEDEGGSZZZCYFJVNBC}`
## Write-up (En)
Uppon opening the text file, you see the following content:

APPlE BACOn BagEl bEaNs BeETs BReAd brOTH
CHIpS clAMs crEAm frIEs gRApE GRavY HOneY
JElLY MANgo MElON OniOn pEACh rEsET rOBot
ROBot RobOt SALAD sPICe STeAK SUgar Sushi
SyRUP TOAsT TofUs TrouT WATeR YEAST ZESTs

There clearly seems to be something regarding lower case and upper case letters.

One of the solutions is to replace them with 0s and 1s (Or As and Bs if you already caught the clue).
Decoding from binary won't give you anything. What could it be ? 

We're having breakfast ! With a quick online search (or throught dcode or cyberchef), you can find something called Bacon Cipher, neat!
Bacon cipher works with As and Bs, but also with 0s and 1s. 

If you're using dcode's detection tool, Bacon Cipher won't be within the first suggestions, but it will appear.
If you're using Cyberchef, it will be harder to find if you're looking for something to translate 0s and 1s.

A quick way to completely solve this with Cyberchef is to have the following recipe:
Find/Replace:  REGEX [A-Z] Replace 0 or 1
Find/Replace:  REGEX [a-z] Replace (opposite of the previous one)
Bacon Cipher Decode: Alphabet (complete, we want a complete breakfast!), use Invert Translation if needed

You will end up with something like this:
**CBNVJFYCZZZSGGEDENRUTDNAREHPICNOCAB**

You can probably spot that it says "bacon" backward at the end. You can add a Reverse on your string and voilà:
**BACONCIPHERANDTURNEDEGGSZZZCYFJVNBC**

We're having Bacon cipher and Turned eggs for breakfast.
### A Chef format recipe
```
Find_/_Replace({'option':'Regex','string':'[A-Z]'},'A',true,false,true,false)
Find_/_Replace({'option':'Regex','string':'[a-z]'},'B',true,false,true,false)
Bacon_Cipher_Decode('Complete','A/B',false)
Reverse('Character')
```
## Flag
`DCI{BACONCIPHERANDTURNEDEGGSZZZCYFJVNBC}`
