# NanoControl - Superuser (3/7)

## Solution (FR)

Si l'on se souvient du niveau 1 et des indices que l'on a sur le superuser token :

![underflow](img/image.png)

![low permission](img/image-1.png)

![version memory](img/image-2.png)

![flag1](img/image-3.png)

Il semble assez clair qu'il suffit d'envoyer 4 octets de version pour provoquer un underflow lorsqu'on envoie notre clé de licence, afin de récupérer le flag.

Les chances qu'en résolvant le niveau 1, on n'ait pas essayé d'envoyer une version de 4 octets sont assez élevées ; c'est donc un petit flag cadeau. (Utile pour le reste de la track, par exemple)

![flag](img/image-4.png)

## Solution (EN)

If we recall level 1, and the hints we have on the superuser token:

![underflow](img/image.png)

![low permission](img/image-1.png)

![version memory](img/image-2.png)

![flag1](img/image-3.png)

It seems pretty clear that we just need to send 4 bytes of version to underflow when we send our license key in order to get the flag.

The chances that when solving level 1 we didn't try sending a 4-byte version are pretty high, so it's a little gift flag. (Useful for the rest of the track though)

![flag](img/image-4.png)

## Flag

`DCI{3-3e7fdbd7-27d8-4eb2-9b61-7b25cef86853}`
