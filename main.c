#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include "system.h"
#include "altera_avalon_pio_regs.h"
#include "altera_avalon_i2c.h"

#define ADXL345_ADDR      0x53   // Adresse I2C (SDO = 0)
#define REG_DEVID         0x00   // Registre d'identification (doit renvoyer 0xE5)
#define REG_POWER_CTL     0x2D   // Contrôle d'alimentation (bit 3 = Measure)
#define REG_DATAX0        0x32   // Premier registre de données (X0, X1, Y0, Y1, Z0, Z1)
#define SEUIL_RETOURNE_Z  (-150) // Seuil négatif sur Z (~ -0.6g) pour détecter le retournement

int main(void)
{
    ALT_AVALON_I2C_DEV_t *i2c_dev;
    uint8_t txbuffer[2];
    uint8_t rxbuffer[6];
    int16_t x, y, z;

    // État initial : pas d'effacement de l'écran magique
    IOWR_ALTERA_AVALON_PIO_DATA(PIO_1_BASE, 0);

    // 1. Initialisation du contrôleur I2C
    i2c_dev = alt_avalon_i2c_open(I2C_0_NAME);
    if (i2c_dev == NULL) {
        printf("Erreur : impossible d'ouvrir %s\n", I2C_0_NAME);
        return -1;
    }
    alt_avalon_i2c_master_target_set(i2c_dev, ADXL345_ADDR);


    txbuffer[0] = REG_DEVID;
    alt_avalon_i2c_master_tx_rx(i2c_dev, txbuffer, 1, rxbuffer, 1, ALT_AVALON_I2C_NO_INTERRUPTS);
    printf("DEVID = 0x%02X\n", rxbuffer[0]);

    txbuffer[0] = REG_POWER_CTL;
    txbuffer[1] = 0x08;
    alt_avalon_i2c_master_tx(i2c_dev, txbuffer, 2, ALT_AVALON_I2C_NO_INTERRUPTS);

    while (1)
    {
        // 4. Lecture simultanée des 6 octets d'accélération (DATAX0 à DATAZ1)
        txbuffer[0] = REG_DATAX0;
        alt_avalon_i2c_master_tx_rx(i2c_dev, txbuffer, 1, rxbuffer, 6, ALT_AVALON_I2C_NO_INTERRUPTS);

        x = (int16_t)((rxbuffer[1] << 8) | rxbuffer[0]);
        y = (int16_t)((rxbuffer[3] << 8) | rxbuffer[2]);
        z = (int16_t)((rxbuffer[5] << 8) | rxbuffer[4]);

        int index = 4 + (x / 55);
        if (index < 0) index = 0;
        if (index > 9) index = 9;
        IOWR_ALTERA_AVALON_PIO_DATA(PIO_0_BASE, (1 << index));

        if (z < SEUIL_RETOURNE_Z) {
            IOWR_ALTERA_AVALON_PIO_DATA(PIO_1_BASE, 1); // Active l'effacement
            usleep(100000);                             // Impulsion de 100 ms
            IOWR_ALTERA_AVALON_PIO_DATA(PIO_1_BASE, 0); // Repasse à 0 pour redessiner
        }

        usleep(50000); // Période d'échantillonnage de 50 ms
    }

    return 0;
}