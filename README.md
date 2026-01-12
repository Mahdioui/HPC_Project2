# Simulation de Propagation d'Épidémie par Calcul Haute Performance (HPC)

Ce projet implémente une simulation stochastique de propagation virale basée sur le modèle **SEIRD** (Susceptible-Exposed-Infected-Recovered-Dead), optimisée pour les supercalculateurs grâce au parallélisme hybride **MPI + OpenMP**.

## 🔬 Modèle Scientifique : SEIRD

La simulation modélise une population sur une grille bidimensionnelle où chaque cellule représente un individu. L'évolution de l'épidémie est régie par des transitions probabilistes entre 5 états distincts :

1.  **Susceptible (S)** : Individu sain, n'ayant jamais contracté le virus.
    - *Transition* : $S \to E$
    - *Facteur* : **Taux de Transmission ($\beta$)**. La probabilité d'infection dépend du nombre de voisins infectés ($N_{inf}$).
    - $P(S \to E) \approx 1 - (1-\beta)^{N_{inf}}$

2.  **Exposé (E)** : Individu infecté mais en période d'incubation (non contagieux).
    - *Transition* : $E \to I$
    - *Facteur* : **Taux d'Incubation ($\sigma$)**. Inversement proportionnel à la durée moyenne d'incubation.

3.  **Infecté (I)** : Individu contagieux, capable de transmettre le virus à ses voisins (Moore, 8 voisins).
    - *Transition* : $I \to R$ ou $I \to D$

4.  **Rétabli (R)** : Individu guéri et immunisé (ne peut plus être infecté).
    - *Facteur* : **Taux de Guérison ($\gamma$)**.

5.  **Décédé (D)** : Individu décédé des suites de la maladie.
    - *Facteur* : **Taux de Mortalité ($\mu$)**.

---

## 💻 Architecture Technique (HPC)

Pour simuler des populations massives en temps raisonnable, nous utilisons une approche **HPC (High Performance Computing)** :

### 1. Parallélisme Distribué (MPI)
Nous utilisons **MPI (Message Passing Interface)** pour répartir la charge de calcul sur plusieurs nœuds ou processus.
- **Décomposition de Domaine** : La grille globale est découpée en **bandes horizontales**. Chaque processus (Rank) est responsable d'une sous-section de la grille.
- **Cellules Fantômes (Halo Exchange)** : Pour calculer l'état des cellules aux frontières d'une bande, un processus a besoin de savoir si les voisins (gérés par un autre processus) sont infectés.
    - Nous ajoutons une ligne "fantôme" en haut et en bas de chaque bande locale.
    - À chaque pas de temps, nous utilisons des communications non-bloquantes (`MPI_Isend` / `MPI_Irecv`) pour échanger ces lignes frontières entre processus voisins.

### 2. Parallélisme Partagé (OpenMP)
Au sein de chaque processus MPI, nous utilisons **OpenMP** pour paralléliser les boucles de calcul.
- Les directives `#pragma omp parallel for` permettent de distribuer la mise à jour des cellules sur tous les cœurs CPU disponibles d'un nœud.
- Cela permet un gain de performance significatif (Speedup) sur les architectures multi-cœurs modernes.

### 3. E/S Parallèles (MPI I/O)
L'écriture des résultats (états de la grille) est un goulot d'étranglement potentiel.
- Nous utilisons `MPI_File_write_at_all` pour que tous les processus écrivent simultanément dans un fichier binaire unique (`.bin`) à des offsets calculés, évitant ainsi de passer par un processus maître unique.

---

## 🛠️ Installation et Utilisation

### Prérequis
- Système Linux ou WSL (Windows Subsystem for Linux).
- Compilateur C (GCC) avec support OpenMP.
- Bibliothèque MPI (OpenMPI).
- Python 3 + Streamlit, NumPy, Matplotlib.

### Compilation
Depuis le terminal (WSL) :
```bash
export OMPI_CC=gcc
make clean
make
```
Ceci génère l'exécutable `epidemic_sim`.

### Visualisation Interactive
Nous fournissons un tableau de bord **Streamlit** pour piloter la simulation et visualiser les résultats sans toucher au code C.

```powershell
# Depuis Windows PowerShell
streamlit run dashboard.py
```
**Fonctionnalités du Dashboard :**
- **Paramètres** : Ajustez $\beta$, $\gamma$, $\mu$, la taille de la grille (min. 20x20) et le nombre d'étapes.
- **Carte en Temps Réel** : Visualisez la propagation (Blanc=S, Jaune=E, Rouge=I, Vert=R, Noir=D).
- **Courbes** : Suivez l'évolution des courbes de population.

---

## 📂 Structure du Projet
- `src/` : Code source C (Noyau HPC).
- `scripts/` : Scripts de visualisation (génération de MP4).
- `config/` : Fichiers de configuration générés.
- `dashboard.py` : Interface utilisateur.
