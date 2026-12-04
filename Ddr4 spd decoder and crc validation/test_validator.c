#include "spd_crc.h"
#include "spd_decoder.h"
#include "spd_validator.h"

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

static void CreateValidImage(SPD_Image *image)
{
    uint16_t crc;

    memset(
        image, 0, sizeof(*image));

    image->size = SPD_IMAGE_SIZE;

    image->data[
        SPD_BYTE_DEVICE_INFO] = 0x23U;

    image->data[
        SPD_BYTE_REVISION] = 0x12U;

    image->data[
        SPD_BYTE_MEMORY_TYPE] = SPD_MEMORY_TYPE_DDR4;

    image->data[
        SPD_BYTE_MODULE_TYPE] = SPD_MODULE_TYPE_SODIMM;

    image->data[
        SPD_BYTE_DENSITY_BANKS] =  0x06U;

    image->data[
        SPD_BYTE_VOLTAGE] = 0x03U;

    image->data[
        SPD_BYTE_ORGANIZATION] = 0x01U;

    image->data[
        SPD_BYTE_BUS_WIDTH] = 0x03U;

    image->data[
        SPD_BYTE_EXT_MODULE_TYPE] = 0x00U;

    image->data[
        SPD_BYTE_RESERVED_16] = 0x00U; 

    image->data[
        SPD_BYTE_TIMEBASES] = 0x00U;

    image->data[
        SPD_BYTE_TCKAVG_MIN] = 5U;

    image->data[
        SPD_BYTE_TCKAVG_MIN_FINE] = 0x00U;

    image->data[
        SPD_BYTE_TCKAVG_MAX] = 13U;

    image->data[
        SPD_BYTE_TCKAVG_MAX_FINE] = 0xE7U;

    image->data[
        SPD_BYTE_CAS_0] = 0x00U;

    image->data[
        SPD_BYTE_CAS_1] = 0xD4U;

    image->data[
        SPD_BYTE_CAS_2] = 0x00U;

    image->data[
        SPD_BYTE_CAS_3] = 0x00U;

    image->data[128] = 0x11U;

    image->data[129] = 0x22U;

    image->data[130] = 0x33U;

    image->data[131] = 0x44U;

    crc = SPD_Crc16(image->data, 126U);

    image->data[126] = (uint8_t)(crc & 0xFFU);

    image->data[127] = (uint8_t)(crc >> 8U);

    crc =
        SPD_Crc16(&image->data[128], 126U);

    image->data[254] = (uint8_t)(crc & 0xFFU);

    image->data[255] = (uint8_t)(crc >> 8U);
}

int main(void)
{
    SPD_Image image;

    SPD_DecodedInfo info;

    SPD_ValidationSummary summary;

    SPD_ValidationStatus status;

    SPD_CasValidationResult cas_result;

    printf("\n");
    printf(
        "-----------------------------------------\n");

    printf(
        " TEST 1 - VALID SPD IMAGE\n");

    printf(
        "----------------------------------------\n");

    CreateValidImage(&image);

    memset(&info, 0, sizeof(info));

    memset(&summary, 0, sizeof(summary));

    memset(&cas_result, 0, sizeof(cas_result));

    CHECK(
        SPD_Decode(&image, &info));

    printf(
        "SPD Decode              : PASS\n");

    CHECK(
        info.timing_decoded);

    CHECK(
        info.tckavg_min_ps == 625);

    CHECK(
        info.tckavg_max_ps == 1600);

    CHECK(
        info.maximum_data_rate_mts == 3200U);

    printf(
        "Timing Decode           : PASS\n");

    printf(
        "tCKAVGmin               : %ld ps\n", (long) info.tckavg_min_ps);

    printf(
        "tCKAVGmax               : %ld ps\n", (long) info.tckavg_max_ps);

    printf(
        "Maximum Data Rate       : %lu MT/s\n", (unsigned long) info.maximum_data_rate_mts);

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
        "CAS Bitmap Decode       : PASS\n");

    printf(
        "CAS Bitmap              : 0x%08lX\n", (unsigned long) info.cas_bitmap);

    printf(
        "CAS Range               : LOW\n");

    printf(
        "Supported CAS           : " "CL17, CL19, CL21, CL22\n");

    CHECK(
        SPD_IsCasLatencySupported(&info, 17U));

    CHECK(
        SPD_IsCasLatencySupported(&info, 19U));

    CHECK(
        SPD_IsCasLatencySupported(&info, 21U));

    CHECK(
        SPD_IsCasLatencySupported( &info, 22U));

    CHECK(
        !SPD_IsCasLatencySupported(&info, 20U));

    printf(
        "CAS Lookup              : PASS\n"); 

    CHECK(
        SPD_ValidateCas(&info, 13750U, 625U, &cas_result));
 
    CHECK(
        cas_result.cas_decoded);

    CHECK(
        cas_result.bitmap_nonempty);

    CHECK(
        cas_result.reserved_bit_clear);

    CHECK(
        cas_result.required_cl == 22U);

    CHECK(
        cas_result.selected_cl == 22U);

    CHECK(
        cas_result.operating_point_supported);

    CHECK(
        cas_result.overall_pass);

    printf(
        "CAS Validation          : PASS\n");

    printf(
        "Required CAS            : CL%u\n", (unsigned) cas_result.required_cl);

    printf(
        "Selected CAS            : CL%u\n", (unsigned) cas_result.selected_cl);

    SPD_PrintCasValidation(&cas_result);

    CHECK(
        info.base_crc_valid);

    CHECK(
        info.block1_crc_valid);

    printf(
        "Base CRC               : PASS\n");

    printf(
        "Block-1 CRC            : PASS\n");

    status = SPD_Validate(&image, &info, &summary);

    CHECK(  
        status == SPD_STATUS_PASS);     

    printf(
        "Complete Validator      : PASS\n");  

    printf("\n");
    printf(
        "---------------------------------------\n");

    printf(
        " TEST 2 - CRC CORRUPTION DETECTION\n");

    printf(
        "----------------------------------------\n"); 

    CreateValidImage(&image); 

    image.data[
        SPD_BYTE_DENSITY_BANKS] ^= 0x01U;

    memset(
        &info, 0, sizeof(info));

    memset(
        &summary, 0, sizeof(summary));

    CHECK(
        SPD_Decode(&image, &info)); 

    CHECK(
        !info.base_crc_valid);

    printf(
        "Base CRC Corruption     : DETECTED\n");

    status =
        SPD_Validate(&image, &info, &summary);

    CHECK(
        status == SPD_STATUS_ERROR);  

    printf(
        "CRC Corruption Test     : PASS\n");

    printf("\n");
    printf(
        "--------------------------------------\n");

    printf(
        " TEST 3 - CAS RESERVED BIT\n"); 

    printf(
        "---------------------------------------\n");

    CreateValidImage(&image);

    image.data[
        SPD_BYTE_CAS_3] |= 0x40U;  

    {
        uint16_t crc;

        crc =
            SPD_Crc16(image.data, 126U);

        image.data[126] =
            (uint8_t)(crc & 0xFFU);

        image.data[127] =
            (uint8_t)(crc >> 8U);
    }

    memset(
        &info, 0, sizeof(info)); 

    memset(
        &cas_result, 0, sizeof(cas_result));

    CHECK(
        SPD_Decode(&image, &info));

    CHECK(
        info.cas_reserved_bit_set);

    CHECK(
        SPD_ValidateCas(
            &info, 13750U, 625U, &cas_result));

    CHECK(
        !cas_result.reserved_bit_clear);

    CHECK(
        !cas_result.overall_pass);

    printf(
        "Reserved Bit Detection  : PASS\n");

    printf("\n");
    printf(
        "-----------------------------------------\n"); 

    printf(
        " TEST 4 - EMPTY CAS BITMAP\n");

    printf(
        "-----------------------------------------\n");

    CreateValidImage(&image); 

    image.data[
        SPD_BYTE_CAS_0] = 0x00U;

    image.data[
        SPD_BYTE_CAS_1] = 0x00U;

    image.data[
        SPD_BYTE_CAS_2] = 0x00U;

    image.data[
        SPD_BYTE_CAS_3] = 0x00U;

    {
        uint16_t crc;

        crc =
            SPD_Crc16(image.data, 126U);

        image.data[126] =
            (uint8_t)(crc & 0xFFU); 

        image.data[127] =
            (uint8_t)(crc >> 8U); 
    }

    memset(
        &info, 0, sizeof(info)); 

    memset(
        &cas_result, 0, sizeof(cas_result)); 

    CHECK(
        SPD_Decode(&image, &info));

    CHECK(
        info.cas_bitmap_empty);

    CHECK(
        info.supported_cas_count == 0U);

    CHECK(
        SPD_ValidateCas(
            &info, 13750U, 625U, &cas_result));

    CHECK(
        !cas_result.bitmap_nonempty);

    CHECK(
        !cas_result.overall_pass);

    printf(
        "Empty CAS Detection     : PASS\n");

    printf("\n");
    printf(
        "--------------------------------------\n");

    printf(
        " DDR4 SPD VALIDATOR TEST RESULTS\n");

    printf(
        "-------------------------------------\n");

    printf(
        "SPD Decode              : PASS\n");

    printf(
        "Timing Validation       : PASS\n");

    printf(
        "CAS Bitmap Decode       : PASS\n");

    printf(
        "CAS Lookup              : PASS\n");

    printf(
        "CAS Operating Point     : PASS\n");

    printf(
        "CAS Reserved Bit Test   : PASS\n");

    printf(
        "CAS Empty Bitmap Test   : PASS\n");

    printf(
        "Base CRC Validation     : PASS\n");

    printf(
        "Block-1 CRC Validation  : PASS\n");

    printf(
        "CRC Corruption Test     : PASS\n");

    printf(
        "Complete Validator      : PASS\n");

    printf(
        "-------------------------------------\n");

    printf(
        " ALL VALIDATOR TESTS     : PASS\n");

    printf(
        "-------------------------------------\n"); 

    return 0;
}     