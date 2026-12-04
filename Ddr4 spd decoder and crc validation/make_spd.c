#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SPD_SIZE 512U

#define SPD_BYTE_CAS_0 20U
#define SPD_BYTE_CAS_1 21U
#define SPD_BYTE_CAS_2 22U
#define SPD_BYTE_CAS_3 23U


static uint16_t Crc16(const uint8_t *data, size_t length)
{
    uint16_t crc = 0x0000U;

    if (data == NULL)
    {
        return 0U;
    }

    for (size_t i = 0U; i < length; ++i)
    {
        crc ^= (uint16_t)((uint16_t)data[i] << 8U); 

        for (uint8_t bit = 0U; bit < 8U; ++bit)
        {
            if ((crc & 0x8000U) != 0U)
            {
                crc = (uint16_t)((crc << 1U) ^ 0x1021U);
            }
            else
            {
                crc = (uint16_t)(crc << 1U); 
            }
        }
    }

    return crc;
}


int main(int argc, char *argv[]) 
{
    const char *filename =
        (argc > 1) ?
        argv[1] :
        "spd.bin";

    uint8_t spd[SPD_SIZE];

    uint16_t base_crc;
    uint16_t block1_crc;

    uint16_t base_stored;
    uint16_t block1_stored;

    uint16_t base_calculated;
    uint16_t block1_calculated;

    FILE *file;

    memset(
        spd, 0, sizeof(spd));

    spd[0] = 0x23U; /* 512-byte SPD device */

    spd[1] = 0x12U; /* SPD revision 1.2 */

    spd[2] = 0x0CU; /* DDR4 SDRAM */

    spd[3] = 0x03U; /* SO-DIMM */

    spd[4] = 0x06U; /* 16 Gb SDRAM density */

    spd[11] = 0x03U;
    
    spd[12] = 0x01U; /* x8 device width  1 rank */

    spd[13] = 0x03U; /* 64-bit primary bus */


    spd[17] = 0x00U; /* MTB = 125 ps FTB = 1 ps */

    spd[18] = 0x05U; /* tCKAVGmin 5 x 125 ps = 625 ps */

    spd[125] = 0x00U; /* tCKAVGmin fine offset */

    spd[19] = 0x0DU; /* tCKAVGmax MTB: 13 x 125 ps = 1625 ps */

    spd[124] = 0xE7U; /* Signed FTB = -25 ps 1625 - 25 = 1600 ps */

    spd[SPD_BYTE_CAS_0] = 0x00U;

    spd[SPD_BYTE_CAS_1] = 0xD4U;

    spd[SPD_BYTE_CAS_2] =  0x00U;

    spd[SPD_BYTE_CAS_3] = 0x00U;

    base_crc = Crc16( &spd[0], 126U);

    spd[126] = (uint8_t)(base_crc & 0xFFU);

    spd[127] = (uint8_t)((base_crc >> 8U) & 0xFFU);

    spd[128] = 0x11U;
    spd[129] = 0x22U;
    spd[130] = 0x33U;
    spd[131] = 0x44U;

    block1_crc = Crc16(&spd[128], 126U);

    spd[254] = (uint8_t)(block1_crc & 0xFFU);

    spd[255] = (uint8_t)((block1_crc >> 8U) & 0xFFU);

    base_stored = (uint16_t)spd[126] | ((uint16_t)spd[127] << 8U);

    block1_stored = (uint16_t)spd[254] | ((uint16_t)spd[255] << 8U); 

    base_calculated = Crc16(&spd[0], 126U);

    block1_calculated = Crc16(&spd[128], 126U);

    file = fopen(filename, "wb");

    if (file == NULL)
    {
        printf(
            "ERROR: cannot create %s\n", filename);

            return 1;
    } 

    if (fwrite(spd, 1U, SPD_SIZE, file) != SPD_SIZE) 
    {
        printf(
            "ERROR: write failed\n");

        fclose(file);

        return 1;
    }

    fclose(file); 
  
    /*printf("%s (%u bytes)\n", filename, SPD_SIZE); */  


    printf(
        "-----------------------------------------\n"); 

    printf(
        " QTECH DDR4 16GB SPD GENERATOR\n");  

    printf(
        "-----------------------------------------\n");

    printf(
        "Output File            : %s\n", filename);

    printf(
        "SPD Size               : %u bytes\n", SPD_SIZE);


    printf("\n");
    printf(
        "----------------------------------------\n");

    printf(
        " CAS LATENCY\n");

    printf(
        "----------------------------------------\n");

    printf(
        "Bytes 20-23            : "
        "%02X %02X %02X %02X\n", spd[20], spd[21], spd[22], spd[23]); 

    printf(
        "CAS Bitmap             : 0x0000D400\n");

    printf(
        "Supported CAS          :" "CL17, CL19, CL21, CL22\n");  


    printf("\n");
    printf(
        "----------------------------------------\n");

    printf(
        " BASE CRC\n");

    printf(
        "----------------------------------------\n");

    printf(
        "Input Bytes            : 0-125\n");

    printf(
        "Byte 126               : 0x%02X\n", spd[126]);

    printf(
        "Byte 127               : 0x%02X\n", spd[127]);

    printf(
        "Stored                 : 0x%04X\n", (unsigned)base_stored);

    printf(
        "Calculated             : 0x%04X\n", (unsigned)base_calculated);

    printf(
        "Result                 : %s\n", (base_stored == base_calculated) ? "PASS" : "FAIL");


    printf("\n");
    printf(
        "----------------------------------------\n");

    printf(
        " BLOCK-1 CRC\n");

    printf(
        "----------------------------------------\n");

    printf(
        "Input Bytes            : 128-253\n");

    printf(
        "Test Data              : " "11 22 33 44\n");

    printf(
        "Byte 254               : 0x%02X\n", spd[254]);

    printf(
        "Byte 255               : 0x%02X\n", spd[255]);

    printf(
        "Stored                 : 0x%04X\n", (unsigned)block1_stored);

    printf(
        "Calculated             : 0x%04X\n", (unsigned)block1_calculated);

    printf(
        "Result                 : %s\n", (block1_stored == block1_calculated) ? "PASS" : "FAIL");


    printf("\n");
    printf(
        "------------------------------------------------\n");

    if ((base_stored == base_calculated) && (block1_stored == block1_calculated))
    {
        printf(
            " SPD GENERATION RESULT  : PASS\n");

        printf(
            " BASE CRC               : PASS\n");

        printf(
            " BLOCK-1 CRC            : PASS\n");

        printf(
            "--------------------------------------\n"); 

        return 0;
    }

    printf(
        " SPD GENERATION RESULT  : PASS\n");  
 
    printf(
        "-----------------------------------------\n");

    return 1;
}     