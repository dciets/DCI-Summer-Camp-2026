# Base Mille-itaire

## Write-up (français)

### 1. Identification

Le joueur reçoit `cipher.svg` : une suite de glyphes construits autour d'une tige verticale, avec des traits dans quatre quadrants. La référence à David A. King et à *The Ciphers of the Monks* identifie sans ambiguïté les **chiffres cisterciens**.

### 2. Pourquoi le système classique ne suffit pas

Un chiffre cistercien standard encode un entier de 1 à 9999 : chaque quadrant représente un chiffre **décimal** (TL = unités, TR = dizaines, BL = centaines, BR = milliers). Or plusieurs glyphes du `cipher.svg` contiennent des combinaisons de traits qui n'apparaissent jamais dans le système classique. Le titre — *Base Mille-itaire* — est la confirmation : on n'est pas en base 10.

### 3. Chaque quadrant est un nibble hexadécimal

Le système est étendu : chaque quadrant code une valeur de **0 à 15** (un nibble hexadécimal). Les valeurs `0x0` à `0x9` reproduisent à l'identique les chiffres cisterciens classiques 0 à 9. Les valeurs `0xA` à `0xF` sont six combinaisons inédites, absentes du système original.

![Les 16 valeurs possibles d'un quadrant](quadrant-bits.svg)

### 4. Le carnet de Claude

Les valeurs `0xA` à `0xF` ne sont pas devinables visuellement à partir du seul cistercien classique. Une commande sur le fichier joint révèle un commentaire SVG caché :

```bash
strings cipher.svg | grep -A 20 "Carnet"
```

```
  Carnet de Claude GPT / Claude GPT's notebook : page 42
  ======================================================

  [FR]
  Quadrants :
    TR -> Haut Droite (Top Right)
    TL -> Haut Gauche (Top Left)
    BR -> Bas Droite (Bottom Right)
    BL -> Bas Gauche (Bottom Left)

  Format du symbol déchiffré -> 0xFFFF -> 0xTLTRBLBR

  5 traits possibles :
    HO : horizontale, bord extérieur
    HI : horizontale, côté tige (intérieur)
    VO : verticale, bord extérieur
    D3 : diagonale vers le bas
    D4 : diagonale vers le haut

  0..9 = King

  Extension hex :
    A = HO + HI
    B = HO + D3
    D = VO + D3
    E = VO + D4
    F = saturé

  Format du symbol déchifré -> 0xFFFF -> 0xTLTRBLBR
```

Le carnet donne 5 mappings explicites (`0xA`, `0xB`, `0xD`, `0xE`, `0xF`) plus une indication forte pour `0xF` (« saturé »). Reste `0xC` à déduire — Claude l'a noté ailleurs.

### 5. Déduction de `0xC`

Inventaire des combinaisons de traits utilisées :

- 1 trait : `HO`(1), `HI`(2), `D3`(3), `D4`(4), `VO`(6)
- 2 traits standards : `HO+D4`(5), `HO+VO`(7), `HI+VO`(8)
- 2 traits extensions du carnet : `HO+HI`(A), `HO+D3`(B), `D3+VO`(D)
- 3 traits standards : `HO+HI+VO`(9)
- 5 traits saturé : `0xF`

`0xC` n'utilise donc aucune de ces combinaisons. Sur les `C(5,2) = 10` paires possibles de traits, 8 sont déjà attribuées. Reste 3 candidates : `HI+D3`, `HI+D4`, `D3+D4`. Le solveur teste les trois sur le `cipher.svg` et garde celle qui produit du texte ASCII cohérent. La bonne réponse : `0xC = HI + D4`, ce qui complète `CL` dans `DCI{CL4UD3...`.

### 6. Format du glyphe complet

L'annotation `TL TR BL BR` donne l'ordre de lecture, du nibble le plus significatif au moins significatif :

```
glyph = (TL << 12) | (TR << 8) | (BL << 4) | BR
```

Un glyphe = 16 bits = **2 octets**.

### 7. Décodage

1. Pour chaque glyphe, extraire les quatre nibbles dans l'ordre TL TR BL BR.
2. Concaténer la liste de nibbles, puis grouper par paires pour reformer les octets.
3. Si le dernier octet est `0x00`, c'est du padding (entrée de longueur impaire) — le supprimer.
4. Décoder en UTF-8.

### 8. Application au `cipher.svg` fourni

Lecture visuelle des 13 glyphes :

```
[0x4443, 0x497B, 0x434C, 0x3455, 0x4433, 0x7347, 0x6C79, 0x7068, 0x3530, 0x6632, 0x3661, 0x6433, 0x377D]
```

13 glyphes × 2 octets = 26 octets. Le dernier octet n'est pas nul, donc aucun stripping. Le décodage produit le flag.

---

## Write-up (english)

### 1. Identification

The player gets `cipher.svg`: a sequence of glyphs built around a vertical stem, with strokes in four quadrants. The reference to David A. King and *The Ciphers of the Monks* unambiguously points to **Cistercian numerals**.

### 2. Why the classical system isn't enough

A standard Cistercian numeral encodes an integer from 1 to 9999: each quadrant holds a **decimal** digit (TL = units, TR = tens, BL = hundreds, BR = thousands). But several glyphs in `cipher.svg` contain stroke combinations that never occur in the classical system. The title — *Base Mille-itaire* (*Kilotary Base*?) — confirms it: we're not in base 10.

### 3. Each quadrant is a hex nibble

The system is extended: each quadrant encodes a value from **0 to 15** (one hex nibble). Values `0x0` to `0x9` reproduce the classical Cistercian digits 0-9 exactly. Values `0xA` to `0xF` are six new combinations, absent from the original system.

![The 16 possible quadrant values](quadrant-bits.svg)

### 4. Claude's notebook

Values `0xA` to `0xF` cannot be guessed visually from the canonical Cistercian set alone. A `strings` command on the attached file reveals a hidden SVG comment:

```bash
strings cipher.svg | grep -A 20 "Carnet"
```

```
  Carnet de Claude GPT / Claude GPT's notebook : page 42
  ======================================================

  [EN]
  Quadrants :
    TR -> Top Right
    TL -> Top Left
    BR -> Bottom Right
    BL -> Bottom Left

  5 possible strokes:
    HO : horizontal, outer edge
    HI : horizontal, stem side (inner)
    VO : vertical, outer edge
    D3 : diagonal down
    D4 : diagonal up

  0..9 = King

  Hex extension:
    A = HO + HI
    B = HO + D3
    D = VO + D3
    E = VO + D4
    F = fully saturated

  Decoded symbol format -> 0xFFFF -> 0xTLTRBLBR
```

The notebook lists 5 explicit mappings (`0xA`, `0xB`, `0xD`, `0xE`, `0xF`) with a strong hint for `0xF` ("saturated"). Only `0xC` remains — Claude noted it elsewhere.

### 5. Deducing `0xC`

Inventory of stroke combinations used:

- 1 stroke: `HO`(1), `HI`(2), `D3`(3), `D4`(4), `VO`(6)
- 2-stroke canonical: `HO+D4`(5), `HO+VO`(7), `HI+VO`(8)
- 2-stroke notebook extensions: `HO+HI`(A), `HO+D3`(B), `D3+VO`(D)
- 3-stroke canonical: `HO+HI+VO`(9)
- 5-stroke saturated: `0xF`

`0xC` therefore uses none of these. Of the `C(5,2) = 10` possible 2-stroke pairs, 8 are already taken. Three candidates remain: `HI+D3`, `HI+D4`, `D3+D4`. The solver tests each against `cipher.svg` and keeps the one producing coherent ASCII text. Correct answer: `0xC = HI + D4`, completing `CL` in `DCI{CL4UD3...`.

### 6. Full glyph format

The `TL TR BL BR` annotation gives the reading order, from most significant to least significant nibble:

```
glyph = (TL << 12) | (TR << 8) | (BL << 4) | BR
```

One glyph = 16 bits = **2 bytes**.

### 7. Decoding

1. For each glyph, extract the four nibbles in TL TR BL BR order.
2. Concatenate the nibble list, then group by pairs to rebuild the bytes.
3. If the last byte is `0x00`, it is padding from an odd-length input - remove it.
4. Decode as UTF-8.

### 8. Applied to the provided `cipher.svg`

Visual reading of the 13 glyphs yields:

```
[0x4443, 0x497B, 0x434C, 0x3455, 0x4433, 0x7347, 0x6C79, 0x7068, 0x3530, 0x6632, 0x3661, 0x6433, 0x377D]
```

13 glyphs × 2 bytes = 26 bytes. The last byte is not zero, so nothing is stripped. Decoding produces the flag.

---

## Decoding with CyberChef

Paste the hex glyphs into [CyberChef](https://gchq.github.io/CyberChef/):

```
0x4443 0x497B 0x434C 0x3455 0x4433 0x7347 0x6C79 0x7068 0x3530 0x6632 0x3661 0x6433 0x377D
```

Apply **From Hex** → result is the flag.

## Flag

`DCI{CL4UD3sGlyph50f26ad37}`
