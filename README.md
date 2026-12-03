# 2627_FPGA_Avance_Correia_Ouar : Nios V et Écran Magique

## 1. Configuration matérielle

Afin de maintenir une architecture claire entre la conception matérielle et le développement logiciel, le projet est structuré en cinq répertoires distincts : `rtl` pour les sources VHDL, `synt` pour le projet Quartus, `sim` pour la simulation, `sopc` pour la configuration du système sur puce et `soft` pour le firmware en C. Le projet Quartus (`tp_nios_v.qpf` et `tp_nios_v.qsf`) a ensuite été initialisé pour le Cyclone V de la carte en y intégrant les contraintes de broches de l'horloge, du reset et des 10 LEDs.

Nous avons ensuite conçu le SoPC sous Platform Designer (sopc/nios.qsys). Il intègre un processeur Nios V/m, une mémoire On-Chip de 128 Ko pour le programme et les données, un module JTAG UART pour communiquer avec le PC, ainsi qu'un PIO de 10 bits relié aux LEDs.


Après avoir raccordé les signaux d'horloge, de reset et les bus d'instructions et de données, nous avons assigné automatiquement les adresses mémoire et configuré le vecteur de reset du processeur sur la mémoire On-Chip. Le système a enfin été généré en VHDL, ajouté au projet Quartus via le fichier `nios.qip`, puis instancié dans l'entité top-level `tp_nios_v.vhd`. La compilation s'est achevée sans erreur, permettant de flasher le FPGA avec le fichier `.sof`.

```VHDL
nios0 : entity nios.nios
    port map (
        clk_clk                          => i_clk,
        reset_reset_n                    => i_rst_n,
        pio_0_external_connection_export => o_led
    );
```

## 2. Hello World
Pour développer le firmware en C, nous avons utilisé le terminal `niosv-shell`. À partir du fichier `nios.sopcinfo` décrivant notre matériel, nous avons généré la BSP (couche d'abstraction faisant le lien entre le matériel et les pilotes C) puis le projet applicatif associé à `main.c` :

```bash
niosv-bsp -c -t=hal --sopc-info=sopc/nios.sopcinfo soft/bsp/settings.bsp
niosv-app -a=soft/app/ -b=soft/bsp/ -s=soft/app/main.c
```
<img width="1254" height="354" alt="Sortie juart-terminal Hello World" src="https://github.com/user-attachments/assets/8ce655cd-323b-4d96-9eda-4c1a274f083f" />

## 3. Chenillard

Une fois le fonctionnement de la chaîne logicielle validé, nous avons développé un chenillard sur les 10 LEDs de la carte. Pour piloter le périphérique PIO depuis le code C, nous utilisons la macro `IOWR_ALTERA_AVALON_PIO_DATA(base, data)` (définie dans `altera_avalon_pio_regs.h`) en lui fournissant l'adresse matérielle `PIO_0_BASE` générée dans `system.h`.

Dans la boucle principale, un décalage de bit (`<<`) permet de faire défiler l'état allumé d'une LED à la suivante, tandis que la fonction `usleep()` (`<unistd.h>`) introduit une temporisation suffisante pour rendre le mouvement visible à l'œil nu.


<img width="480" height="640" alt="image" src="https://github.com/user-attachments/assets/647aa1ad-4b5d-4d33-b399-bec998813cd5" />


# Petit projet

## Le niveau à bulles


L'objectif de cette partie est d'utiliser l'accéléromètre **ADXL345** (accessible en I2C) afin de mesurer l'inclinaison de la carte et d'afficher la position de la « bulle » sur les 10 LEDs.

### Ajout du bus I2C

Dans Platform Designer (`sopc/nios.qsys`), nous avons ajouté une IP **Avalon I2C (Host)** reliée au bus de données du Nios V/m, à l'horloge et au reset, puis exporté son interface série (`i2c_serial`).

Le protocole I2C fonctionnant en collecteur ouvert (*open-drain*), les lignes `SDA` et `SCL` sont bidirectionnelles (`inout`). Dans `tp_nios_v.vhd`, nous avons donc géré ces signaux à l'aide de tampons trois états : le FPGA force la ligne à `'0'` lorsque l'IP I2C demande un niveau bas, et la laisse en haute impédance (`'Z'`) le reste du temps. Après avoir ajouté les contraintes de broches correspondantes dans `tp_nios_v.qsf`, nous avons recompilé le projet, flashé le FPGA et régénéré la BSP pour intégrer les pilotes I2C (`altera_avalon_i2c.h`).

```VHDL
s_i2c_scl_in <= io_i2c_scl;
io_i2c_scl   <= '0' when s_i2c_scl_oe = '1' else 'Z';
s_i2c_sda_in <= io_i2c_sda;
io_i2c_sda   <= '0' when s_i2c_sda_oe = '1' else 'Z';
```


### Pilotage de l'ADXL345 et affichage sur les LEDs

Pour la partie logicielle, nous initialisons d'abord le contrôleur I2C (`alt_avalon_i2c_open`) et configurons l'adresse esclave de l'ADXL345. Pour valider la communication, nous lisons le registre `DEVID`, qui doit renvoyer la valeur fixe `0xE5`. Nous activons ensuite le mode mesure en écrivant dans le registre `POWER_CTL`.

Dans la boucle principale, le programme lit périodiquement les registres de données de l'axe choisi (`DATAX0`/`DATAX1` ou `DATAY0`/`DATAY1`), reconstruit la valeur signée sur 16 bits, puis la convertit en un indice compris entre `0` et `9`. La LED correspondante est alors allumée via `IOWR_ALTERA_AVALON_PIO_DATA(PIO_0_BASE, 1 << index)`, ce qui reproduit le comportement d'un niveau à bulle.

## Le retour de l'écran magique

L'objectif de cette dernière partie est de combiner le projet d'écran magique (réalisé en mineure) avec notre système Nios V, afin de pouvoir effacer l'écran simplement en retournant la carte, grâce à l'accéléromètre ADXL345.

### Intégration matérielle

Dans Platform Designer (`sopc/nios.qsys`), nous avons ajouté un nouveau périphérique **PIO de 1 bit** en sortie, relié au bus de données du Nios V/m et exporté vers le VHDL. Ce signal sert de commande d'effacement pour le module de l'écran magique.

Dans `tp_nios_v.vhd`, nous avons ensuite instancié le bloc de l'écran magique aux côtés du Nios V, puis connecté la sortie du PIO directement à l'entrée d'effacement de l'écran. Après avoir ajouté les contraintes de broches nécessaires (encodeurs rotatifs, sortie vidéo) dans `tp_nios_v.qsf`, nous avons recompilé le design complet, flashé le FPGA et mis à jour la BSP.

### Détection du retournement côté logiciel

Côté logiciel, le programme lit en continu l'accélération sur l'axe Z (`DATAZ0` / `DATAZ1`) de l'ADXL345. Lorsque la carte est à l'endroit, la gravité mesurée sur l'axe Z reste positive ; dès qu'elle est retournée, cette valeur devient négative et passe sous un seuil prédéfini.

Lorsque cette condition est détectée, le Nios V génère une impulsion sur le PIO d'effacement (`IOWR_ALTERA_AVALON_PIO_DATA`) afin de remettre à zéro la mémoire vidéo de l'écran magique, avant de repasser le signal à `0` pour permettre à l'utilisateur de dessiner à nouveau.
