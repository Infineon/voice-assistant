/*
 * Copyright 2025, Cypress Semiconductor Corporation (an Infineon company) or
 * an affiliate of Cypress Semiconductor Corporation.  All rights reserved.
 *
 * This software, including source code, documentation and related
 * materials ("Software") is owned by Cypress Semiconductor Corporation
 * or one of its affiliates ("Cypress") and is protected by and subject to
 * worldwide patent protection (United States and foreign),
 * United States copyright laws and international treaty provisions.
 * Therefore, you may use this Software only as provided in the license
 * agreement accompanying the software package from which you
 * obtained this Software ("EULA").
 * If no EULA applies, Cypress hereby grants you a personal, non-exclusive,
 * non-transferable license to copy, modify, and compile the Software
 * source code solely for use in connection with Cypress's
 * integrated circuit products.  Any reproduction, modification, translation,
 * compilation, or representation of this Software except as specified
 * above is prohibited without the express written permission of Cypress.
 *
 * Disclaimer: THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, NONINFRINGEMENT, IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE. Cypress
 * reserves the right to make changes to the Software without notice. Cypress
 * does not assume any liability arising out of the application or use of the
 * Software or any product or circuit described in the Software. Cypress does
 * not authorize its products for use in any products where a malfunction or
 * failure of the Cypress product may reasonably be expected to result in
 * significant property damage, injury or death ("High Risk Product"). By
 * including Cypress's product in a High Risk Product, the manufacturer
 * of such system or application assumes all risk of such use and in doing
 * so agrees to indemnify Cypress against all liability.
 */

/**
 * @file mtb_nlu.h
 * @brief This the header file of ModusToolbox NLU middleware utility module
 *
 */

#ifndef PROJ_CM55_INC_MTB_NLU_H_
#define PROJ_CM55_INC_MTB_NLU_H_

#include <stdint.h>
#include "stdbool.h"
#include "mtb_wwd_nlu_common.h"

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * @defgroup nlu_api Natural Language Understanding (NLU) API
 * @brief API reference for NLU middleware.
 * 
 * This module provides Natural Language Understanding functionality for speech recognition
 * and command interpretation.
 */

/**
 * @defgroup nlu_macros NLU Macros
 * @ingroup nlu_api
 * @brief Macros for NLU middleware.
 */

/**
 * @brief Minimum NLU sensitivity value.
 * @ingroup nlu_macros
 */
#define CY_NLU_SENSITIVITY_MIN 0

/**
 * @brief Maximum NLU sensitivity value.
 * @ingroup nlu_macros
 */
#define CY_NLU_SENSITIVITY_MAX 100

/**
 * @brief Minimum pre-silence in ms for NLU.
 * @ingroup nlu_macros
 */
#define CY_NLU_PRE_SILENCE_MS_MIN         0
/**
 * @brief Maximum pre-silence in ms for NLU.
 * @ingroup nlu_macros
 */
#define CY_NLU_PRE_SILENCE_MS_MAX         5000

/**
 * @brief Minimum command timeout in ms for NLU.
 * @ingroup nlu_macros
 */
#define CY_NLU_COMMAND_TIMEOUT_MIN        0
/**
 * @brief Maximum command timeout in ms for NLU.
 * @ingroup nlu_macros
 */
#define CY_NLU_COMMAND_TIMEOUT_MAX        60000

/**
 * @brief NLU detection limit.
 * @ingroup nlu_macros
 */
#define NLU_DETECTION_LIMIT               50
/**
 * @brief Minimum intent index for NLU.
 * @ingroup nlu_macros
 */
#define CY_NLU_INTENT_INDEX_MIN           0

/**
 * @brief DFWW parameter index for NLU.
 * @ingroup nlu_macros
 */
#define DFWW_PARM_INDEX                   5
/**
 * @brief DFCMD parameter index for NLU.
 * @ingroup nlu_macros
 */
#define DFCMD_PARM_INDEX                  5

/**
 * @brief NLU process execution time in ms.
 * @ingroup nlu_macros
 */
#define NLU_PROCESS_EX_TIME               10

/**
 * @defgroup nlu_enums NLU Enumerated Types
 * @ingroup nlu_api
 * @brief Enumerated types for NLU middleware.
 */

/**
 * @defgroup nlu_structures NLU Structures
 * @ingroup nlu_api
 * @brief Data structures for NLU middleware.
 */

/**
 * @defgroup nlu_functions NLU Functions
 * @ingroup nlu_api
 * @brief Function prototypes for NLU middleware.
 */

/******************************************************************************
 * Macros
 *****************************************************************************/

/******************************************************************************
 * Typedefs
 *****************************************************************************/
/**
 * @enum mtb_nlu_state_t
 * @ingroup nlu_enums
 * @brief NLU detection state.
 *
 * This enum represents the state of the NLU detection process.
 */
typedef enum
{
    /** Init state */
    CY_NLU_INIT_STATE = -2,
    /** No detection occurred. */
    CY_NLU_NOT_DETECTED = -1,
    /** Indecision in detection. */
    CY_NLU_INDECISION,
    /** Detection occurred. */
    CY_NLU_DETECTED
} mtb_nlu_state_t;

/**
 * @enum mtb_nlu_rslt_t
 * @ingroup nlu_enums
 * @brief Result codes for NLU operations.
 *  
 * This enum represents the result of the NLU detection process.
 */
typedef enum
{
    /** Operation successful. */
    CY_NLU_RSLT_SUCCESS = 0,
    /** Invalid parameter. */
    CY_NLU_RSLT_INVALID_PARAM,
    /** Pre-silence timeout occurred. */
    CY_NLU_RSLT_PRE_SILENCE_TIMEOUT,
    /** Command timeout occurred. */
    CY_NLU_RSLT_COMMAND_TIMEOUT,
    /** NLU license expired. */
    CY_NLU_RSLT_LICENSE_ERROR,
} mtb_nlu_rslt_t;

/******************************************************************************
 * Public definitions
 ******************************************************************************/

/******************************************************************************
 * Structures
 ******************************************************************************/
/**
 * @struct mtb_nlu_variable_t
 * @ingroup nlu_structures
 * @brief Structure for NLU variable value and its unit index.
 *
 * This structure holds a variable value and its associated unit index as detected by the NLU engine.
 *
 * @var mtb_nlu_variable_t::value
 *   Detected variable value.
 * @var mtb_nlu_variable_t::unit_idx
 *   Index of the detected unit.
 */
typedef struct
{
    int value;      /**< Detected variable value. */
    int unit_idx;   /**< Index of the detected unit. */
} mtb_nlu_variable_t;

/**
 * @struct mtb_nlu_t
 * @ingroup nlu_structures
 * @brief Main NLU object structure.
 *
 * This structure contains the state, configuration, and variable data for the NLU engine.
 *
 * @var mtb_nlu_t::nlu_state
 *   Current NLU detection state.
 * @var mtb_nlu_t::nlu_config
 *   NLU configuration.
 * @var mtb_nlu_t::nlu_variable_data
 *   Pointer to variable data array.
 */
typedef struct
{
    mtb_nlu_state_t nlu_state;                  /**< Current NLU detection state. */
    mtb_nlu_config_t nlu_config;                /**< NLU configuration. */
    mtb_nlu_setup_array_t *nlu_variable_data;   /**< Pointer to variable data array. */
} mtb_nlu_t;

/*******************************************************************************
 * Function Prototypes
 *******************************************************************************/
/**
 * \brief It intialize NLU detection.
 *
 * \param[out] nluObj       : Pointer of nlu object.
 * \param[in] configObj       : Pointer to configuration
 * \return                  CY_NLU_RSLT_SUCCESS - success
 *                          : Error code - failure.
 *
 * \ingroup nlu_functions
 */
uint32_t mtb_nlu_init(mtb_nlu_t* nluObj, mtb_wwd_nlu_config_t *configObj);
/**
 * \brief It deintialize NLU detection.
 *
 * \param[in] nluObj        : Pointer of nlu object.
 * \return                  CY_NLU_RSLT_SUCCESS - success
 *                          : Error code - failure.
 *
 * \ingroup nlu_functions
 */
uint32_t mtb_nlu_denit(mtb_nlu_t* nluObj);
/**
 * \brief It process mic data for NLU detection.
 *
 * \param[in] nluObj          : Pointer of nlu object.
 * \param[in] mic_frame       : Pointer to mic data.
 * \param[out] nlu_state      : Pointer NLU detection state.
 * \param[out] intent_index   : Pointer detected intent index.
 * \param[out] variable_values: Pointer detected variables list.
 * \param[out] var_size       : Pointer to number of variable
 * \return                    CY_NLU_RSLT_SUCCESS - success
 *                            : Error code - failure.
 *
 * \ingroup nlu_functions
 */
uint32_t mtb_nlu_process(mtb_nlu_t* nluObj, int16_t * mic_frame, mtb_nlu_state_t * nlu_state, int* intent_index, mtb_nlu_variable_t* variable_values, int* var_size);
/**
 *\brief It gives NLU detection data in string.
 *
 * \param[in] nluObj        : Pointer of NLU object.
 * \param[out] commandtext  : Pointer NLU detection data string.
 * \return                  CY_NLU_RSLT_SUCCESS - success
 *                          : Error code - failure.
 *
 * \ingroup nlu_functions
 */
uint32_t mtb_nlu_get_command(mtb_nlu_t* nluObj, char* commandtext);
/**
 *\brief It reset NLU detection.
 *
 * \param[in] nluObj        : Pointer NLU detection data.
 * \return                  CY_NLU_RSLT_SUCCESS - success
 *                          : Error code - failure.
 *
 * \ingroup nlu_functions
 */
uint32_t mtb_nlu_reset(mtb_nlu_t* nluObj);
/**
 * \brief It set timeout of NLU detection
 *
 * \param[in] nluObj        : Pointer of NLU object.
 * \param[in] timeout       : Timeout in ms for NLU detection once WW detected.
 * \return                  CY_NLU_RSLT_SUCCESS - success
 *                          : Error code - failure.
 *
 * \ingroup nlu_functions
 */
uint32_t mtb_nlu_timeout(mtb_nlu_t* nluObj, uint32_t timeout);

/**
 * \brief It is used to get detected command text process.
 *
 * \param[out] commandtext       : pointer to character string of detected command text
 * \param[in]  cmdStrucPt        : Pointer to command data structure container
 * \return                       Return 0 when success, otherwise return error code from specific ifx  process module.
 *                                 Please note error code is 8bit LSB, line number where the error happened in
 *                                 code is in 16bit MSB, and its IP component index if applicable will be at
 *                                 bit 8 to 15 in the combined 32bit return value.
 *
 * \ingroup nlu_functions
 */
uint32_t ifx_get_command(void* DFcmdStrucPt, char* commandtext);

/**
 * \brief  It is used to get detected command details.
 * This function returns the command index or indices (*indices) that were detected.
 * These indices map back into the original command list that was trained for
 * detection. Note that one or two indices may be returned, depending on the
 * structure of the original command.  The number of indices actually returned is
 * given by the value of the returned parameter (*Nindices).
 *
 * This function also returns any numbers and appropriate units of such numbers. As
 * there are many types of number fields supported with different formats, the numbers
 * (such as time) that the higher level calling function can reformat or convert to
 * integers as desired.  The total number of numbers returned in the (*numbers) field is
 * given by the return value (*Nnumbers).
 *
 * The units corresponding to each number are returned in the char array
 * ((*units)[20]).  Based on the command recognized, the higher layers know what any
 * subsequent number returned refers to and whether or not that number includes any
 * units. The total number of units returned (which may not equal the number of numbers)
 * is returned in (* Nunits).
 *
 * As of the current release, the numbers fields supported include:
 * - Numbers - the format is 'xxx', NNumbers = 1
 *       units: degree(s), percent, level(s), hour(s), minute(s), second(s),
 *              day(s), no units
 *              Nunits = 1
 *
 * - Time - the format is 'xx:yy' where xx is the 12-hour hours, and yy is minutes, NNumbers = 1
 *       units: 'AM' or 'PM'
 *              Nunits = 1
 *
 * - Duration - the format is 'xxx', NNumbers = 1 to 3
 *       units: hour(s), minute(s), second(s)
 *              Nunits = NNumbers = 1 to 3
 *
 * - Ordinals - the format is 'xxx', NNumbers = 1
 *       units: none
 *              Nunits = 0
 *
 * \param[out] indices           : pointer to detected command indices
 * \param[out] Nindices          : pointer to an integer specifies the number of detected command indices (1 or 2) is returned.
 * \param[out] numbers           : pointer to array of char of size 3 of detected numbers in char, each array of length 20 chars.
 * \param[out] Nnumbers          : pointer to integer specifies the number of numbers (-1 to 3) that are returned, with -1 represents
                                   no numbers was recognized but expected.
 * \param[out] units             : pointer to array of char of size 3 of detected unit, each array of length 20 chars.
 * \param[out] Nunits            : pointer to integer specifies the number of detected units (-1 to 3) that are returned, with -1 represents
                                   no number unit was recognized but expected.
 * \param[in]  cmdStrucPt        : Pointer to command data structure container
 * \return                       Return 0 when success, otherwise return error code from specific ifx process module.
 *                                 Please note error code is 8bit LSB, line number where the error happened in
 *                                 code is in 16bit MSB, and its IP component index if applicable will be at
 *                                 bit 8 to 15 in the combined 32bit return value.
 *
 * \ingroup nlu_functions
 */
uint32_t ifx_get_command_indices_and_numbers(void* DFcmdStrucPt, int* indices, int* Nindices, char (*numbers)[20], int* Nnumbers, char (*units)[20], int* Nunits);

/**
 * @defgroup nlu_api Natural Language Understanding (NLU) API
 * @brief API reference for NLU middleware.
 */
/**
 * @addtogroup nlu_api
 * @{
 */

/** @} */

#if defined(__cplusplus)
}
#endif

#endif /* PROJ_CM55_INC_MTB_NLU_H_ */
