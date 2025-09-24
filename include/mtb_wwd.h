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
 * @file mtb_wwd.h
 * @brief This the header file of ModusToolbox WWD middleware utility module
 *
 */
#ifndef PROJ_CM55_INC_MTB_WWD_H_
#define PROJ_CM55_INC_MTB_WWD_H_

#include <stdint.h>
#include "stdbool.h"
#include "cy_result.h"
#include "mtb_wwd_nlu_common.h"

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * @defgroup wwd_api Wake Word Detection (WWD) API
 * @brief API reference for WWD middleware.
 * 
 * This module provides Wake Word Detection functionality for speech recognition
 * and wake word identification.
 */

/**
 * @defgroup wwd_macros WWD Macros
 * @ingroup wwd_api
 * @brief Macros for WWD middleware.
 */

/**
 * @brief Maximum number of WWD detections allowed.
 * @ingroup wwd_macros
 */
#define WWD_DETECTION_LIMIT 50

/**
 * @brief Parameter index for DFWW.
 * @ingroup wwd_macros
 */
#define DFWW_PARM_INDEX 5

/**
 * @defgroup wwd_enums WWD Enumerated Types
 * @ingroup wwd_api
 * @brief Enumerated types for WWD middleware.
 */

/**
 * @defgroup wwd_structures WWD Structures
 * @ingroup wwd_api
 * @brief Data structures for WWD middleware.
 */

/**
 * @defgroup wwd_functions WWD Functions
 * @ingroup wwd_api
 * @brief Function prototypes for WWD middleware.
 */

/******************************************************************************
 * Typedefs
 *****************************************************************************/
/**
 * @enum mtb_wwd_rslt_t
 * @ingroup wwd_enums
 * @brief Result codes for WWD operations.
 *
 * This enum represents the result of the WWD detection process.
 */
typedef enum
{
    /** Operation successful. */
    CY_WWD_RSLT_SUCCESS=0,
    /** Invalid parameter. */
    CY_WWD_RSLT_INVALID_PARAM,
    /** WWD license expired. */
    CY_WWD_RSLT_LICENSE_ERROR,    
} mtb_wwd_rslt_t;

/**
 * @enum mtb_wwd_state_t
 * @ingroup wwd_enums
 * @brief WWD detection state.
 *
 * This enum represents the state of the WWD detection process.
 */
typedef enum
{
    /** No detection occurred. */
    CY_WWD_NOT_DETECTED = -1,
    /** Indecision in detection. */
    CY_WWD_INDECISION,
    /** Detection occurred. */
    CY_WWD_DETECTED
} mtb_wwd_state_t;

/******************************************************************************
 * Public definitions
 ******************************************************************************/

/******************************************************************************
 * Structures
 ******************************************************************************/
/**
 * @struct mtb_wwd_detection_data_t
 * @ingroup wwd_structures
 * @brief Structure for WWD detection data.
 *
 * @var mtb_wwd_detection_data_t::ww_index
 *   Index of the detected wake word.
 * @var mtb_wwd_detection_data_t::ww_text
 *   Pointer to the detected wake word text.
 */
typedef struct
{
    int ww_index;              /**< Index of the detected wake word. */
    unsigned char* ww_text;    /**< Pointer to the detected wake word text. */
}mtb_wwd_detection_data_t;

/**
 * @struct mtb_wwd_t
 * @ingroup wwd_structures
 * @brief Main WWD object structure.
 *
 * @var mtb_wwd_t::wwd_state
 *   Current WWD detection state.
 * @var mtb_wwd_t::callback
 *   Callback settings for WWD events.
 * @var mtb_wwd_t::pre_proc_hpf_obj
 *   Pointer to pre-processing high-pass filter object.
 * @var mtb_wwd_t::sod_obj
 *   Pointer to SOD object.
 * @var mtb_wwd_t::feature_obj
 *   Pointer to feature extraction object.
 * @var mtb_wwd_t::dfww_obj
 *   Pointer to DFWW object.
 * @var mtb_wwd_t::sodtrigcnt
 *   SOD trigger count.
 * @var mtb_wwd_t::WWDresult
 *   WWD result status (-2 = init/reset, -1 = no, 1 = yes, 0 = indecision).
 * @var mtb_wwd_t::feature_buf_cnt
 *   Feature buffer count.
 */
typedef struct
{
    mtb_wwd_state_t wwd_state;                  /**< Current WWD detection state. */
    mtn_wwd_nlu_callback_setting_t callback;    /**< Callback settings for WWD events. */
    void* pre_proc_hpf_obj;                     /**< Pointer to pre-processing high-pass filter object. */
    void* sod_obj;                              /**< Pointer to SOD object. */
    void* feature_obj;                          /**< Pointer to feature extraction object. */
    void* dfww_obj;                             /**< Pointer to DFWW object. */
    int sodtrigcnt;                             /**< SOD trigger count. */
    int32_t WWDresult;                          /**< WWD result status (-2 = init/reset, -1 = no, 1 = yes, 0 = indecision). */
    int32_t feature_buf_cnt;                    /**< Feature buffer count. */
}mtb_wwd_t;

/*******************************************************************************
 * Function Prototypes
 *******************************************************************************/
/**
 * \brief It intialize wake word detection
 *
 * \param[out] wwObj        : Pointer of WWD object.
 * \param[in] configObj     : Pointer to configuration .
 * \param[in] ww_model_ptr  : Pointer to ww model data generated by DEEPCRAFT voice assistance.
 * \return                  : CY_WWD_RSLT_SUCCESS - success
 *                          Error code - failure.
 *
 * \ingroup wwd_functions
 */
uint32_t mtb_wwd_init(mtb_wwd_t* wwdObj, mtb_wwd_nlu_config_t *configObj);
/**
 * \brief It deintialize wake word detection
 *
 * \param[in] wwObj         : Pointer of WWD object..
 * \return                  : CY_WWD_RSLT_SUCCESS - success
 *                          Error code - failure.
 *
 * \ingroup wwd_functions
 */
uint32_t mtb_wwd_deinit(mtb_wwd_t* wwObj);
/**
 * \brief It process mic dara for wake word detection
 *
 * \param[in] wwObj         : Pointer of WWD object.
 * \param[in] mic_frame     : Pointer mic data.
 * \param[out] ww_state     : Pointer to WW detection state.
 * \return                  : CY_WWD_RSLT_SUCCESS - success
 *                          Error code - failure.
 *
 * \ingroup wwd_functions
 */
uint32_t mtb_wwd_process(mtb_wwd_t* wwdObj, int16_t * mic_frame, mtb_wwd_state_t * ww_state);

/**
 * @defgroup wwd_api Wake Word Detection (WWD) API
 * @brief API reference for WWD middleware.
 */
/**
 * @addtogroup wwd_api
 * @{
 */
/** @} */

#if defined(__cplusplus)
}
#endif

#endif /* PROJ_CM55_INC_MTB_WWD_H_ */
