# SoundClaude among stars
## Write-up (Fr)
On nous dit qu'on aura probablement besoin de la ville et on nous donne trois fichiers:
- TrackA.wav
- TrackB.wav
- stars.jpg

Si on regarde stars.jpg, on voit des étoiles et des IDs un peu partout. Il n'y a pas d'information pertinente pour le moment.

Avec TrackA et TrackB, on peut essayer de les écouter ... ou encore ouvrir un outil comme Audacity pour visualiser les trames sonores.

En les visualisant avec TrackA au dessus de TrackB, on a dabord ce qui semble être une bande de musique, puis trois bandes de quelque chose qui paraît mécanique. Pas tout à fait du morse.

Si on recherche des écritures visuelles sur trois lignes, une bien connue est le Braille et c'Est bien ce que c'est !

Par contre, essayer de résoudre le message avec un alphabet Braille ne donnera rien de concluant. C'est là où la ville du premier défi vient aider:
Duxbury est une version de Braille condensée.

Avec une petite recherche on peu trouver des [cheatsheet de Braille Duxbury](https://www.pathstoliteracy.org/wp-content/uploads/2022/04/UEB-charts.jpg) et décoder:
```1 o_ o_ _o  oo o_  o_  _o  _o _o  __  oo oo oo o_ oo  __ oo  _o  __ __  __
2 __ o_ oo  o_ oo  oo  o_  _o oo  __  o_ oo __ o_ oo  o_ _o  o_  _o _o  __
3 __ o_ _o  __ o_  oo  oo  _o _o  oo  o_ _o __ oo __  o_ o_  oo  __ o_  oo```
alwaysfriendoftheworld-perceivingbeneaththe*-

Ça termine avec un - donc on se doute qu'il manque quelque chose et il reste encore la carte des étoiles à utiliser.
Le début du flag est "always friend of the world - perceiving beneath the *" où on peut voir * comme "star" ou "stars".

Avec la carte, on voit qu'il y a un seul ID sous le soleil (la grosse étoile).

Ça nous donne le flag !
## Flag
`- DCI{alwaysfriendoftheworld-perceivingbeneaththe*-be348d8865dd} `
## Write-up (En)
They tell us that we'll probably need the city and they're giving us three:
- TrackA.wav
- TrackB.wav
- stars.jpg

If we look at the stars.jpg,we see stars and IDs all over the place. We don't have anything interesting for the moment.

With the TrackA et TrackB, we can try to listen ... or open a software like Audacity to visualize the sound tracks.

By visualizing them with TrackA above TrackB, we first have what seems to be music, then three lines of something a bit mechanical that isn't exactly Morse code.

If we look for visual writings on three lines, one that is well known is Braille and it's exactly what it is !

However, trying to solve the challenge with a Braille alphabet won't be concluent. This is where the city from the first challenge comes in handy:
Duxbury is a condensed Braille.

With some research we can find [Braille Duxbury cheatsheets](https://www.pathstoliteracy.org/wp-content/uploads/2022/04/UEB-charts.jpg) and decode:
```1 o_ o_ _o  oo o_  o_  _o  _o _o  __  oo oo oo o_ oo  __ oo  _o  __ __  __
2 __ o_ oo  o_ oo  oo  o_  _o oo  __  o_ oo __ o_ oo  o_ _o  o_  _o _o  __
3 __ o_ _o  __ o_  oo  oo  _o _o  oo  o_ _o __ oo __  o_ o_  oo  __ o_  oo```
alwaysfriendoftheworld-perceivingbeneaththe*-

It ends with a - so we can feel that its missing something something and we still have to use the star map.
The flag starts with "always friend of the world - perceiving beneath the *" where we can interpret * as star or stars.

With the map, we see that there's a single ID under the sun (the big star).

It gives us the flag !
## Flag
`- DCI{alwaysfriendoftheworld-perceivingbeneaththe*-be348d8865dd} `
