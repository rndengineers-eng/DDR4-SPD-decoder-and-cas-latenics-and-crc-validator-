#ifndef SPD_VALIDATOR_H
#define SPD_VALIDATOR_H

#include "spd_decoder.h"

#include <stdbool.h>
#include <stdint.h> 

typedef enum
{
    SPD_STATUS_PASS = 0,
    SPD_STATUS_WARNING,
    SPD_STATUS_ERROR,
    SPD_STATUS_NOT_CHECKED

} SPD_ValidationStatus;

typedef struct
{
    unsigned int pass_count;
    unsigned int warning_count;
    unsigned int error_count;
    unsigned int not_checked_count;

} SPD_ValidationSummary;

typedef struct
{
    bool cas_decoded;

    bool bitmap_nonempty;

    bool reserved_bit_clear;

    bool operating_point_supported;

    uint8_t required_cl;

    uint8_t selected_cl;

    bool overall_pass;

} SPD_CasValidationResult;

SPD_ValidationStatus SPD_Validate(const SPD_Image *image, const SPD_DecodedInfo *info,
    SPD_ValidationSummary *summary); 

bool SPD_ValidateCas(const SPD_DecodedInfo *info, uint32_t taa_min_ps,
    uint32_t tck_ps, SPD_CasValidationResult *result); 

void SPD_PrintValidationSummary(const SPD_ValidationSummary *summary);

void SPD_PrintCasValidation(const SPD_CasValidationResult *result);

#endif 