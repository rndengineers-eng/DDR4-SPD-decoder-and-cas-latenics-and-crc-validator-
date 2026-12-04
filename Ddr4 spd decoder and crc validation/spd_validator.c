#include "spd_validator.h"

#include <stdio.h>
#include <string.h>

static void ReportResult(SPD_ValidationStatus status, const char *name,
    const char *message, SPD_ValidationSummary *summary) 
{
    const char *status_text;

    if ((name == NULL) ||
        (message == NULL) ||
        (summary == NULL))
    {
        return;
    }

    switch (status)
    {
        case SPD_STATUS_PASS:
            status_text = "PASS";
            ++summary->pass_count;
            break;

        case SPD_STATUS_WARNING:
            status_text = "WARNING";
            ++summary->warning_count;
            break;

        case SPD_STATUS_ERROR:
            status_text = "ERROR";
            ++summary->error_count;
            break;

        case SPD_STATUS_NOT_CHECKED:
            status_text = "NOT CHECKED";
            ++summary->not_checked_count;
            break;

        default:
            status_text = "UNKNOWN";
            break;
    }

    printf("%-28s : %-11s %s\n", name, status_text, message);
}

bool SPD_ValidateCas(const SPD_DecodedInfo *info, uint32_t taa_min_ps,
    uint32_t tck_ps, SPD_CasValidationResult *result)
{
    uint8_t required_cl = 0U;
    uint8_t selected_cl = 0U;

    if ((info == NULL) ||
        (result == NULL) ||
        (taa_min_ps == 0U) ||
        (tck_ps == 0U))
    {
        return false;
    }

    memset(
        result, 0, sizeof(*result));

    result->cas_decoded = info->cas_decoded;

    result->bitmap_nonempty =
        info->cas_decoded && (!info->cas_bitmap_empty) && (info->supported_cas_count > 0U);

    result->reserved_bit_clear =
        info->cas_decoded && (!info->cas_reserved_bit_set);

    if (result->cas_decoded &&
        result->bitmap_nonempty && result->reserved_bit_clear) 
    {
        result->operating_point_supported =
            SPD_SelectCasForTiming(info, taa_min_ps, tck_ps, &required_cl, &selected_cl); 

        result->required_cl = required_cl;

        result->selected_cl = selected_cl;
    }
    else
    {
        result->operating_point_supported = false;

        result->required_cl = 0U;

        result->selected_cl = 0U;
    }

    result->overall_pass =
        result->cas_decoded && result->bitmap_nonempty && result->reserved_bit_clear &&
        result->operating_point_supported; 

    return true;
}

void SPD_PrintCasValidation(const SPD_CasValidationResult *result) 
{
    if (result == NULL)
    {
        return;
    }

    printf("\n");
    printf("----------------------------------------\n");
    printf(" CAS VALIDATION\n");
    printf("----------------------------------------\n");

    printf(
        "CAS Decoded           : %s\n", result->cas_decoded ? "PASS" : "FAIL");

    printf(
        "CAS Bitmap Non-Empty  : %s\n", result->bitmap_nonempty ? "PASS" : "FAIL");

    printf(
        "Reserved Bit Check    : %s\n", result->reserved_bit_clear ? "PASS" : "FAIL");

    if (result->required_cl != 0U)
    {
        printf(
            "Required CAS          : CL%u\n", (unsigned)result->required_cl);
    }
    else
    {
        printf(
            "Required CAS          : NOT AVAILABLE\n");
    }

    if (result->selected_cl != 0U)
    {
        printf(
            "Selected CAS          : CL%u\n", (unsigned)result->selected_cl);
    }
    else
    {
        printf(
            "Selected CAS          : NOT SUPPORTED\n");
    }

    printf(
        "CAS Operating Point   : %s\n", result->operating_point_supported ? "PASS" : "FAIL");

    printf(
        "CAS Validation        : %s\n", result->overall_pass ? "PASS" : "FAIL");
}

SPD_ValidationStatus SPD_Validate(
    const SPD_Image *image, const SPD_DecodedInfo *info, SPD_ValidationSummary *summary)
{
    if ((image == NULL) ||
        (info == NULL) ||
        (summary == NULL))
    {
        return SPD_STATUS_ERROR;
    }

    memset(
        summary, 0, sizeof(*summary));

    printf("\n");
    printf("----------------------------------------\n");
    printf(" QTECH DDR4 16GB SPD VALIDATION REPORT\n");
    printf("----------------------------------------\n");

    if (image->size == SPD_IMAGE_SIZE)
    {
        ReportResult(
            SPD_STATUS_PASS, "SPD Image Size", "512 bytes", summary); 
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "SPD Image Size", "must be exactly 512 bytes", summary);
    } 
    
    if (info->decoded)
    {
        ReportResult(
            SPD_STATUS_PASS, "SPD Decode", "decoder completed", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "SPD Decode", "decoder not completed", summary); 
    }

    if (info->memory_type == SPD_MEMORY_TYPE_DDR4)
    {
        ReportResult(
            SPD_STATUS_PASS, "Memory Type", "DDR4 detected", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "Memory Type", "expected DDR4", summary); 
    }


    /* Module type */

    if (info->module_type == SPD_MODULE_TYPE_SODIMM)
    {
        ReportResult(
            SPD_STATUS_PASS, "Module Type", "SO-DIMM detected", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "Module Type", "expected SO-DIMM", summary); 
    }

    if (info->dram_density_mbit == TARGET_DENSITY_MBIT)
    {
        ReportResult(
            SPD_STATUS_PASS, "DRAM Density", "16 Gb device density", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "DRAM Density", "unexpected DRAM density", summary);
    }

    if (info->device_width_bits == TARGET_DEVICE_WIDTH_BITS)
    {
        ReportResult(
            SPD_STATUS_PASS, "Device Width", "x8", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "Device Width", "expected x8", summary); 
    }

    if (info->rank_count == TARGET_RANK_COUNT)
    {
        ReportResult(
            SPD_STATUS_PASS, "Rank Count", "1 rank", summary); 
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "Rank Count", "expected 1 rank", summary);
    }

    if (info->primary_bus_width_bits == TARGET_BUS_WIDTH_BITS)
    {
        ReportResult(
            SPD_STATUS_PASS, "Primary Bus Width", "64-bit", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "Primary Bus Width", "expected 64-bit", summary);
    }

    if (info->calculated_capacity_mib == TARGET_CAPACITY_MIB)
    {
        ReportResult(
            SPD_STATUS_PASS, "Module Capacity", "16384 MiB", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "Module Capacity", "expected 16384 MiB", summary);
    }

    if (info->timing_decoded)
    {
        ReportResult(
            SPD_STATUS_PASS, "Timing Decode", "timing fields decoded", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "Timing Decode", "timing decode failed", summary);
    }

    if (info->tckavg_min_ps == TARGET_TCKAVG_MIN_PS)
    {
        ReportResult(
            SPD_STATUS_PASS, "tCKAVGmin", "625 ps", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "tCKAVGmin", "expected 625 ps", summary);
    }

    if (info->tckavg_max_ps == TARGET_TCKAVG_MAX_PS)
    {
        ReportResult(
            SPD_STATUS_PASS, "tCKAVGmax", "1600 ps", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "tCKAVGmax", "expected 1600 ps", summary);
    }

    if (info->maximum_data_rate_mts == TARGET_SPEED_MTS)
    {
        ReportResult(
            SPD_STATUS_PASS, "Maximum Data Rate", "3200 MT/s", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "Maximum Data Rate", "expected 3200 MT/s", summary);
    }

    if (info->cas_decoded)
    {
        ReportResult(
            SPD_STATUS_PASS, "CAS Decode", "CAS bitmap decoded", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "CAS Decode", "CAS bitmap decode failed", summary);
    }

    if ((!info->cas_bitmap_empty) && (info->supported_cas_count > 0U))
    {
        ReportResult(
            SPD_STATUS_PASS, "CAS Bitmap", "supported CAS values present", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "CAS Bitmap", "CAS bitmap is empty", summary);
    }

    if (!info->cas_reserved_bit_set)
    {
        ReportResult(
            SPD_STATUS_PASS, "CAS Reserved Bit", "Byte 23 bit 6 = 0", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "CAS Reserved Bit", "Byte 23 bit 6 must be 0", summary);
    }

    if (SPD_IsCasLatencySupported(info, 17U))
    {
        ReportResult(
            SPD_STATUS_PASS, "CAS CL17", "supported", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "CAS CL17", "expected supported", summary);
    }

    if (SPD_IsCasLatencySupported(info, 19U))
    {
        ReportResult(
            SPD_STATUS_PASS, "CAS CL19", "supported", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "CAS CL19", "expected supported", summary);
    }

    if (SPD_IsCasLatencySupported(info, 21U))
    {
        ReportResult(
            SPD_STATUS_PASS, "CAS CL21", "supported", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "CAS CL21", "expected supported", summary);
    }

    if (SPD_IsCasLatencySupported(info, 22U))
    {
        ReportResult(
            SPD_STATUS_PASS, "CAS CL22", "supported", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "CAS CL22", "required target CL not supported", summary);
    }

    {
        SPD_CasValidationResult cas_result;

        memset(
            &cas_result, 0, sizeof(cas_result)); 

        if (SPD_ValidateCas(
                info, 13750U, 625U, &cas_result) && cas_result.overall_pass &&
            (cas_result.required_cl == 22U) && (cas_result.selected_cl == 22U))
        {
            ReportResult(
                SPD_STATUS_PASS, "CAS Operating Point", "required CL22, selected CL22", summary);
        }
        else
        {
            ReportResult(
                SPD_STATUS_ERROR, "CAS Operating Point", "required CAS operating point not supported", summary);
        }
    }

    if (info->base_crc_valid) 
    {
        ReportResult(
            SPD_STATUS_PASS, "Base CRC", "stored CRC matches calculated CRC", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "Base CRC", "CRC mismatch", summary);
    }

    if (info->block1_crc_valid)
    {
        ReportResult(
            SPD_STATUS_PASS, "Block-1 CRC", "stored CRC matches calculated CRC", summary);
    }
    else
    {
        ReportResult(
            SPD_STATUS_ERROR, "Block-1 CRC", "CRC mismatch", summary);
    } 

    if (summary->error_count > 0U)
    {
        return SPD_STATUS_ERROR;
    }

    if (summary->warning_count > 0U)
    {
        return SPD_STATUS_WARNING;
    }

    return SPD_STATUS_PASS;
}

void SPD_PrintValidationSummary(const SPD_ValidationSummary *summary) 
{
    if (summary == NULL)
    {
        return;
    }

    printf("\n");
    printf("---------------------------------------\n");
    printf(" VALIDATION SUMMARY\n");
    printf("---------------------------------------\n");

    printf(
        "PASS                  : %u\n", summary->pass_count);

    printf(
        "WARNING               : %u\n", summary->warning_count);

    printf(
        "ERROR                 : %u\n", summary->error_count);

    printf(
        "NOT CHECKED           : %u\n", summary->not_checked_count);

    printf("----------------------------------------\n");

    if (summary->error_count > 0U)
    {
        printf(
            "Overall Status        : ERROR\n");
    }
    else if (summary->warning_count > 0U) 
    {
        printf(
            "Overall Status        : WARNING\n");
    }
    else
    {
        printf(
            "Overall Status        : PASS\n");
    }

    printf("----------------------------------------\n");
}  