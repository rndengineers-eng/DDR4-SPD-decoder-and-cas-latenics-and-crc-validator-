#include "spd_crc.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SPD_SIZE 512U

#define SPD_BYTE_CAS_0 20U
#define SPD_BYTE_CAS_1 21U
#define SPD_BYTE_CAS_2 22U
#define SPD_BYTE_CAS_3 23U

static void WriteBaseCrc( uint8_t *spd) 
{
    uint16_t crc;

    crc = SPD_Crc16(spd, 126U);

    spd[126] = (uint8_t)(crc & 0xFFU); 

    spd[127] = (uint8_t)((crc >> 8U) & 0xFFU);
}

static void WriteBlock1Crc(uint8_t *spd) 
{
    uint16_t crc;

    crc = SPD_Crc16(&spd[128], 126U);

    spd[254] = (uint8_t) (crc & 0xFFU); 

    spd[255] = (uint8_t)((crc >> 8U) & 0xFFU);
}

int main(void)
{
    static const uint8_t known_data[] = "123456789";

    uint8_t spd[SPD_SIZE];

    uint16_t calculated;
    uint16_t stored;
    uint16_t crc;

    printf(
        "-----------------------------------------\n");

    printf(
        " DDR4 CRC + CAS REGRESSION TESTS\n");

    printf(
        "---------------------------------------------\n"); 



    crc = SPD_Crc16(known_data, 9U);

    if (crc != 0x31C3U)
    {
        printf(
            "Known CRC vector           : FAIL\n");

        return 1;
    }

    printf(
        "Known CRC vector           : PASS\n");


    memset(spd, 0, sizeof(spd));


    spd[128] = 0x11U;

    spd[129] = 0x22U;

    spd[130] = 0x33U;

    spd[131] = 0x44U;

    spd[SPD_BYTE_CAS_0] = 0x00U;

    spd[SPD_BYTE_CAS_1] = 0xD4U;

    spd[SPD_BYTE_CAS_2] = 0x00U;

    spd[SPD_BYTE_CAS_3] = 0x00U;

    WriteBaseCrc(spd);

    WriteBlock1Crc(spd);

    if (!SPD_VerifyBaseCrc(spd, sizeof(spd), &calculated, &stored))
    {
        printf(
            "Base CRC test             : FAIL\n");

        return 1;
    }

    if (calculated != stored)
    {
        printf(
            "Base CRC comparison       : FAIL\n");

        return 1;
    }

    printf(
        "Base CRC test             : PASS\n");

    if (!SPD_VerifyBlock1Crc(spd, sizeof(spd), &calculated, &stored))
    {
        printf(
            "Block1 CRC test           : FAIL\n");

        return 1;
    }

    if (calculated != stored)
    {
        printf(
            "Block1 CRC comparison     : FAIL\n");

        return 1;
    }

    printf(
        "Block1 CRC test           : PASS\n");

    crc = SPD_Crc16(&spd[128], 126U);

    if (crc != 0xA5DBU)
    {
        printf(
            "Block1 known CRC vector   : FAIL\n");

        return 1;
    }

    printf(
        "Block1 known CRC vector   : PASS\n");


    spd[4] ^= 0x01U;

    if (SPD_VerifyBaseCrc(spd, sizeof(spd), NULL, NULL))
    {
        printf(
            "Corruption detection      : FAIL\n");

        return 1;
    }

    printf(
        "Corruption detection      : PASS\n");

    spd[4] ^= 0x01U;

    WriteBaseCrc(spd); 

    if (!SPD_VerifyBlock1Crc(spd, sizeof(spd), &calculated, &stored)) 
    {
        printf(
            "Base CRC restore          : FAIL\n");

        return 1;
    }

    spd[SPD_BYTE_CAS_1] ^= 0x01U;

    if (SPD_VerifyBaseCrc(spd, sizeof(spd), &calculated, &stored))  
    {
        printf(
            "CAS CRC detection         : FAIL\n");

        return 1;
    }

    printf(
        "CAS CRC detection         : PASS\n");

    if (!SPD_VerifyBlock1Crc(spd, sizeof(spd), &calculated, &stored))  
    {
        printf(
            "CAS / Block1 isolation    : FAIL\n");

        return 1;
    }

    printf(
        "CAS / Block1 isolation    : PASS\n");


    spd[SPD_BYTE_CAS_1] = 0xD4U;

    WriteBaseCrc(spd);

    if (!SPD_VerifyBaseCrc(spd, sizeof(spd), &calculated, &stored))
    {
        printf(
            "CAS CRC regeneration      : FAIL\n");

        return 1;
    }

    printf(
        "CAS CRC regeneration      : PASS\n");

    spd[130] ^= 0x01U;

    if (SPD_VerifyBlock1Crc(spd, sizeof(spd), NULL, NULL))
    {
        printf(
            "Block1 corruption detect  : FAIL\n");

        return 1;
    }

    printf(
        "Block1 corruption detect  : PASS\n");

    spd[130] ^= 0x01U;

    WriteBlock1Crc(spd);

    if (!SPD_VerifyBlock1Crc(spd, sizeof(spd), &calculated, &stored))
    {
        printf(
            "Block1 CRC restore        : FAIL\n");

        return 1;
    }

    printf(
        "----------------------------------------\n");

    printf(
        "ALL CRC TESTS             : PASS\n");

    printf(
        "-----------------------------------------\n"); 

    return 0;
}    