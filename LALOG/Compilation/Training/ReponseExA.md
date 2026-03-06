# Reponse Exercice A

## Question A.1

Dans le contexte de la mémoire $\mathcal{M}$, l'état de la forme: $\mathcal{R}, Sxb~\mathcal{P}$ avec $\mathcal{R}$ les registes avant opération et $Sxb~\mathcal{P}$ le progamme, $\rightarrow$ devient apres le "pas" de calcul : $\mathcal{R}\{x \mapsto b\}, \mathcal{P}$, avec $\mathcal{R}\{x \mapsto b\}$ les nouveaux registres et $\mathcal{P}$ le programme restant à effectuer.

## Question A.2

1. Règle pour le Load ($Lix$)

$$\mathcal{M} \vdash \mathcal{R}, Lix~\mathcal{P} \rightarrow \mathcal{R}\{x \mapsto \mathcal{M}(i)\}, \mathcal{P}$$

1. Règle pour le Nand ($Nxyz$)

$$\mathcal{M} \vdash \mathcal{R}, Nxyz~\mathcal{P} \rightarrow \mathcal{R}\{z \mapsto (\mathcal{R}(x) \text{ nand } \mathcal{R}(y))\}, \mathcal{P}$$
