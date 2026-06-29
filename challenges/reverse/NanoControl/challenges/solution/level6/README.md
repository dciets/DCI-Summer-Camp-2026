# NanoControl - Who was there? (6/7)

## Solution (FR)

Avec notre reverse shell, on se retrouve comme utilisateur `app`. En regardant dans `/home`, on trouve un home `claude`. Mais en se penchant un peu plus (`ls -la /home/claude`), on voit que le propriétaire de ce home est `claude-gerard-poitras-tremblay-f9c03e81`. 

Dans la database qu'on a dump, on trouve un utilisateur `claude_gerard_poitras_tremblay` avec un hash de mot de passe ainsi que l'algorithme de hachage (sha256). En le crackant avec hashcat et rockyou.txt, on trouve que le mot de passe est `claude_101203`. 

En faisant `su claude-gerard-poitras-tremblay-f9c03e81` avec le mot de passe `claude_101203`, on se connecte en tant que `claude-gerard-poitras-tremblay-f9c03e81`. 

Dans le home, on trouve le ficher `flag.txt` qui contient le flag.

## Solution (EN)

With our reverse shell, we find ourselves as the user `app`. Looking into `/home`, we find a home directory named `claude`. But upon closer inspection (`ls -la /home/claude`), we see that the owner of this home is `claude-gerard-poitras-tremblay-f9c03e81`.

In the database we dumped, we find a user `claude_gerard_poitras_tremblay` with a password hash and the hashing algorithm (sha256). By cracking it with hashcat and rockyou.txt, we find that the password is `claude_101203`.

By running `su claude-gerard-poitras-tremblay-f9c03e81` with the password `claude_101203`, we log in as `claude-gerard-poitras-tremblay-f9c03e81`.

In the home directory, we find the file `flag.txt` which contains the flag.

## Flag

`DCI{6-9642e544-adce-49dc-92f5-f0194f854a30}`