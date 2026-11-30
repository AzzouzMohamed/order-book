# Guide du projet (en français)

Ce guide explique le projet pas à pas, pour pouvoir le présenter en entretien.

## 1. C'est quoi un carnet d'ordres ?

Sur une bourse, des acheteurs et des vendeurs envoient des **ordres à cours limité** :

* « J'**achète** 100 actions à **10,00 €** maximum »
* « Je **vends** 50 actions à **10,20 €** minimum »

Le carnet d'ordres garde tous les ordres qui n'ont pas encore trouvé de contrepartie :

```
  VENTES (asks)    10,20  x 60     ← le vendeur le moins cher est en bas
                   10,10  x 30     ← meilleure offre de vente (best ask)
  ------------------------------   ← le "spread" = écart entre les deux
  ACHATS (bids)    10,00  x 100    ← meilleure offre d'achat (best bid)
                    9,95  x 80
```

Tant que le meilleur acheteur paie moins que le meilleur vendeur (10,00 < 10,10), personne
n'échange. Quand un nouvel ordre **croise** les prix, un échange (**trade**) a lieu.

## 2. Les règles de matching

Exemple : quelqu'un envoie « VENDRE 120 à 9,98 minimum ».

1. **Priorité prix** : on regarde le meilleur acheteur (10,00). Il paie plus que 9,98,
   donc ça croise : trade de 100 à **10,00**.
2. **Prix du trade** : c'est le prix de l'ordre **déjà présent** dans le carnet (10,00),
   pas celui du nouvel ordre. Celui qui attendait obtient son prix.
3. Il reste 20 à vendre. Le prochain acheteur est à 9,95 < 9,98 : ça ne croise plus.
4. **Reste** : les 20 restants vont dans le carnet, côté ventes, à 9,98.

**Priorité temps** : si deux acheteurs sont au même prix, le premier arrivé passe en premier
(file d'attente FIFO, comme à la boulangerie).

## 3. Les structures de données

```cpp
std::map<Price, std::deque<Order>, std::greater<Price>> bids_;   // achats
std::map<Price, std::deque<Order>> asks_;                        // ventes
```

* **`std::map`** est un arbre de recherche équilibré (arbre rouge-noir) : les clés (prix)
  restent **triées**. `begin()` donne donc toujours le meilleur prix, en O(1).
  Trouver ou insérer un prix coûte O(log n).
* Pour les **achats**, le meilleur prix est le **plus haut**, d'où `std::greater` (tri décroissant).
  Pour les **ventes**, c'est le **plus bas**, d'où le tri croissant par défaut.
* **`std::deque<Order>`** : la file d'attente des ordres à un même prix. On ajoute à la fin
  (`push_back`) et on retire au début (`pop_front`), les deux en O(1). C'est la priorité temps.

**Question d'entretien probable :** « Pourquoi pas un `std::vector` trié ? »
Insérer au milieu d'un vector coûte O(n) (il faut décaler les éléments). Une map insère en O(log n).

**Pourquoi pas `std::unordered_map` ?** Elle ne trie pas les clés : on ne pourrait pas trouver
le meilleur prix rapidement.

## 4. Le cœur du code : `match()`

```cpp
while (incoming.quantity > 0 && !oppositeSide.empty() &&
       pricesCross(oppositeSide.begin()->first)) {
    // 1. prendre le meilleur niveau de prix et l'ordre le plus ancien
    // 2. quantité échangée = min(ce qui reste à l'un, ce qui reste à l'autre)
    // 3. enregistrer le trade au prix de l'ordre déjà présent
    // 4. diminuer les deux quantités
    // 5. retirer l'ordre s'il est complet, et le niveau de prix s'il est vide
}
```

La boucle s'arrête dans trois cas : le nouvel ordre est entièrement exécuté, il n'y a plus
personne en face, ou les prix ne se croisent plus.

**Pourquoi un template ?** `bids_` et `asks_` n'ont pas le même type, car leur comparateur
est différent (`std::greater` contre `std::less`). Le template permet d'écrire la boucle une
seule fois pour les deux côtés.

## 5. Pourquoi les prix sont en centimes

```cpp
0.1 + 0.2 == 0.3   // false en double !
```

Un `double` ne représente pas 0,10 exactement (il est stocké en binaire). En finance, on évite
donc les `double` pour les prix et les montants. Ici, 10,50 € est stocké comme l'entier `1050`.

## 6. Les tests

16 tests GoogleTest vérifient chaque règle séparément : carnet vide, ordres qui ne croisent pas,
exécution complète, exécution partielle, prix du trade, priorité prix, priorité temps, balayage
de plusieurs niveaux de prix, prix limite qui arrête le balayage, entrées invalides, affichage.

Chaque test suit le même schéma : on prépare le carnet, on envoie un ordre, on vérifie les trades
et l'état du carnet.

## 7. Exercices pour s'approprier le projet

Fais-les toi-même : c'est la meilleure préparation à l'entretien.

1. **Annuler un ordre** : `bool cancel(OrderId id)`. Indice : il faut savoir où se trouve
   l'ordre. Une solution simple parcourt le carnet. Une solution rapide garde une
   `std::unordered_map<OrderId, ...>` qui donne le côté et le prix de chaque ordre.
2. **Ordre au marché** : un ordre sans prix limite qui prend tout ce qui est disponible.
   Indice : c'est un ordre à cours limité avec un prix « infini », mais le reste ne doit
   **pas** aller dans le carnet.
3. **Commande `SPREAD`** : afficher `bestAsk - bestBid`.

Pour chaque exercice : écris d'abord le test, puis le code.

## 8. Pitch de 2 minutes pour l'entretien

> « J'ai codé en C++17 un carnet d'ordres avec priorité prix-temps, le composant central d'une
> plateforme de trading. Chaque côté du carnet est une `std::map` triée par prix, avec une
> `std::deque` par niveau de prix pour la priorité temps. Le meilleur prix est donc toujours
> accessible en O(1), et l'ajout d'un ordre coûte O(log n). Les prix sont stockés en centimes
> entiers pour éviter les erreurs d'arrondi des `double`. La logique est séparée de l'interface
> en ligne de commande, et 16 tests unitaires GoogleTest vérifient chaque règle de matching. La
> prochaine étape serait l'annulation d'ordres en O(1) avec une table de hachage d'index. »
