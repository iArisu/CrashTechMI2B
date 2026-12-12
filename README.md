# Crash Tech

## Prérequis

- GCC (gnu2x+)
- Un terminal linux moderne (e.g. Gnome Terminal)
- Une copie de ce dépôt


## Compiler
```sh
make clean program
```

## Exécuter

```sh
./crashTech YEAR_DATA ./data.csv
./crashTech AGE_DATA ./data.csv
./crashTech CRASH_DATA ./data.csv
./crashTech PLACE_DU_MORT ./data.csv
```

## Modes

- `YEAR_DATA`: statistiques détaillées par années
- `AGE_DATA`: pyramide des âges pour étudier par genre / par type les accidents
- `CRASH_DATA`: permet d'obtenir des informations sur un accident donné
- `PLACE_DU_MORT`: permet de voir la proportion de morts à la place du mort

La souris et le clavier sont fonctionnels. Pour quitter, il suffit d'appuyer sur le bouton "Quitter" ou de faire CTRL+C (lorsque le bouton "Quitter" existe).

Dans le cas d'une fermeture forcée, le terminal peut finir dans un état cassé, pour le récupérer, faites:

```sh
CTRL+C
CTRL+C
reset
```

## Clean

```sh
make clean
```
