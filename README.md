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





