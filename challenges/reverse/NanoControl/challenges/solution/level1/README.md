# NanoControl - Credentials (1/7)

## Solution (FR)

Quand on se connecte au logiciel, on voit que le client nous demande un nom de logiciel (NanoControl).

![output](img/image-1.png)

En demandant NanoControl, on peut entrer une version ainsi qu'une clé de licence.

![output2](img/image-4.png)

Si on entre une clé invalide, on reçoit plusieurs erreurs:

![invalidlen](img/image-5.png)

![invalidFormat](img/image-7.png)

![invalidKey](img/image-6.png)

Quand on ouvre le binaire dans Binary Ninja, on tombe sur cette fonction `main`.

![main](img/image-8.png)

La plupart des fonctions ne sont pas très intéressantes, sauf ces deux fonctions:

![interesting](img/image-2.png)

La première est une fonction d'initialisation qui fait un health check vers le serveur.

Il y a une partie très intéressante dans la fonction:

![healthcheck](img/image-3.png)

Le client envoie une commande HEALTH_CHECK (`sub_402290` envoie des commandes au serveur) et vérifie que les deux premiers bytes sont "OK". Ensuite, il prend les bytes 3 à 6 et 7 à 10, puis les XOR ensemble en tant que `uint32`. Le résultat est ensuite mis dans une variable globale et est utilisé comme valeur pour `srand`.

Si on peut leak la valeur dans la variable globale, on peut prédire toutes les valeurs aléatoires générées par le client.

On renomme la variable pour garder une trace de ce qu'elle représente:

![rand_value](img/image-9.png)

On peut ensuite passer à la prochaine fonction intéressante. Le code est beaucoup plus long, mais dans les grandes lignes, la majorité de la fonction ne fait que valider les entrées utilisateur. Il y a cependant des parties intéressantes dans la validation.

![read](img/image-10.png)

Premièrement, on utilise `read` pour lire le nom du programme qu'on veut. `read` -> pas de null byte ajouté automatiquement -> possibilité de leak des données avec un futur `print`.

Deuxièmement, on a cette opération super sketchy:

![sketchy](img/image-12.png)

On cherche un "\n"; si on le trouve, on passe l'index dans `rax_5`, sinon on utilise -1. On va ensuite set `buffer + rax_5` à 0, sans vérifier si `rax_5` est égal à -1. Donc si on ne trouve pas de "\n", on set `buffer - 1` à 0, ce qui nous donne un buffer underflow.

Si on revient à notre premier point, on a ici notre `print` qui nous permet de leak ce qui est présent après nos 20 bytes.

![printf](img/image-11.png)

![rand2](img/image-13.png)

On se rend compte que le seed utilisé se trouve 20 bytes plus loin. Donc en envoyant 20 bytes, on récupère la valeur du seed, ce qui nous permet de prédire toutes les valeurs aléatoires utilisées par le client.

![seed](img/image-14.png)

On garde ça pour plus tard.

Si on passe à la prochaine étape, on se rend compte que l'entrée de la version a le même comportement bizarre que le nom du logiciel:

![ver](img/image-15.png)

On renomme notre buffer de version et on regarde ce qui est autour:

![memory](img/image-16.png)

On a un padding de null bytes après notre version, donc pas de leak possible.

Par exemple, juste avant (exactement 1 byte avant), on a `0xFF000000`.

Donc si on déclenche notre buffer underflow, on va set `0xFF` à `0x00`. On renomme la variable pour garder ça en note:

![underflowed](img/image-17.png)

Après ça, pas grand-chose d'intéressant pendant un moment, seulement des validations pour s'assurer que la clé est dans le bon format et de la bonne longueur.

Éventuellement on tombe sur ça:

![lowperm](img/image-18.png)

On va l'ignorer pour ce challenge, mais on le garde en tête pour un futur challenge.

La dernière chose qu'on fait dans la fonction, c'est d'envoyer la clé de licence et d'autres données au serveur:

![endoffunc](img/image-19.png)

C'est le serveur qui s'occupe de valider la clé de licence, donc il ne semble pas y avoir de façon de forger une clé valide du côté client...

Il faut chercher un peu plus. Si on a fait un `strings` rapide au début, il va falloir analyser les strings un peu plus en profondeur pour trouver des indices. La plupart des strings qu'on voit ont été utilisés dans la fonction de validation de la clé de licence, dans l'initialisation ou dans `main`. Il y a cependant un message d'erreur qu'on n'a pas vu.

![decodingfailed](img/image-20.png)

Le message d'erreur devrait lancer un gros red flag: on ne décode jamais rien du côté client, c'est le serveur qui s'occupe de décoder la clé de licence. Si on regarde où ce string est utilisé, on voit que c'est dans une fonction inutilisée.

![unusedfunc](img/image-21.png) 

On a 4 fonctions appelées dans cette fonction.


![func3](img/image-23.png)


C'est assez clair qu'on a ici notre fonction de validation de clé de licence!

Il est temps de décortiquer ça fonction par fonction. Avant ça, on va juste retourner dans notre fonction de validation des entrées et bien nommer toutes les variables globales qu'on voit, étant donné que les fonctions plus haut semblent toutes utiliser des variables globales.

En faisant ça, on comprend un peu mieux la struct utilisée dans le programme:

![struct](img/image-28.png)

On a quelque chose comme ça:

```c
struct license_info{
    uint32_t can_be_overflowed,
    char version[5], // <-- 5 parce qu'on lit seulement 4 bytes (+1 null byte) avec read
    uint8_t padding[3],
    char software_name[20],
    uint32_t rand_value, //<-- le seed
    uint32_t randomized_value, // <-- la valeur du premier rand() après le srand(seed)
    uint8_t hex_value_of_license[18] // <-- la license key encodée en hex
}
```

Commençons par cette fonction: 

![decodefunc](img/image-29.png)

![func1](img/image-30.png)

On vérifie si `randomized_value` est set, et on copie nos bytes de clé de licence dans une autre variable globale.

On va ensuite set nos bytes de `rand()` dans une variable et appeler une fonction avec nos bytes de clé de licence et cette variable.

![randcall](img/image-25.png)

Si on extrait la fonction `sub_4015a0`, on a ça:

![func5](img/image-26.png)

La version décompilée semble complexe, mais avec un peu d'analyse statique et/ou dynamique, on se rend compte que c'est plus ou moins ça:

```python
func(rand_bytes, license_key_bytes):
    x = rand_bytes[0] ^ rand_bytes[1] ^ rand_bytes[2] ^ rand_bytes[3]

    for i in range(18)
        license_key_bytes[i] ^ x ^ rand_bytes[i % 4]
```

C'est un simple XOR avec un mask créé à partir des `rand_bytes`.
Il est important de noter que nos bytes de clé de licence ont été modifiés par l'opération de XOR.

Prochaine étape: 

![func2call](img/image-24.png)

![func2](img/image-31.png)

C'est assez simple, on prend les quatre premiers bytes de la clé de licence décodée et on les compare avec le timestamp actuel. Donc il faut qu'on envoie un timestamp plus grand que le timestamp actuel.

Prochaine étape:

![func3call](img/image-32.png)

![func3](img/image-33.png)

Extrêmement simple: on compare les quatre derniers bytes de la clé de licence avec la valeur de `rand()`. Il faut donc juste utiliser le seed qu'on avait leak plus tôt pour générer notre `rand()`.

Dernière fonction:

![randfunc](img/image-27.png)

![func4](img/image-22.png)

Cette fonction semble complexe, mais il s'agit en réalité juste d'un checksum qui s'assure que la clé de licence n'a pas été modifiée. On peut simplement la recopier en Python et passer les valeurs de timestamp et de `rand()`.

Avec tout ça, on a toutes les informations nécessaires pour générer un script Python qui résout le challenge.

On le lance et on obtient le flag!

![flag](img/image-34.png)

## Solution (EN)

When you log in to the software, you'll see that the client asks you for a software name (NanoControl).

![output](img/image-1.png)

When requesting NanoControl, you can enter a version and a license key.

![output2](img/image-4.png)

If you enter an invalid key, you’ll receive a variety of error messages:

![invalidlen](img/image-5.png)

![invalidFormat](img/image-7.png)

![invalidKey](img/image-6.png)

When you open the binary in Binary Ninja, you’ll find this `main` function.

![main](img/image-8.png)

Most of the functions aren’t very interesting, except for these two:

![interesting](img/image-2.png)

The first is an initialization function that performs a health check on the server.

There’s a very interesting part in the function:

![healthcheck](img/image-3.png)

The client sends a HEALTH_CHECK command (sub_402290 sends commands to the server) and verifies that the first two bytes are “OK.” Next, it takes bytes 3 through 6 and 7 through 10 and XORs them together as a uint32. The result is then stored in a global variable and used as the value for `srand`.

If we can leak the value in the global variable, we can predict all the random values generated by the client. 

We rename the variable to keep track of what it represents:

![rand_value](img/image-9.png)

We can then move on to the next interesting function. The code is much longer, but broadly speaking, most of the function is just validating user input. However, there are some interesting parts in the validation. 

![read](img/image-10.png)

First, we use `read` to read the name of the program we want. `read` -> no null byte added automatically -> possibility of leaking data with a future `print`.

Second, we have this super sketchy operation:

![sketchy](img/image-12.png)

We search for a “\n”; if we find it, we store the index in rax_5; otherwise, we use -1. We then set buffer + rax_5 to 0, without checking if rax_5 is equal to -1. So if we don’t find a “\n”, we set buffer minus 1 to 0, which causes a buffer underflow.

Going back to our first point, this is exactly where our printf statement allows us to leak the data that follows our 20 bytes.

![printf](img/image-11.png)

![rand2](img/image-13.png)

We can see that the seed used is located 20 bytes later. So by sending 20 bytes, we retrieve the seed value, which allows us to predict all the random values used by the client.

![seed](img/image-14.png)

We’ll save that for later.

If we move on to the next step, we notice that the version input exhibits the same odd behavior as the software name:

![ver](img/image-15.png)

We rename our version buffer and look at what’s around it:

![memory](img/image-16.png)

There’s padding with null bytes after our version, so no leak is possible. 

For example, right before it (exactly 1 byte before), we have 0xFF000000. 

So if we trigger a buffer underflow, we’ll set 0xFF to 0x00. We’ll rename it to keep track of this:

![underflowed](img/image-17.png)

After that, there isn’t much of interest for a while—just some validations to ensure the key is in the correct format and of the correct length.

Eventually, we come across this:

![lowperm](img/image-18.png)

We’ll ignore this for this challenge, but keep it in mind for a future challenge.

The last thing we do in the function is send the license key and other data to the server:

![endoffunc](img/image-19.png)

The server handles the validation of the license key, so there doesn’t seem to be a way to forge a valid key on the client side...

We need to dig a little deeper. While we did a quick scan of the strings at the beginning, we’ll need to analyze them in more detail to find clues. Most of the strings we’ve seen were used in the license key validation function, during initialization, or in the `main` function. However, there’s one error message we haven’t seen yet.

![decodingfailed](img/image-20.png)

This error message should raise a major red flag—we never decode anything on the client side; the server is responsible for decoding the license key. If we look at where this string is used, we see that it’s in an unused function.

![unusedfunc](img/image-21.png) 

There are four functions called within this function.


![func3](img/image-23.png)


It’s pretty clear that this is our license key validation function!

Time to break this down function by function. Before that, let’s just go back to our input validation function and properly name all the global variables we see, since the functions above all seem to use global variables.

By doing this, we get a better understanding of the struct used in the program:

![struct](img/image-28.png)

We have something like this:


```c
struct license_info{
    uint32_t can_be_overflowed,
    char version[5], // <-- 5 because we only read 4 bytes (+1 null byte) with read
    uint8_t padding[3],
    char software_name[20],
    uint32_t rand_value, //<-- the seed
    uint32_t randomized_value, // <-- the value of the first `rand()` call after `srand(seed)`
    uint8_t hex_value_of_license[18] // <-- the license key encoded in hex
}
```

Let’s start with this function: 

![decodefunc](img/image-29.png)

![func1](img/image-30.png)

We check if the randomized value is set, and we copy our license key bytes into another global variable.

We’ll then store our `rand()` bytes in a variable and call a function with our license key bytes and this variable.

![randcall](img/image-25.png)

If we extract the `sub_4015a0` function, we get this: 

![func5](img/image-26.png)

The decompiled version looks complex, but with a little static and/or dynamic analysis, we realize that it’s more or less this:

```python
func(rand_bytes, license_key_bytes):
    x = rand_bytes[0] ^ rand_bytes[1] ^ rand_bytes[2] ^ rand_bytes[3]

    for i in range(18)
        license_key_bytes[i] ^ x ^ rand_bytes[i % 4]
```

This is a simple XOR operation with a mask created from the `rand_bytes`.
It’s important to note that our license key bytes have been modified by the XOR operation.

Next step: 

![func2call](img/image-24.png)

![func2](img/image-31.png)

It’s pretty simple: we take the first 4 bytes of the decoded license key and compare them with the current timestamp. So we need to send a timestamp that’s greater than the current timestamp.

Next up:

![func3call](img/image-32.png)

![func3](img/image-33.png)

Extremely simple: we compare the last 4 bytes of the license key with the value of `rand()`. So we just need to use the seed we leaked earlier to generate our `rand()`.

Last function:

![randfunc](img/image-27.png)
![func4](img/image-22.png)

This function looks complex, but it’s actually just a checksum that ensures the license key hasn’t been tampered with. We can simply implement it in Python and pass in the timestamp and rand() values.

With all of this, we have all the information needed to generate a Python script to solve the challenge.

We run it and get the flag!

![flag](img/image-34.png)

## Flag

`DCI{1-5ab6aaa2-23dd-4f46-a243-1d3914ff26b5}`
