#include "spd_crc.h"
#include "spd_decoder.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition)                                      \
    do                                                        \
    {                                                         \
        if (!(condition))                                     \
        {                                                     \
            printf(                                           \
                "FAIL: %s:%d : %s\n",                         \
                __FILE__,                                     \
                __LINE__,                                     \
                #condition);                                  \
            return 1;                                         \
        }                                                     \
    } while (0)

static void GenerateValidTestSpd(SPD_Image *image) 
{
    uint16_t crc;

    memset(image, 0, sizeof(*image));

    image->size = SPD_IMAGE_SIZE;

    image->data[SPD_BYTE_DEVICE_INFO] = 0x23U;

    image->data[SPD_BYTE_REVISION] = 0x12U;

    image->data[SPD_BYTE_MEMORY_TYPE] = SPD_MEMORY_TYPE_DDR4;

    image->data[SPD_BYTE_MODULE_TYPE] = SPD_MODULE_TYPE_SODIMM;

    image->data[SPD_BYTE_DENSITY_BANKS] = 0x06U;

    image->data[SPD_BYTE_VOLTAGE] = 0x03U;

    image->data[SPD_BYTE_ORGANIZATION] = 0x01U;

    image->data[SPD_BYTE_BUS_WIDTH] = 0x03U;

    image->data[SPD_BYTE_EXT_MODULE_TYPE] =  0x00U;

    image->data[SPD_BYTE_RESERVED_16] = 0x00U;

    image->data[SPD_BYTE_TIMEBASES] = 0x00U;

    image->data[SPD_BYTE_TCKAVG_MIN] = 5U;

    image->data[SPD_BYTE_TCKAVG_MIN_FINE] = 0x00U;

    image->data[SPD_BYTE_TCKAVG_MAX] = 13U;

    image->data[SPD_BYTE_TCKAVG_MAX_FINE] = 0xE7U;

    image->data[SPD_BYTE_CAS_0] = 0x00U;

    image->data[SPD_BYTE_CAS_1] = 0xD4U;

    image->data[SPD_BYTE_CAS_2] = 0x00U;

    image->data[SPD_BYTE_CAS_3] = 0x00U;

    image->data[128] = 0x11U;

    image->data[129] = 0x22U;

    image->data[130] = 0x33U;

    image->data[131] = 0x44U;

    crc = SPD_Crc16(image->data, 126U);

    image->data[126] = (uint8_t)(crc & 0xFFU);

    image->data[127] = (uint8_t)(crc >> 8U); 

    crc = SPD_Crc16(&image->data[128], 126U);

    image->data[254] = (uint8_t)(crc & 0xFFU);

    image->data[255] = (uint8_t)(crc >> 8U); 
}

int main(void) 
{
    SPD_Image image;
    SPD_DecodedInfo info;

    uint8_t required_cl;
    uint8_t selected_cl;

    GenerateValidTestSpd(&image);

    memset(&info, 0, sizeof(info)); 

    required_cl = 0U;

    selected_cl = 0U;

    CHECK(SPD_Decode(&image, &info)); 

    printf(
        "SPD complete decode     : PASS\n");

    CHECK(
        info.memory_type == SPD_MEMORY_TYPE_DDR4);

    printf(
        "Memory type test        : PASS\n");


    CHECK(
        info.module_type == SPD_MODULE_TYPE_SODIMM); 

    printf(
        "Module type test        : PASS\n");


    CHECK(
        info.dram_density_mbit == 16384U);

    printf(
        "Density test            : PASS\n");


    CHECK(
        info.device_width_bits == 8U);

    printf(
        "Device width test       : PASS\n");


    CHECK(
        info.rank_count == 1U);

    printf(
        "Rank test               : PASS\n");


    CHECK(
        info.primary_bus_width_bits == 64U);

    printf(
        "Bus width test          : PASS\n");


    CHECK(
        info.calculated_capacity_mib == 16384U);

    printf(
        "Capacity test           : PASS\n");


    CHECK(
        info.timing_decoded);

    CHECK(
        info.tckavg_min_ps == 625); 

    CHECK(
        info.tckavg_max_ps == 1600);

    CHECK(
        info.maximum_data_rate_mts == 3200U);

    printf(
        "Timing decode test      : PASS\n");

    printf(
        "tCKAVGmin               : %ld ps\n", (long) info.tckavg_min_ps); 

    printf(
        "tCKAVGmax               : %ld ps\n", (long) info.tckavg_max_ps);  

    printf(
        "Maximum data rate       : %lu MT/s\n", (unsigned long) info.maximum_data_rate_mts);

    CHECK(
        info.cas_decoded);

    CHECK(
        info.cas_bitmap == UINT32_C(0x0000D400)); 

    CHECK(
        !info.cas_high_range);

    CHECK(
        !info.cas_reserved_bit_set);

    CHECK(
        !info.cas_bitmap_empty);

    CHECK(
        info.supported_cas_count == 4U); 

    CHECK(
        info.supported_cas[0] == 17U); 

    CHECK(
        info.supported_cas[1] == 19U); 

    CHECK(
        info.supported_cas[2] == 21U); 

    CHECK(
        info.supported_cas[3] == 22U); 

    printf(
        "CAS bitmap decode test  : PASS\n");

    CHECK(
        SPD_IsCasLatencySupported(&info, 17U));

    CHECK(
        SPD_IsCasLatencySupported(&info, 19U)); 

    CHECK(
        SPD_IsCasLatencySupported(&info, 21U)); 

    CHECK(
        SPD_IsCasLatencySupported(&info, 22U)); 

    CHECK(
        !SPD_IsCasLatencySupported(&info, 20U)); 

    printf(
        "CAS lookup test         : PASS\n");

    CHECK(
        SPD_SelectCasForTiming(&info, 13750U, 625U, &required_cl, &selected_cl)); 

    CHECK(
        required_cl == 22U); 

    CHECK(
        selected_cl == 22U); 

    printf(
        "CAS timing selection    : PASS\n");

    printf(
        "Required CAS            : CL%u\n", (unsigned) required_cl); 

    printf(
        "Selected CAS            : CL%u\n", (unsigned) selected_cl); 

    CHECK(
        info.base_crc_valid);

    printf(
        "Base CRC test           : PASS\n");

    printf(
        "Base CRC stored         : 0x%04X\n", (unsigned) info.base_crc_stored); 

    printf(
        "Base CRC calculated     : 0x%04X\n", (unsigned) info.base_crc_calculated);


    CHECK(
        info.block1_crc_valid);

    printf(
        "Block-1 CRC test        : PASS\n");

    printf(
        "Block-1 CRC stored      : 0x%04X\n", (unsigned) info.block1_crc_stored);

    printf(
        "Block-1 CRC calculated  : 0x%04X\n", (unsigned) info.block1_crc_calculated);

    SPD_PrintDecodedInfo(&info); 

    printf("\n");
    printf(
        "-------------------------------------\n"); 

    printf(
        " ALL DECODER TESTS      : PASS\n");

    printf(
        " TIMING TESTS           : PASS\n");

    printf(
        " CAS TESTS              : PASS\n");

    printf(
        " CRC TESTS              : PASS\n");

    printf(
        "---------------------------------------\n");

    return 0;
}  