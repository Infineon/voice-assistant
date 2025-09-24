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
 * @file mtb_wwd_nlu_common.h
 * @brief This the header file of ModusToolbox WWD and NLU Common middleware utility module
 *
 */

#ifndef PROJ_CM55_INC_MTB_WWD_NLU_COMMON_H_
#define PROJ_CM55_INC_MTB_WWD_NLU_COMMON_H_

#include "stdint.h"
#include "ifx_va_prms.h"
#include "ifx_sp_common_priv.h"
#include "mtb_ml.h"

/**
 * @defgroup nlu_wwd_common_api NLU/WWD Common API
 * @brief API reference for NLU/WWD common middleware.
 * 
 * This module provides common functionality shared between NLU and WWD modules.
 */

/**
 * @defgroup nlu_wwd_common_macros NLU/WWD Common Macros
 * @ingroup nlu_wwd_common_api
 * @brief Macros for NLU/WWD common middleware.
 * @{
 */

/**
 * @brief Peak frame offset for NLU/WWD.
 * @ingroup nlu_wwd_common_macros
 */
#define PEAK_FRAME_OFFSET  3
/**
 * @brief NPU priority for NLU/WWD.
 * @ingroup nlu_wwd_common_macros
 */
#define NPU_PRIORITY       3

/**
 * @brief Macro to merge two tokens.
 * @ingroup nlu_wwd_common_macros
 */
#define MERGE(x, y) x##y
/**
 * @brief Macro to expand and merge two tokens.
 * @ingroup nlu_wwd_common_macros
 */
#define EXPAND_AND_MERGE(x, y) MERGE(x, y)

/**
 * @brief Macro to stringify a token.
 * @ingroup nlu_wwd_common_macros
 */
#define STR2(x) #x
/**
 * @brief Macro to stringify a token (wrapper).
 * @ingroup nlu_wwd_common_macros
 */
#define STR(x) STR2(x)

/**
 * @brief Macro to generate header file name string.
 * @ingroup nlu_wwd_common_macros
 */
#define HEADER(name) STR(name.h)
/**
 * @brief Macro to generate app header file name string.
 * @ingroup nlu_wwd_common_macros
 */
#define APP_HEADER(name) STR(app_##name.h)
/**
 * @brief Macro to generate config header file name string.
 * @ingroup nlu_wwd_common_macros
 */
#define CONFIG_HEADER(name) <name ##     _config.h>

/**
 * @brief Macro to generate WWD NLU header file name string.
 * @ingroup nlu_wwd_common_macros
 */
#define MTB_WWD_NLU_HEADER(name) HEADER(name)
/**
 * @brief Macro to generate WWD NLU app header file name string.
 * @ingroup nlu_wwd_common_macros
 */
#define MTB_WWD_NLU_APP_HEADER(name) APP_HEADER(name)
/**
 * @brief Macro to generate WWD NLU config header file name string.
 * @ingroup nlu_wwd_common_macros
 */
#define MTB_WWD_NLU_CONFIG_HEADER(name) CONFIG_HEADER(name)

/**
 * @brief Macro to generate WWD NLU config struct name.
 * @ingroup nlu_wwd_common_macros
 */
#define MTB_WWD_NLU_CONFIG_STRUCT(name) EXPAND_AND_MERGE(name, _##ww_nlu_configs)
/**
 * @brief Macro to generate WWD NLU config callback name.
 * @ingroup nlu_wwd_common_macros
 */
#define MTB_WWD_NLU_CONFIG_CALLBACK(name) EXPAND_AND_MERGE(name, _##wake_word_callback)
/**
 * @brief Macro to generate WWD NLU config number of wake words.
 * @ingroup nlu_wwd_common_macros
 */
#define MTB_WWD_NLU_CONFIG_NUM_WAKE_WORD(name) EXPAND_AND_MERGE(name, _##NO_OF_WAKE_WORD)
/**
 * @brief Macro to generate WWD NLU config max number of wake words.
 * @ingroup nlu_wwd_common_macros
 */
#define MTB_WWD_NLU_CONFIG_MAX_NUM_WAKE_WORD(name) EXPAND_AND_MERGE(name, _##NO_MAX_WAKE_WORD)
/**
 * @brief Macro to enable all wake words in WWD NLU config.
 * @ingroup nlu_wwd_common_macros
 */
#define MTB_WWD_NLU_CONFIG_EN_ALL_WAKE_WORD(name) EXPAND_AND_MERGE(name, _##ALL_WAKE_WORD)
/**
 * @brief Macro to generate WWD NLU wake word string.
 * @ingroup nlu_wwd_common_macros
 */
#define MTB_WWD_NLU_CONFIG_WAKE_WORD_STR(name) EXPAND_AND_MERGE(name, _##ww_str)

/**
 * @brief Macro to generate NLU intent name list.
 * @ingroup nlu_wwd_common_macros
 */
#define MTB_NLU_INTENT_NAME_LIST(name) EXPAND_AND_MERGE(name, _##intent_name_list)
/**
 * @brief Macro to generate NLU variable name list.
 * @ingroup nlu_wwd_common_macros
 */
#define MTB_NLU_VARIABLE_NAME_LIST(name) EXPAND_AND_MERGE(name, _##variable_name_list)
/**
 * @brief Macro to generate NLU variable phrase list.
 * @ingroup nlu_wwd_common_macros
 */
#define MTB_NLU_VARIABLE_PHRASE_LIST(name) EXPAND_AND_MERGE(name, _##variable_phrase_list)
/**
 * @brief Macro to generate NLU unit phrase list.
 * @ingroup nlu_wwd_common_macros
 */
#define MTB_NLU_UNIT_PHRASE_LIST(name) EXPAND_AND_MERGE(name, _##unit_phrase_list)

/**
 * @brief Maximum number of NLU variables.
 * @ingroup nlu_wwd_common_macros
 */
#define MTB_NLU_MAX_NUM_VARIABLES  (4U)

/** @} */

/**
 * @defgroup nlu_wwd_common_enums NLU/WWD Common Enumerated Types
 * @ingroup nlu_wwd_common_api
 * @brief Enumerated types for NLU/WWD common middleware.
 */

/**
 * @defgroup nlu_wwd_common_typedefs NLU/WWD Common Typedefs
 * @ingroup nlu_wwd_common_api
 * @brief Type definitions for NLU/WWD common middleware.
 */

/**
 * @defgroup nlu_wwd_common_structures NLU/WWD Common Structures
 * @ingroup nlu_wwd_common_api
 * @brief Data structures for NLU/WWD common middleware.
 */

/******************************************************************************
 * Typedefs
 *****************************************************************************/
/**
 * @enum mtb_wwd_nlu_events_t
 * @ingroup nlu_wwd_common_enums
 * @brief Events for WWD/NLU processing.
 */
typedef enum
{
    CY_EVENT_SOD=0,
    CY_EVENT_WWD,
    CY_EVENT_SOD_WWD,
} mtb_wwd_nlu_events_t;

/**
 * @typedef cy_callback_t
 * @ingroup nlu_wwd_common_typedefs
 * @brief Callback function type for WWD/NLU events.
 */
typedef void (*cy_callback_t)(mtb_wwd_nlu_events_t);

/**
 * @struct mtb_wwd_nlu_buff_t
 * @ingroup nlu_wwd_common_structures
 * @brief Buffer structure for WWD/NLU processing.
 *
 * @var mtb_wwd_nlu_buff_t::am_model_bin
 *   Acoustic model binary.
 * @var mtb_wwd_nlu_buff_t::am_model_buffer
 *   Acoustic model buffer.
 * @var mtb_wwd_nlu_buff_t::data_feed_int
 *   Pointer to integer data feed.
 * @var mtb_wwd_nlu_buff_t::mtb_ml_input_buffer
 *   Pointer to ML input buffer.
 * @var mtb_wwd_nlu_buff_t::ifx_scratch
 *   Scratch memory for IFX.
 * @var mtb_wwd_nlu_buff_t::output_scores
 *   Pointer to output scores.
 * @var mtb_wwd_nlu_buff_t::xIn
 *   Pointer to input features.
 * @var mtb_wwd_nlu_buff_t::features
 *   Pointer to extracted features.
 * @var mtb_wwd_nlu_buff_t::WWD_DetectEvent
 *   Flag to detect command right after wakeword.
 */
typedef struct
{
    mtb_ml_model_bin_t am_model_bin;    /**< Acoustic model binary. */
    mtb_ml_model_buffer_t am_model_buffer; /**< Acoustic model buffer. */
    int16_t *data_feed_int;             /**< Pointer to integer data feed. */
    float *mtb_ml_input_buffer;         /**< Pointer to ML input buffer. */
    ifx_scratch_mem_t ifx_scratch;      /**< Scratch memory for IFX. */
    float *output_scores;               /**< Pointer to output scores. */
    float *xIn;                         /**< Pointer to input features. */
    float *features;                    /**< Pointer to extracted features. */
    bool WWD_DetectEvent;               /**< Flag to detect command right after wakeword. */
    int32_t nlu_timeout_counter;        /**< Common counter to control the NLU timeout. */
    void *dfww_obj;                     /**< Common WWD object */
    void *feature_obj;                  /**< Common Feature object */
    void *sod_obj;                      /**< Common SOD object */
    void *pre_proc_hpf_obj;             /**< Pre-processing HPF object */
}mtb_wwd_nlu_buff_t;

/**
 * @struct mtn_wwd_nlu_callback_setting_t
 * @ingroup nlu_wwd_common_structures
 * @brief Callback setting structure for WWD/NLU.
 *
 * @var mtn_wwd_nlu_callback_setting_t::cb_for_event
 *   Event type for callback.
 * @var mtn_wwd_nlu_callback_setting_t::cb_function
 *   Callback function pointer.
 */
typedef struct
{
    mtb_wwd_nlu_events_t cb_for_event;  /**< Event type for callback. */
    cy_callback_t cb_function;           /**< Callback function pointer. */
} mtn_wwd_nlu_callback_setting_t;

/**
 * @struct mtb_wwd_conf_t
 * @ingroup nlu_wwd_common_structures
 * @brief Configuration structure for WWD.
 *
 * @var mtb_wwd_conf_t::callback
 *   Callback settings for WWD.
 */
typedef struct
{
    mtn_wwd_nlu_callback_setting_t callback; /**< Callback settings for WWD. */
}mtb_wwd_conf_t;

/**
 * @struct mtb_nlu_setup_array_t
 * @ingroup nlu_wwd_common_structures
 * @brief Setup array structure for NLU.
 *
 * @var mtb_nlu_setup_array_t::intent_name_list
 *   List of intent names.
 * @var mtb_nlu_setup_array_t::variable_name_list
 *   List of variable names.
 * @var mtb_nlu_setup_array_t::variable_phrase_list
 *   List of variable phrases.
 * @var mtb_nlu_setup_array_t::unit_phrase_list
 *   List of unit phrases.
 * @var mtb_nlu_setup_array_t::intent_map_array
 *   Intent map array.
 * @var mtb_nlu_setup_array_t::variable_phrase_sizes
 *   Sizes of variable phrase lists.
 * @var mtb_nlu_setup_array_t::unit_phrase_map_array
 *   Unit phrase map array.
 * @var mtb_nlu_setup_array_t::unit_phrase_map_array_sizes
 *   Sizes of unit phrase map arrays.
 * @var mtb_nlu_setup_array_t::NUM_UNIT_PHRASES
 *   Number of unit phrases.
 */
typedef struct{
    const char** intent_name_list;              /**< List of intent names. */
    const char** variable_name_list;            /**< List of variable names. */
    const char** variable_phrase_list;          /**< List of variable phrases. */
    const char** unit_phrase_list;              /**< List of unit phrases. */
    const int* intent_map_array;                /**< Intent map array. */
    const int* intent_map_array_sizes;			/**< Sizes of intent map arrays. */
    const int* variable_phrase_sizes;           /**< Sizes of variable phrase lists. */
    const int* unit_phrase_map_array;           /**< Unit phrase map array. */
    const int* unit_phrase_map_array_sizes;     /**< Sizes of unit phrase map arrays. */
    const int NUM_UNIT_PHRASES;                 /**< Number of unit phrases. */
}mtb_nlu_setup_array_t;

/**
 * @struct mtb_nlu_config_t
 * @ingroup nlu_wwd_common_structures
 * @brief Configuration structure for NLU.
 *
 * @var mtb_nlu_config_t::nlu_pre_silence_timeout
 *   Pre-silence timeout for NLU.
 * @var mtb_nlu_config_t::nlu_command_timeout
 *   Command timeout for NLU.
 */
typedef struct
{
    unsigned int nlu_pre_silence_timeout; /**< Pre-silence timeout for NLU. */
    unsigned int nlu_command_timeout;     /**< Command timeout for NLU. */
} mtb_nlu_config_t;

/**
 * @struct mtb_nlu_conf_t
 * @ingroup nlu_wwd_common_structures
 * @brief Configuration structure for NLU.
 *
 * @var mtb_nlu_conf_t::nlu_config
 *   Pointer to NLU configuration.
 * @var mtb_nlu_conf_t::nlu_variable_data
 *   Pointer to NLU variable data.
 */
typedef struct
{
    mtb_nlu_config_t *nlu_config;              /**< Pointer to NLU configuration. */
    mtb_nlu_setup_array_t *nlu_variable_data;  /**< Pointer to NLU variable data. */
}mtb_nlu_conf_t;

/**
 * @struct mtb_wwd_nlu_config_t
 * @ingroup nlu_wwd_common_structures
 * @brief WWD/NLU configuration structure.
 *
 * @var mtb_wwd_nlu_config_t::ww_model_ptr
 *   Pointer to wake word model.
 * @var mtb_wwd_nlu_config_t::cmd_model_ptr
 *   Pointer to command model.
 * @var mtb_wwd_nlu_config_t::nmb_model_ptr
 *   Pointer to NMB model.
 * @var mtb_wwd_nlu_config_t::ww_conf
 *   Pointer to WWD configuration.
 * @var mtb_wwd_nlu_config_t::nlu_conf
 *   NLU configuration.
 * @var mtb_wwd_nlu_config_t::wwd_nlu_buff_data
 *   Pointer to WWD/NLU buffer data.
 */
typedef struct
{
    const char* ww_model_ptr;                   /**< Pointer to wake word model. */
    const char* cmd_model_ptr;                  /**< Pointer to command model. */
    const char* nmb_model_ptr;                  /**< Pointer to NMB model. */
    mtb_wwd_conf_t *ww_conf;                    /**< Pointer to WWD configuration. */
    mtb_nlu_conf_t nlu_conf;                    /**< NLU configuration. */
    mtb_wwd_nlu_buff_t *wwd_nlu_buff_data;      /**< Pointer to WWD/NLU buffer data. */
} mtb_wwd_nlu_config_t;

#if defined(__cplusplus)
}
#endif

#endif /* PROJ_CM55_INC_MTB_WWD_NLU_COMMON_H_ */
