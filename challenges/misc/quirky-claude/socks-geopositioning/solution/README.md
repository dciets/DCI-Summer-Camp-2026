# Socks Geopositioning
## Write-up (Fr)
La description du défi ne mentionne pas ce que l'on cherche, mais on nous donne le format du flag "DCI{ville-FIPS}" qui montre qu'on cherche une ville.

Une petite recherche sur FIPS nous dit qu'il s'agit d'un code d'identification d'une ville. On sait ce qu'on veut pour construire notre flag.

On a ensuite une image qui dit:
Socks Inventory:
Left socks: 42 . (un rectangle bleu)
Right socks: missing 70 . (un rectangle mauve)

Avec le titre du défi "Socks Geopositioning" et le format du flag, on peut en venir à la conclusion suivante:
Left socks = Latitude
Right socks = Longitude

Mais il faut faire attention aux détails de l'image. Le mot "missing" (ou manquant) fait référence à un négatif.

On a plutôt les coordonnées:
(42 . rectangle bleu, -70 . rectangle mauve)

Finalement, on pourrait penser que quelque chose se cache derrière les rectangles, mais non ! Il faut penser à ce que représente la couleur. Une autre manière très connue d'écrire une couleur est en hexadécimal.

Avec un outil comme Paint, on peut utiliser la pipette et révéler:
(42.041667, -70.672778)

En cherchant sur une carte, on trouve la ville **Duxbury**.
Avec une autre recherche sur "Duxbury FIPS" on a **25-17895**.
On peut construire le flag.
## Flag
`DCI{duxbury-25-17895}`
## Write-up (En)
The challenge description doesn't say what we're looking for, but we get the flag format "DCI{town-FIPS}" that tells us we're looking for a town/city.

A little research on FIPS tells us that it's an id for a city. We know what we need to build our flag.

We then have a picture saying:
Socks Inventory:
Left socks: 42 . (a blue rectangle)
Right socks: missing 70 . (a purple rectangle)

With the challenge title "Socks Geopositioning" and the flag format, we can come to this conclusion:
Left socks = Latitude
Right socks = Longitude

But we need to be careful about the details. The word "missing" stands for "negative".

We then have:
(42 . blue rectangle, -70 . purple rectangle)

Finaly, we might think that something hides behind the rectangles, but no ! We need to think about how we can represent colors. Another very well known way of having a color in text is with hexadecimals.

With a tool like Paint, we can use the colour picker to pinpoint the hex code of each color and reveal:
(42.041667, -70.672778)

By looking on a map, we find the city of **Duxbury**.
With another quick search for "Duxbury FIPS" we  **25-17895**.
We can build the flag.
## Flag
`DCI{duxbury-25-17895}`