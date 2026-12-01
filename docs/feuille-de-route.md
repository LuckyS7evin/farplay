# Farplay — feuille de route

État au 01/12/2026. ✅ fait · 🧪 fait, à tester · ⏳ prévu · 💤 seulement si besoin.

## Phase 3 — Frame generation (en validation)

| Élément | Origine | État |
|---|---|---|
| Frame gen interne (flux optique + interpolation, protection du HUD) | Farplay | ✅ |
| Lissage du pacing calé sur les arrivées | PushFPS | ✅ |
| Son retardé du même délai que l'image | PushFPS, smoovplay | ✅ |
| 1 % low dans l'overlay | PushFPS | ✅ |
| Déblocage de la frame gen (file, horloge par régression, correcteur d'avance borné) | Farplay | ✅ (≈60 fps distincts, latence revenue) |
| Frame gen AMD FSR 4.0.2 IA (Vulkan, SDK 2.4), choix du moteur, repli auto | AMD / PushFPS | ✅ (≈58 fps distincts, image jugée satisfaisante) |
| Coût GPU de FSR dans l'overlay (horodatage Vulkan) | Farplay | 🧪 |
| Pas d'interpolation après une perte de paquets | smoovplay | 🧪 |
| Validation : 60 fps stables, latence ajoutée ≤ 33 ms, HUD lisible | cahier des charges | ✅ (≈60 fps distincts ; réception → affichage mesuré 27 ms, p95 31 ms) |
| Pas d'interpolation sur un changement de plan (luminance 32×18 relue sans attente) | smoovplay, ConsoleEnhancer | 🧪 |
| Candidat de mouvement global (panoramiques) | ConsoleEnhancer | ⏳ |
| « Flux Farplay » pour FSR : vecteurs B→A sur grille fine (1/4 de la sortie) au lieu du flux A→B inversé (artefacts sur les cheveux) | Farplay, Lossless Scaling | 🧪 |
| Retrait de la sonde de luminosité FSR (lecture GPU synchrone) | Farplay | ✅ |
| Images répétées écartées (taille compressée), le correcteur d'horloge ajoute l'avance nécessaire pendant la baisse | smoovplay, PushFPS | 🧪 |
| Qualité du flux optique réglable (rapide / équilibrée / qualité) ; « qualité » : flux à 1/2 de la sortie (1080p), comme PushFPS | PushFPS, Lossless Scaling | 🧪 |
| Présentation VRR (immédiate, écran FreeSync / G-Sync) en option | PushFPS | 🧪 |
| Compensation de dérive libplacebo coupée (frame gen bloquée jusqu'au redémarrage) | Farplay | ✅ |
| Mode faible latence par extrapolation (option) | ConsoleEnhancer | ⏳ |
| Frame gen « éco » (simple fondu) | Asobi | 💤 |
| Piste B : RIFE via ncnn | cahier des charges | 💤 |

## Phase 4 — Interface et finitions

| Élément | Origine | État |
|---|---|---|
| Nouvelle interface, profils, assistant, diagnostic | Farplay | ✅ |
| Plus aucun écran chiaki, réglages rapides en jeu, barre du haut, animation | Farplay | 🧪 |
| Réduction des artefacts de compression (NLM) | Farplay | 🧪 |
| Couleurs nettes (chroma guidée par la luminance) | Farplay | 🧪 |
| Archive de build simple, README avec captures | Farplay | 🧪 |
| Navigation complète à la manette vérifiée partout (audit, Échap/○ partout, capture de touche) | cahier des charges | 🧪 |
| Post-traitement (F7) : contraste, saturation, vibrance (shader avant la frame gen) | cahier des charges, PushFPS | 🧪 |
| Post-traitement (F7) : LUT 3D .cube (une LUT globale : la PS5 ne transmet pas le nom du jeu) | cahier des charges | 🧪 |
| Éditeur de masque HUD | cahier des charges | ⏳ |
| Agrandisseur NIS (NVIDIA Image Scaling, MIT) au choix à côté de FSR 1 ; choix chiaki-ng, FSRCNNX et libplacebo retirés | PushFPS | 🧪 |
| Fenêtre sans barre de titre Windows : fermer / réduire / agrandir intégrés à l’interface, déplacement et redimensionnement conservés | Farplay | 🧪 |
| Anticrénelage optionnel avant agrandissement (SMAA, licence MIT) — reporté : le jeu applique déjà son TAA, un SMAA sur un flux compressé surtout adoucit ; à reconsidérer si le crénelage reste visible avec NIS | PushFPS | 💤 |
| Stabilisation des bords dans le flux fourni à FSR (type « Edge Aegis » : vecteurs du premier plan dilatés aux contours) — seulement si « Flux Farplay » apporte quelque chose à FSR | PushFPS (GPL-3.0) | 💤 |
| Petit réseau de super-résolution entraîné sur le flux PS5 (runtime Vulkan, ex. DLSSNR-AMD à évaluer) | cahier des charges | ⏳ |
| Outil de mesure de latence (appui simulé → écran) | smoovplay | 🧪 |
| Compteurs FEC / images clés dans l'overlay et le CSV | Nixani | 🧪 |
| Mode développeur (lignes techniques de l'overlay, diagnostic FSR) | Farplay | 🧪 |
| Ne pas débruiter les zones déjà plates | ConsoleEnhancer | ⏳ |
| Suppression des fichiers QML chiaki inutilisés (14 fichiers) | Farplay | 🧪 |

## À faire (liste restante)

- [~] Outil de mesure de latence (🧪 appui simulé sur le stick droit → image reçue → affichée ; latence mesurée en continu dans l'overlay)
- [ ] Mesure de latence au téléphone (ralenti 240 i/s), procédure : docs/mesure-latence-camera.md
- [~] Qualité du flux optique « Auto » (🧪 baisse si le flux dépasse ~3 ms de GPU)
- [~] Temps de décodage dans l'overlay et le CSV (🧪)
- [ ] Préréglages par profil (image + frame gen rangés dans les profils existants)
- [ ] Évaluer AMD VideoSR (AMF, Direct3D 11 : copie Vulkan → D3D11 nécessaire)
- [ ] Éditeur de masque du HUD
- [ ] Petit réseau de super-résolution entraîné sur le flux PS5
- [~] Optimisation automatique (🧪 5 configurations mesurées ~10 s, objectif image ou latence)
- [~] Menu rapide revu et pipeline GPU en jeu (F6) (🧪)
- [ ] Anticrénelage SMAA, seulement si le crénelage reste visible avec NIS

V2, avec un amendement du cahier des charges :

- [~] Nettoyeur temporel maison (🧪 Image › Upscaling, avec FSR 1 / NIS)
- [~] Upscaling temporel AMD (🧪 « FSR temporel » : FSR 4.1.2 IA / 3.1.6, vecteurs du flux Farplay, affûtage CAS)

## Plus tard

| Élément | Origine | État |
|---|---|---|
| Retard audio corrigé en douceur (±0,5–1 %) | smoovplay | 💤 |
| Cadence cible adaptative | Lossless Scaling | 💤 (le mode « Écran » s'en approche) |

| Essai 1440p/4K demandé à la PS5 | Farplay | 💤 (refus probable) |

## V2 — amendement du cahier des charges (upscalers temporels autorisés)

| Élément | Origine | Conditions | Coût estimé | Latence ajoutée |
|---|---|---|---|---|
| Nettoyeur temporel maison (images précédentes recalées par notre flux optique) | Farplay | flux optique déjà calculé par la FG | ~1 ms | aucune image d'attente |
| FSR 3.1 temporel | AMD FidelityFX (MIT) | Vulkan OK ; vecteurs = notre flux (gratuits avec la FG), profondeur constante, pas de jitter dans la source | ~1–1,5 ms | aucune image d'attente |
| FSR 4.1 temporel (ML) | AMD | à vérifier : disponibilité en Vulkan (DX12 seul de mémoire) et licence du SDK ; mêmes limites d'entrées | ~2–3 ms | aucune image d'attente |
| AMDLSS5 / DLSS 5 | Wehaveall | écarté : besoin des buffers du jeu, poids NVIDIA non redistribuables | — | — |

Les coûts sont des estimations sur RX 9070 XT, à mesurer. Comparaison prévue : nettoyeur temporel seul, FSR 3.1 et FSR 4.1, contre la chaîne actuelle (NLM + chroma + FSR 1).
