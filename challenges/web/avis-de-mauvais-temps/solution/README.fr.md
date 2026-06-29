# Avis de mauvais temps — Write-up

## Flag

`DCI{m3730c4pr1c13u53m4150nc0n71nu3_29caf019446e}`

## Catégorie & difficulté

Web · difficile · OData injection (vraisemblance OWASP API1 — Broken Object Property Level Authorization, mais côté query plutôt que côté projection).

## Reconnaissance

Le site `https://avis-de-mauvais-temps.<domaine>` affiche un horaire bilingue d'activités intérieures avec une bannière d'« avis de mauvais temps ». Le bas de page glisse un détail discret :

> Système d'horaire propulsé par **Camp O'Data v4.2** — le meilleur système de gestion de camp de l'été depuis 2020.

Le nom du produit (« O'Data ») est le clin d'œil. L'inspecteur réseau (DevTools → Network) confirme rapidement qu'il s'agit bien d'une API OData :

```
GET /odata/Activities?$select=id,day,time,name,location,capacity,isCancelled&$top=200
```

Réponse :

```json
{
  "@odata.context": "$metadata#Activities",
  "value": [ {"id": 1, "day": "Lundi", ...}, ... ]
}
```

Le préfixe `$metadata` est l'indice canonique OData. On le sollicite directement.

## $metadata — découvrir le schéma

```
GET /odata/$metadata
```

Renvoie un EDM XML qui déclare **deux** types d'entité :

- `Activity` (id, day, time, name, location, capacity, isCancelled)
- `Remark` (id, activityId, author, content, **isInternal**)

Et une navigation `Activity → RelatedRemarks: Collection(Remark)`.

Le front n'a jamais montré de remarques. Surtout, la propriété `isInternal` suggère qu'il existe un sous-ensemble de remarques **non publiques** — rien dans la page publique ne le laissait deviner, c'est le schéma OData qui trahit leur existence. Et une fois qu'on regarde les remarques publiques (via `$expand`, juste après), la remarque #1 sur l'activité « Atelier d'écriture » confirme la piste :

> « Voir les remarques internes du responsable pour la liste du matériel à risque. »

## Tentative directe — l'entité Remarks est verrouillée

```
GET /odata/Remarks  →  403 Forbidden
```

Le set d'entités est protégé. Mais le `$metadata` confirme que `Activity.RelatedRemarks` reste exposé.

## $expand — premier mur

```
GET /odata/Activities?$expand=RelatedRemarks
```

Renvoie chaque activité avec, au maximum, une remarque publique anodine. Aucune trace d'une remarque interne. Apparemment c'est verrouillé… **sauf que** `$expand` est filtré côté projection (un interceptor de réponse retire les remarques `isInternal=true` avant la sérialisation). C'est *ce* contrôle qui est buggé.

## $filter avec lambda — le bypass

Les lambdas OData (`any()`, `all()`) s'évaluent **dans le moteur de filtre**, en amont de l'interceptor de projection. Le filtre voit donc *toutes* les remarques, y compris les internes. On peut s'en servir comme oracle booléen :

```
GET /odata/Activities?$filter=RelatedRemarks/any(r: startswith(r/content, 'DCI%7B'))
                    &$select=id,name&$top=1
```

→ Retourne l'activité #2 (`Cinéma — courts métrages québécois`). Cela confirme qu'au moins une remarque interne commence par `DCI{`.

Avec un mauvais préfixe (`DCI{z`), la liste est vide. Oracle binaire propre.

## Extraction caractère par caractère

```
function probe(prefix):
    return GET /odata/Activities?$filter=RelatedRemarks/any(r: startswith(r/content, '<prefix>'))
                                &$select=id&$top=1
           .value.length > 0

flag = "DCI{"
while not flag.endswith('}'):
    for c in alphabet:
        if probe(flag + c):
            flag += c
            break
return flag
```

Alphabet utile : minuscules, majuscules, chiffres, `_`, `-`, `{`, `}`, plus quelques signes. Penser à URL-encoder `{` → `%7B` et `}` → `%7D` (le parseur OData rejette les littéraux non encodés).

Un solveur automatisé tourne en **moins d'une seconde** contre le service. Voir [`solve.js`](solve.js) pour l'implémentation complète :

```
node solve.js https://avis-de-mauvais-temps.<domaine>
→ DCI{m3730c4pr1c13u53m4150nc0n71nu3_29caf019446e}
```

## Pourquoi ce bug est plausible

C'est le pendant OData/REST d'une erreur classique en GraphQL : la sanitization se fait au moment de la sérialisation (suppression des champs `isInternal=true`) alors que les filtres opèrent en amont sur les données brutes. Le développeur a verrouillé l'`EntitySet` direct (`/Remarks` → 403) et masque les remarques internes lors de l'expansion — mais a oublié que `$filter` peut traverser la navigation et y appliquer des prédicats arbitraires.

## Mitigations

1. Appliquer la même politique d'authz côté **query layer**, pas seulement côté projection : filtrer le set `Remarks` selon le contexte de l'appelant avant que `$filter` ne le voie.
2. Refuser les lambdas (`any`/`all`) sur les navigations qui pointent vers des entités contenant des champs sensibles.
3. Mieux : sortir le champ `content` des remarques internes du même modèle. Stocker les remarques internes dans une table séparée, jamais navigable depuis l'EDM public.
