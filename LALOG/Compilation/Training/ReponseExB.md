# Reponse Exercice A

## Question B.1

1. Les constantes (Bool)
    $$\mathcal{M}, \mathcal{R_x} \vdash true \rightsquigarrow S_{x1}$$
    $$\mathcal{M}, \mathcal{R_x} \vdash false \rightsquigarrow S_{x0}$$

2. Les variables (Var)
    $$\mathcal{M}, \mathcal{R_x} \vdash var \rightsquigarrow L_{(M(var))x}$$

3. Les opérations binaires
    $$\mathcal{M}, \mathcal{R_x} \vdash  (f_1 \wedge f_2)    \rightsquigarrow \text{compile}(f_1, R_x); \text{compile}(f_2, R_{(x+1)}); N_{x(x+1)x}; N_{xxx}$$
    $$\mathcal{M}, \mathcal{R_x} \vee  (f_1 \wedge f_2)    \rightsquigarrow \text{compile}(f_1, R_x); \text{compile}(f_2, R_{(x+1)}); N_{xxx}; N_{(x+1)(x+1)(x+1)}; N_{x(x+1)x}$$

    ici (x+1) represente la lettre suivante, si x = A, x+1 = B 

## Question B.2

Le resultat final sera dans $R_A$ et on suppose que $x$ se trouve dans $M_0$ et $y$ dans $M_1$. Alors la suite d'opération sera :

    - S_{A1}
    - L_{0B}
    - N_{AAA}
    - N_{BBB}
    - N_{ABA}

    - L_{1B}
    - S_{C0}
    - N_{BBB}
    - N_{CCC}
    - N_{BCB}

    -N_{ABA}
    -N_{AAA}

Je remarque que mon formalisme ne peut traiter qu'une profondeur maximale de 1 dans le pire des cas. En effet, je compile actuellement l'expression de gauche en la stockant dans un registre, puis l'expression de droite. Or, si j'ai un arbre de la forme suivante :
$$(true \wedge (true \wedge (false \wedge x)))$$
Je vais successivement stocker true dans $R_A$, true dans $R_B$, puis false dans $R_C$. À ce stade, je n'ai plus de registre disponible pour récupérer $x$ et effectuer les opérations avec les portes NAND.

Pour resoudre ce probleme je dois cree des priorité en fonction de la taille des sous arbres pour compiler en premier les feuilles et remonter dans mon arbre au lieu dans dessendre et de remplir tous les registres.
