#include "spd_decoder.h"
#include "spd_crc.h"

#include <stdio.h>
#include <string.h>

static bool DecodeDensity(uint8_t code, uint32_t *density_mbit)  
{
    if ((density_mbit == NULL) ||
        (code > 7U))
    {
        return false;
    }

    *density_mbit = UINT32_C(256) << code;

    return true;
}

static bool DecodeDeviceWidth(uint8_t code, uint8_t *width_bits)
{
    if ((width_bits == NULL) ||
        (code > 3U))
    {
        return false;
    }

    *width_bits = (uint8_t)(4U << code);

    return true;
}

static bool DecodePrimaryBusWidth(uint8_t code, uint8_t *width_bits)
{
    if ((width_bits == NULL) ||
        (code > 3U))
    {
        return false;
    }

    *width_bits = (uint8_t)(8U << code);

    return true;
}

static uint32_t CalculateModuleCapacityMiB(uint32_t density_mbit, uint8_t primary_bus_width,
    uint8_t device_width, uint8_t rank_count) 
{
    uint32_t device_capacity_mib;
    uint32_t devices_per_rank;

    if ((density_mbit == 0U) ||
        (primary_bus_width == 0U) ||
        (device_width == 0U) ||
        (rank_count == 0U))
    {
        return 0U;
    }

    if ((primary_bus_width % device_width) != 0U)
    {
        return 0U;
    }

    device_capacity_mib = density_mbit / 8U;
    devices_per_rank = (uint32_t)(primary_bus_width / device_width);

    return device_capacity_mib * devices_per_rank * rank_count; 
}

static int32_t DecodeMtbFtb(uint8_t mtb_byte, uint8_t ftb_byte)
{
    const int32_t mtb_part =
        (int32_t)mtb_byte * DDR4_MTB_PS;

    const int32_t ftb_part =
        (int32_t)(int8_t)ftb_byte * DDR4_FTB_PS;

    return mtb_part + ftb_part; 
}

static uint32_t DecodeCasBitmap32(const SPD_Image *image) 
{
    uint32_t bitmap;

    if (image == NULL)
    {
        return UINT32_C(0);
    }

    bitmap =
        (uint32_t)image->data[SPD_BYTE_CAS_0];

    bitmap |=
        (uint32_t)image->data[SPD_BYTE_CAS_1] << 8U;

    bitmap |=
        (uint32_t)image->data[SPD_BYTE_CAS_2] << 16U;

    bitmap |=
        (uint32_t)image->data[SPD_BYTE_CAS_3] << 24U;

    return bitmap;
}

bool SPD_LoadBinary(const char *filename, SPD_Image *image) 
{
    FILE *file;
    size_t bytes_read;
    int extra_byte;

    if ((filename == NULL) ||
        (image == NULL))
    {
        return false;
    }

    memset(image, 0, sizeof(*image));

    file = fopen(filename, "rb");

    if (file == NULL)
    {
        return false;
    }

    bytes_read =
        fread(image->data, 1U, SPD_IMAGE_SIZE, file); 

    image->size = bytes_read;

    if (bytes_read != SPD_IMAGE_SIZE)
    {
        fclose(file);
        return false;
    }

    /* File must be exactly 512 bytes. */
    extra_byte = fgetc(file);

    fclose(file);

    return extra_byte == EOF;
}

bool SPD_DecodeTiming(const SPD_Image *image, SPD_DecodedInfo *info) 
{
    if ((image == NULL) ||
        (info == NULL) ||
        (image->size != SPD_IMAGE_SIZE))
    {
        return false;
    }

    /* Byte 17 == 0x00 for the DDR4 timebase used here:
     * MTB = 125 ps, FTB = 1 ps.*/ 
    if (image->data[SPD_BYTE_TIMEBASES] != 0x00U)
    {
        return false;
    }

    info->tckavg_min_ps =
        DecodeMtbFtb( image->data[SPD_BYTE_TCKAVG_MIN],
            image->data[SPD_BYTE_TCKAVG_MIN_FINE]);

    info->tckavg_max_ps =
        DecodeMtbFtb(image->data[SPD_BYTE_TCKAVG_MAX],
            image->data[SPD_BYTE_TCKAVG_MAX_FINE]);

    if (info->tckavg_min_ps <= 0)
    {
        return false;
    }

    if (info->tckavg_max_ps <= 0)
    {
        return false;
    }

    if (info->tckavg_max_ps < info->tckavg_min_ps)
    {
        return false;
    }

    /* Rounded maximum DDR data rate in MT/s. */
    info->maximum_data_rate_mts =
        (uint32_t) (INT32_C(2000000) +
             (info->tckavg_min_ps / 2)) / (info->tckavg_min_ps);  

    info->timing_decoded = true;

    return true;
}

bool SPD_DecodeCasLatencies(const SPD_Image *image, SPD_DecodedInfo *info)
{
    uint32_t bitmap;
    uint32_t cas_bits;
    uint8_t base_cl;
    unsigned bit;
    size_t count = 0U;

    if ((image == NULL) ||
        (info == NULL) ||
        (image->size != SPD_IMAGE_SIZE))
    {
        return false;
    }

    info->cas_bitmap = UINT32_C(0);    

    memset(
        info->supported_cas, 0, sizeof(info->supported_cas));

    info->supported_cas_count = 0U;
    info->cas_high_range = false;
    info->cas_reserved_bit_set = false;
    info->cas_bitmap_empty = false;
    info->cas_decoded = false;

    bitmap = DecodeCasBitmap32(image);
    info->cas_bitmap = bitmap;

    /* Bit 31 selects the CAS range. */
    info->cas_high_range =
        (bitmap & SPD_CAS_RANGE_SELECT_MASK) != UINT32_C(0);

    /* Bit 30 is reserved. Record it; validator decides PASS/FAIL. */
    info->cas_reserved_bit_set =
        (bitmap & SPD_CAS_RESERVED_MASK) != UINT32_C(0);

    /* Keep only CAS support bits 0..29. */
    cas_bits = bitmap & SPD_CAS_DATA_MASK; 

    info->cas_bitmap_empty =
        (cas_bits == UINT32_C(0));

    base_cl = info->cas_high_range ? 23U : 7U;

    for (bit = 0U; bit < SPD_MAX_CAS_LATENCIES; ++bit) 
    {
        if ((cas_bits & (UINT32_C(1) << bit)) != UINT32_C(0))
        {
            if (count >= SPD_MAX_CAS_LATENCIES)
            {
                return false;
            }

            info->supported_cas[count] = (uint8_t)(base_cl + bit); 

            ++count;
        }
    }

    info->supported_cas_count = count;
    info->cas_decoded = true;

    return true;
}

bool SPD_IsCasLatencySupported(const SPD_DecodedInfo *info, uint8_t cas_latency)  
{
    size_t index;

    if ((info == NULL) ||
        (!info->cas_decoded))
    {
        return false;
    }

    for (index = 0U; index < info->supported_cas_count; ++index)
    {
        if (info->supported_cas[index] == cas_latency)
        {
            return true;
        }
    }

    return false;
}

bool SPD_SelectCasForTiming(const SPD_DecodedInfo *info, uint32_t taa_min_ps,
    uint32_t tck_ps, uint8_t *required_cl, uint8_t *selected_cl) 
{
    uint32_t minimum_cl;
    size_t index;

    if ((info == NULL) ||
        (required_cl == NULL) ||
        (selected_cl == NULL) ||
        (!info->cas_decoded) ||
        (info->cas_reserved_bit_set) ||
        (info->cas_bitmap_empty) ||
        (taa_min_ps == 0U) ||
        (tck_ps == 0U))
    {
        return false;
    }

    /* Overflow-safe ceiling division. */
    minimum_cl = taa_min_ps / tck_ps;

    if ((taa_min_ps % tck_ps) != 0U)
    {
        ++minimum_cl;
    }

    if (minimum_cl > UINT8_MAX)
    {
        return false;
    } 

    *required_cl = (uint8_t)minimum_cl;
    *selected_cl = 0U;
 
    for (index = 0U; index < info->supported_cas_count; ++index) 
    {
        if ((uint32_t)info->supported_cas[index] >= minimum_cl)
        {
            *selected_cl = info->supported_cas[index];
            return true;
        }
    }

    return false;
}

bool SPD_Decode(const SPD_Image *image, SPD_DecodedInfo *info) 
{
    uint8_t density_code;
    uint8_t width_code;
    uint8_t bus_width_code;

    if ((image == NULL) ||
        (info == NULL) ||
        (image->size != SPD_IMAGE_SIZE))
    {
        return false;
    }

    memset(info, 0, sizeof(*info));

    info->revision_major = (uint8_t)((image->data[SPD_BYTE_REVISION] >> 4U) & 0x0FU); 

    info->revision_minor = (uint8_t)(image->data[SPD_BYTE_REVISION] & 0x0FU); 

    info->memory_type = image->data[SPD_BYTE_MEMORY_TYPE];

    info->module_type = (uint8_t)(image->data[SPD_BYTE_MODULE_TYPE] & 0x0FU); 

    density_code =
        (uint8_t)(image->data[SPD_BYTE_DENSITY_BANKS] & 0x0FU); 
    
    if (!DecodeDensity(density_code, &info->dram_density_mbit))
    {
        return false; 
    }

    width_code =
        (uint8_t)(image->data[SPD_BYTE_ORGANIZATION] & 0x07U); 

    if (!DecodeDeviceWidth( width_code, &info->device_width_bits))
    {
        return false;
    }

    info->rank_count =
        (uint8_t)(((image->data[SPD_BYTE_ORGANIZATION] >> 3U) & 0x07U) + 1U); 

    bus_width_code =
        (uint8_t)(image->data[SPD_BYTE_BUS_WIDTH] & 0x07U);

    if (!DecodePrimaryBusWidth(bus_width_code, &info->primary_bus_width_bits))
    {
        return false;
    } 

    info->calculated_capacity_mib =
        CalculateModuleCapacityMiB(
            info->dram_density_mbit,
            info->primary_bus_width_bits,
            info->device_width_bits,
            info->rank_count);
    
    if (info->calculated_capacity_mib == 0U)
    {
        return false;
    }   

    if (!SPD_DecodeTiming(image, info)) 
    {
        return false;
    }

    if (!SPD_DecodeCasLatencies(image, info))
    {
        return false;
    }

    info->base_crc_valid =
        SPD_VerifyBaseCrc(
            image->data,
            image->size,
            &info->base_crc_calculated,
            &info->base_crc_stored);

    info->block1_crc_valid =
        SPD_VerifyBlock1Crc(
            image->data,
            image->size,
            &info->block1_crc_calculated,
            &info->block1_crc_stored);

    info->decoded = true;

    return true;
}

void SPD_PrintDecodedInfo(const SPD_DecodedInfo *info) 
{
    size_t index;

    if ((info == NULL) ||
        (!info->decoded))
    {
        printf(
            "ERROR: SPD data has not been decoded.\n");

        return;
    }

    printf("\n");
    printf("----------------------------------------\n");
    printf(" DDR4 SPD DECODED INFORMATION\n");
    printf("----------------------------------------\n");

    printf(
        "SPD Revision          : %u.%u\n", (unsigned)info->revision_major,
        (unsigned)info->revision_minor); 

    printf(
        "Memory Type           : 0x%02X", (unsigned)info->memory_type); 

    if (info->memory_type == SPD_MEMORY_TYPE_DDR4)
    {
        printf(" (DDR4)");
    }

    printf("\n");

    printf(
        "Module Type           : 0x%02X", (unsigned)info->module_type); 

    if (info->module_type == SPD_MODULE_TYPE_SODIMM)
    {
        printf(" (SO-DIMM)");
    }

    printf("\n");

    printf(
        "DRAM Density          : %lu Mbit (%lu Gb)\n",
        (unsigned long)info->dram_density_mbit,
        (unsigned long)(info->dram_density_mbit / 1024U));

    printf(
        "SDRAM Device Width    : x%u\n", (unsigned)info->device_width_bits);

    printf(
        "Rank Count            : %u\n", (unsigned)info->rank_count); 

    printf(
        "Primary Bus Width     : %u-bit\n", (unsigned)info->primary_bus_width_bits);

    printf(
        "Calculated Capacity   : %lu MiB\n", (unsigned long)info->calculated_capacity_mib);

    printf("\n");
    printf("----------------------------------------\n");
    printf(" CLOCK TIMING\n");
    printf("----------------------------------------\n");

    printf(
        "tCKAVGmin             : %ld ps\n", (long)info->tckavg_min_ps); 

    printf(
        "tCKAVGmax             : %ld ps\n", (long)info->tckavg_max_ps); 

    printf(
        "Maximum Data Rate     : %lu MT/s\n", (unsigned long)info->maximum_data_rate_mts);

    printf(
        "Timing Decode         : %s\n", info->timing_decoded ? "PASS" : "FAIL"); 

    printf("\n");
    printf("----------------------------------------\n");
    printf(" CAS LATENCY INFORMATION\n");
    printf("----------------------------------------\n");

    printf(
        "CAS Bitmap            : 0x%08lX\n", (unsigned long)info->cas_bitmap);

    printf(
        "CAS Range             : %s\n",
        info->cas_high_range ? "HIGH (CL23-CL52)": "LOW (CL7-CL36)"); 

    printf(
        "Reserved Bit          : %s\n", info->cas_reserved_bit_set ? "SET - FAIL" : "0 - PASS"); 

    printf(
        "CAS Bitmap Empty      : %s\n", info->cas_bitmap_empty ? "YES" : "NO"); 

    printf(
        "Supported CAS Count   : %lu\n", (unsigned long)info->supported_cas_count); 

    if (info->supported_cas_count == 0U)
    {
        printf(
            "Supported CAS         : none\n");
    }
    else
    {
        printf(
            "Supported CAS         : ");

        for (index = 0U; index < info->supported_cas_count; ++index)
        {
            printf(
                "CL%u", (unsigned)info->supported_cas[index]); 

            if ((index + 1U) < info->supported_cas_count)
            {
                printf(", ");
            }
        }

        printf("\n");
    }

    printf(
        "CAS Decode            : %s\n", info->cas_decoded ? "PASS" : "FAIL"); 

    printf("\n");
    printf("----------------------------------------\n");
    printf(" CRC VERIFICATION\n");
    printf("----------------------------------------\n");

    printf("Base CRC\n");

    printf(
        "  Stored              : 0x%04X\n", (unsigned)info->base_crc_stored);

    printf(
        "  Calculated          : 0x%04X\n", (unsigned)info->base_crc_calculated);

    printf(
        "  Result              : %s\n", info->base_crc_valid ? "PASS" : "FAIL");

    printf("\n");
    printf("Block-1 CRC\n");

    printf(
        "  Stored              : 0x%04X\n", (unsigned)info->block1_crc_stored);

    printf(
        "  Calculated          : 0x%04X\n", (unsigned)info->block1_crc_calculated);

    printf(
        "  Result              : %s\n", info->block1_crc_valid ? "PASS" : "FAIL"); 
}    
   