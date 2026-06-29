# Network - Sous la canopée (4/8)

**`Auteur`** [GreatSymphonia](https://github.com/GreatSymphonia)

## Description (français)
Tu t'enfonces. Le réseau cache plus que tu ne le pensais.

Une autre option du DHCP attire ton attention — elle contient une liste de domaines,
mais pas dans un format lisible à l'œil nu. Claude GPT a utilisé un encodage standard
que peu de gens connaissent, tiré directement des entrailles du DNS.

Les nanobots ont scanné cette option et conclu qu'elle ne contenait rien d'utile.
Ils avaient tort.

> Le flag est intégré dans une valeur plus longue. Une fois trouvé, retire les
> éléments qui l'entourent avant de soumettre. Le format attendu est `DCI{...}`.

## Description (english)
You go deeper. The network hides more than you thought.

Another DHCP option catches your attention — it contains a list of domains, but
not in a human-readable format. Claude GPT used a standard encoding that few
people know about, pulled straight from the internals of DNS.

The nanobots scanned this option and concluded it contained nothing useful.
They were wrong.

> The flag is embedded within a longer value. Once found, strip the surrounding
> elements before submitting. The expected format is `DCI{...}`.

## Solution

Solution of the challenge can be [found here](solution/README.md).
