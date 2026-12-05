# SkyCGP — Rapport de projet

**Auteurs :** Niels FORT, Alexandre PARESY  
**Cadre :** Projet d'informatique graphique — bibliothèque CGP (OpenGL 3.3)

---

![Capture d'écran de SkyCGP](assets/skycgp.png)

---

## 1. Vue d'ensemble

SkyCGP est une scène 3D interactive construite autour d'un paysage procédural : un terrain aléatoire
montagneux habité de châteaux, d'arbres et de rochers, traversé par un dragon en vol, soumis à
un cycle jour-nuit complet. L'ensemble repose sur la bibliothèque CGP, couche C++ légère au
dessus d'OpenGL 3.3, et sur des shaders GLSL.

---

## 2. Génération procédurale du terrain

### 2.1 Bruit de Perlin et heightmap

Le terrain est une grille régulière dont la hauteur est calculée par superposition de plusieurs
octaves de bruit de Perlin. Chaque octave double la fréquence spatiale et réduit l'amplitude
d'un facteur de persistance, produisant un relief naturel à plusieurs échelles. Nous faisons attention à choisir nos coefficients de telle sorte que le terrain puisse être explorable par un joueur à la première personne. De plus, nous limitons les hauteurs extrémales à l'aide de bruits de Perlins définissant les hauteurs minimales et extrémales. Cela donne un terrain relativement vallonneux.

La montagne centrale est obtenue par une déformation additionnelle : une enveloppe radialement
symétrique centrée sur le sommet $(600, 0)$, au nord de façon déterministe, élève l'altitude en suivant une courbe en cloche (une Gaussienne),
puis un terme de *ridged noise*, $|noise| $ renversé, y ajoute des arêtes rocheuses plutôt
qu'un dôme lisse :

```glsl
float ridge = 1.0 - abs(fbm(p * freq));
height += ridge * ridge * weight;
```

Le résultat est un volcan tronqué dont les flancs présentent des crêtes saillantes, contrastant
visuellement avec les plaines environnantes générées par un bruit classique.

### 2.2 Peuplement du paysage

La scène comprend également un lac, placé de façon déterministe dans une dépression du terrain
au sud-ouest. Son emplacement est connu à la génération et sert de contrainte d'exclusion pour
les autres éléments.

Les positions des châteaux, arbres et rochers sont tirées aléatoirement tout en respectant des
contraintes spatiales gérées dans `terrain.cpp` :

- **Châteaux** : positions contraintes pour éviter la montagne, le lac et leurs abords immédiats.
- **Arbres** : Les positions, orientations autour de $z$ et légères variations
  d'échelle sont tous tirés aléatoirement. Leur placement est rejeté à l'intérieur d'un disque de
  rayon 220 autour de chaque château, sur la zone du lac, et sur les pentes trop prononcées.
- **Rochers** : cubes à l'échelle non uniforme selon les trois axes, orientés aléatoirement autour
  de $z$, concentrés sur les zones rocailleuses selon un masque de hauteur.

---

## 3. Architecture des châteaux

Chaque château est un polygone convexe à 8–12 sommets tirés aléatoirement sur un cercle de
rayon variable. Des sommets peuvent être retirés aléatoirement pour briser la symétrie et donner un plus grand nombre de formes possible. Pour chaque côté du
polygone sont construits :

- une tour cylindrique à chaque coin, étirée en hauteur pour suivre le terrain ;
- un segment de mur reliant deux tours adjacentes, redimensionné dynamiquement
  (`scaling_xyz`) pour couvrir la dénivelée entre les deux extrémités ;
- des toits coniques (shader transparent pour l'effet neige, shader opaque pour tuiles).

La hauteur des tours est calculée pour que les remparts restent au-dessus du sol même sur
terrain accidenté.

---

## 4. Caméra et physique du joueur

Le projet expose deux modes de caméra :

- **Mode exploration (first-person)** : le joueur se déplace au sol, soumis à la gravité. La
  hauteur de la caméra est maintenue à `terrain_height + eps/2` via une boucle de gravité
  discrète appliquée à chaque frame. Un saut est possible depuis le sol (touche Espace).
- **Mode créatif** : vitesse de déplacement augmentée, gravité désactivée, vol libre.

La gravité est intentionnellement simple — une décélération constante sur $z$ avec détection
d'impact au sol — ce qui suffit pour un mouvement convaincant sans moteur physique dédié.
Néanmoins, des voies d'approfondissement possible pourraient inclure d'autres entités soumises à la gravité, ainsi que d'autres forces entre ces entités, ou bien l'implémentation de collisions plus complexes.

---

## 5. Rendu et éclairage

### 5.1 Modèle d'illumination

Tous les objets de la scène sont éclairés selon le modèle de Phong, calculé dans chaque
fragment shader. La couleur finale d'un fragment est :

$$C = (K_a + K_d \cdot \max(\mathbf{N} \cdot \mathbf{L},\, 0)) \cdot C_\text{obj}
     + K_s \cdot (\mathbf{R} \cdot \mathbf{V})^n$$

où $\mathbf{L}$ est la direction vers la source lumineuse, $\mathbf{N}$ la normale interpolée,
$\mathbf{R}$ la réflexion de $\mathbf{L}$ et $\mathbf{V}$ la direction vers la caméra.
Les coefficients $K_a$, $K_d$, $K_s$ et l'exposant $n$ sont définis par matériau.

La source est positionnelle : de jour, sa position est `sun_direction * 800` (très éloignée,
donc quasi directionnelle) ; de nuit, elle est fixée à $(0, 0, 500)$ pour simuler un éclairage
ambiant faible. La luminosité globale est ensuite modulée :

```glsl
color_shading *= mix(0.35, 1.0, light_intensity);
```

Ce facteur assure une luminosité résiduelle de 35 % la nuit — suffisante pour distinguer le
paysage sans surcharger la scène.

### 5.2 Textures et matériaux du terrain

Le terrain combine trois textures selon deux critères :

- **Distance horizontale à la montagne** : les zones proches du sommet $(600, 0)$ reçoivent une
  texture rocheuse escarpée ; les plaines éloignées utilisent une texture de sol plus lisse.
  La transition est un `smoothstep` entre les distances 150 et 400.
- **Altitude** : en dessous de $z = -45$ (niveau du lac), la texture rocheuse domine ; au-dessus
  de $z = -10$, la texture enneigée prend le relais ; entre les deux, un `smoothstep` assure le
  fondu.

Les objets (tours, murs, arbres) utilisent leurs propres textures avec des coefficients Phong
ajustés — spéculaire nul sur la végétation, légèrement présent sur la pierre.

### 5.3 Cycle jour-nuit et skybox

Un cycle de 60 secondes (paramétrable) pilote l'ensemble de la scène. La structure
`day_night_cycle` expose la direction et l'intensité du soleil (élévation sinusoïdale) et le
scalaire `light_intensity` $\in [0, 1]$ injecté comme uniform dans tous les shaders.

La skybox est remplacée sur transition jour/nuit. Pendant le crépuscule, une teinte sombre est
appliquée progressivement au cubemap via `alpha_color_blending` pour éviter un basculement
brutal. La skybox effectue également une rotation lente continue, deux fois plus rapide la nuit.

### 5.4 Astres et effets atmosphériques

Le **soleil** est un billboard carré en blending additif ; son fragment shader produit un
dégradé radial dont la teinte évolue avec `sun_elevation`, du blanc au jaune-orangé au lever et
coucher. Les **deux lunes** suivent des trajectoires légèrement décalées et s'estompent à l'aube
via un smoothstep sur leur canal alpha.

L'**aurore boréale** est un grand quadrilatère vertical en world-space, rendu en blending
additif. Son fragment shader superpose plusieurs couches de bruit `fbm` déphasées et animées
dans le temps pour produire des rideaux ondulants lumineux, visibles uniquement la nuit.

### 5.5 Brouillard et cohérence visuelle

Un brouillard exponentiel est appliqué dans tous les shaders d'objets :

```glsl
float fog_factor = exp(-fog_density * dist);
color_shading = mix(fog_color, color_shading, fog_factor);
```

La couleur cible du brouillard est interpolée entre un bleu nuit $(0.05, 0.07, 0.12)$ et un
gris ciel de jour $(0.72, 0.80, 0.88)$ selon `light_intensity`, pour rester cohérente avec
l'horizon de la skybox à toute heure. Un second brouillard spatial localisé dans la bande
d'altitude des nuages dissout les faces de terrain visibles en silhouette à travers eux,
évitant ainsi le coût d'un rendu volumétrique.

### 5.6 Lac et réflexion

Le lac est un quadrilatère plan positionné à la cote $z = -45$, visible là où le terrain
s'enfonce sous cette hauteur. Il est rendu en deux passes : une première passe capture la scène
avec une caméra réfléchie par rapport au plan d'eau dans un framebuffer dédié ; la seconde
affiche le lac en blending alpha semi-transparent en projetant cette texture de réflexion.

---

## 6. Animation procédurale : le dragon

### 6.1 Modélisation et découpe sous Blender

Le mesh du dragon provient d'un modèle existant. Une étape de découpe dans Blender a été
nécessaire pour isoler quatre sous-meshes indépendants : le corps, la membrane alaire, et les
deux os d'aile (gauche/droite). Cette séparation est la condition sine qua non d'une animation
par transformations rigides distinctes.

### 6.2 Trajectoire

Le dragon suit une orbite elliptique autour du sommet $(600, 0)$ avec une vitesse non uniforme :

```cpp
float angle = raw + 0.42f * std::sin(raw);
```

Ce terme correctif ralentit le dragon sur la face proche (visible depuis le spawn) et
l'accélère sur la face arrière, sans discontinuité de vitesse.

### 6.3 Battement d'ailes

Les os d'aile sont animés par rotations rigides opposées autour de l'axe local $x$ :
`+flap` pour l'aile gauche (sommet $+y$), `-flap` pour l'aile droite (sommet $-y$).

La membrane recouvre les deux ailes et ne peut pas être animée correctement par une rotation
rigide unique. Elle est rendue avec un vertex shader dédié appliquant une déformation en tente
(*tent deformation*) dans l'espace objet :

```glsl
pos.z += abs(pos.y) * sin(wing_flap);
```

Cette formule lève les deux extrémités ($\pm y$) de façon symétrique, en accord exact avec le
déplacement des os. L'uniforme `wing_flap` est transmis au shader via `uniform_generic_structure`.

---

## 7. Pistes non explorées

Plusieurs fonctionnalités ont été identifiées mais n'ont pu être développées faute de temps :

- **Système de combat** entre le joueur et le dragon (gestion de vie, attaques au sol).
- **Interactions joueur-obstacle** : collision avec les murs de châteaux, chute depuis un
  rempart, ouverture de portes.
- **Intelligence artificielle du dragon** : poursuite du joueur, aggro sur seuil de distance,
  comportement de patrouille alternatif.
- **Génération d'ennemis procéduraux** : spawn aléatoire sur le terrain, mouvement par
  steering behaviors (seek, flee, wander).
- **Post-processing** : bloom sur le soleil et les lunes, vignette nocturne, aberration
  chromatique au lever du jour.
- **Terrain adaptatif** : niveau de détail (LOD) selon la distance à la caméra pour permettre
  un terrain plus grand sans surcoût de rendu.

---

