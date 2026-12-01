# Mesurer la latence avec un téléphone (ralenti)

L'outil intégré (Réglages › Fluidité › Test de latence) mesure jusqu'à l'envoi
de l'image à l'écran. Il ne voit pas le traitement du téléviseur et de l'ampli.
Le ralenti d'un téléphone mesure tout, de la manette à la lumière de l'écran.

## Matériel

- Un téléphone qui filme au ralenti à 240 i/s (≈ 4,2 ms par image) ; 120 i/s
  marche aussi (≈ 8,3 ms par image, moins précis).
- Un pied ou un appui stable.

## Préparation

1. Téléviseur en mode Jeu (ALLM), même chaîne que d'habitude (PC → ampli → TV).
2. Dans GTA, personnage immobile face à un décor contrasté, caméra libre.
3. Placer la manette devant l'écran : le stick droit et l'écran doivent être
   dans le même cadre, bien éclairés.

## Mesure

1. Lancer l'enregistrement au ralenti.
2. Pousser franchement le stick droit d'un coup sec, relâcher, attendre 2 s.
   Recommencer 10 fois.
3. Faire la série :
   - A. Farplay sans frame gen (F4) ;
   - B. Farplay avec la frame gen FSR (réglages habituels) ;
   - C. (optionnel) PushFPS avec ses réglages habituels, pour comparer.

## Lecture de la vidéo

Pour chaque appui, avancer image par image et noter :

- l'image où le stick commence à bouger ;
- l'image où la caméra du jeu commence à tourner à l'écran.

Latence = nombre d'images entre les deux × 4,2 ms (à 240 i/s).

Garder la médiane des 10 appuis. La différence B − A est la latence ajoutée par
la frame gen de Farplay, à comparer à l'objectif de 33 ms. La valeur A seule
donne la latence de base de la chaîne (PS5, jeu à 30 i/s, réseau, téléviseur).
