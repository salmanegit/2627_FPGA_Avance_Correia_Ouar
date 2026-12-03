# 2627_FPGA_Avance_Correia_Ouar : Nios V et Écran Magique

## 1. Mise en place du projet et du soft-processeur

Afin de maintenir une architecture claire entre la conception matérielle et le développement logiciel, le projet est structuré en cinq répertoires distincts : `rtl` pour les sources VHDL, `synt` pour le projet Quartus, `sim` pour la simulation, `sopc` pour la configuration du système sur puce et `soft` pour le firmware en C. Le projet Quartus (`tp_nios_v.qpf` et `tp_nios_v.qsf`) a ensuite été initialisé pour le Cyclone V de la carte en y intégrant les contraintes de broches de l'horloge, du reset et des 10 LEDs.

Nous avons ensuite conçu le SoPC sous Platform Designer (sopc/nios.qsys). Il intègre un processeur Nios V/m, une mémoire On-Chip de 128 Ko pour le programme et les données, un module JTAG UART pour communiquer avec le PC, ainsi qu'un PIO de 10 bits relié aux LEDs.

```VHDL
nios0 : entity nios.nios
    port map (
        clk_clk                          => i_clk,
        reset_reset_n                    => i_rst_n,
        pio_0_external_connection_export => o_led
    );
```

Après avoir raccordé les signaux d'horloge, de reset et les bus d'instructions et de données, nous avons assigné automatiquement les adresses mémoire et configuré le vecteur de reset du processeur sur la mémoire On-Chip. Le système a enfin été généré en VHDL, ajouté au projet Quartus via le fichier `nios.qip`, puis instancié dans l'entité top-level `tp_nios_v.vhd`. La compilation s'est achevée sans erreur, permettant de flasher le FPGA avec le fichier `.sof`.


## Hello World
Pour développer le firmware en C, nous avons utilisé le terminal `niosv-shell`. À partir du fichier `nios.sopcinfo` décrivant notre matériel, nous avons généré la BSP (couche d'abstraction faisant le lien entre le matériel et les pilotes C) puis le projet applicatif associé à `main.c` :

```bash
niosv-bsp -c -t=hal --sopc-info=sopc/nios.sopcinfo soft/bsp/settings.bsp
niosv-app -a=soft/app/ -b=soft/bsp/ -s=soft/app/main.c
```

## Chenillard







