/***************************************************************************//**
 * \file mtb_nlu.c
 *
 * \brief
 * The file contains NLU related API
 *
 *******************************************************************************
 * (c) 2019-2024, Cypress Semiconductor Corporation (an Infineon company) or
 * an affiliate of Cypress Semiconductor Corporation.  All rights reserved.
 *******************************************************************************
 * This software, including source code, documentation and related materials
 * ("Software"), is owned by Cypress Semiconductor Corporation or one of its
 * subsidiaries ("Cypress") and is protected by and subject to worldwide patent
 * protection (United States and foreign), United States copyright laws and
 * international treaty provisions. Therefore, you may use this Software only
 * as provided in the license agreement accompanying the software package from
 * which you obtained this Software ("EULA").
 *
 * If no EULA applies, Cypress hereby grants you a personal, non-exclusive,
 * non-transferable license to copy, modify, and compile the Software source
 * code solely for use in connection with Cypress's integrated circuit products.
 * Any reproduction, modification, translation, compilation, or representation
 * of this Software except as specified above is prohibited without the express
 * written permission of Cypress.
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
 * including Cypress's product in a High Risk Product, the manufacturer of such
 * system or application assumes all risk of such use and in doing so agrees to
 * indemnity Cypress against all liability.
 *******************************************************************************/

/*******************************************************************************
 * Include header file
 ******************************************************************************/
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "ifx_pre_post_process.h"
#include "ifx_sp_common_priv.h"
#include "ifx_sp_utils_priv.h"
#include "ifx_sp_utils.h"
#include "ifx_va_prms.h"
#include "cy_audio_license.h"

#include "mtb_ml.h"
#include "mtb_ml_model_16x8.h"
#include "cy_result.h"
#include "AM_LSTM_tflm_model_int16x8.h"

#include "mtb_nlu.h"

#if defined(ENABLE_TRACE)
#include "cy_retarget_io.h"
#endif
/******************************************************************************
 * Defines
 *****************************************************************************/
#undef AM_LOOKBACK
#define AM_LOOKBACK 5

/******************************************************************************
 * Constants
 *****************************************************************************/
//#define ENABLE_TRACE
/******************************************************************************
 * Variables
 *****************************************************************************/
/* Model structure */
static mtb_ml_model_16x8_t* mtb_ml_model_obj;

static void* pre_proc_hpf_obj = NULL;
static void* sod_obj = NULL;
static void* feature_obj = NULL;
static void* dfww_obj = NULL;
static void* dfcmd_obj = NULL;

static int32_t sod_prms[] = {
    0,     /* manunally generated configuration file set configuration version to zero */
    16000, /* sampling rate */
    160,   /* input frmae size */
    IFX_PRE_PROCESS_IP_COMPONENT_SOD,     /* IP_compnent_id: SOD */
    2,     /* number of parameters */
    400,   /* gap setting */
    16384  /* sensitivity */
};

static int32_t pre_proc_hpf_prms[] = {
    0,     /* manunally generated configuration file set configuration version to zero */
    16000, /* sampling rate */
    160,   /* input frmae size */
    IFX_PRE_PROCESS_IP_COMPONENT_HPF,     /* IP_compnent_id: preprocess HPF */
    0,     /* number of parameters */
};

static int32_t denoise_prms[] = {
    0,     /* manunally generated configuration file set configuration version to zero */
    16000,   /* sampling rate */
    160,   /* audio frmae size in samples */
    IFX_PRE_PROCESS_IP_COMPONENT_DENOISE,     /* IP_compnent_id: DENOISE feature */
    1,     /* number of parameters in DENOISE feature */
    38,   /* DENOISE feature output size */
};

static int32_t dfww_prms[] = {
    0,     /* manunally generated configuration file set configuration version to zero */
    16000,   /* sampling rate */
    160,   /* audio frmae size in samples */
    IFX_POST_PROCESS_IP_COMPONENT_DFWWD,     /* IP_compnent_id: DFWWD feature */
    1,     /* number of parameters in DFWWD feature */
    500,   /* noactivty_timeout between SOD and WW in ms */
};

int32_t dfcmd_prms[] = {
  0,     /* manunally generated configuration file set configuration version to zero */
  16000,   /* sampling rate */
  160,   /* audio frmae size in samples */
  IFX_POST_PROCESS_IP_COMPONENT_DFCMD,     /* IP_compnent_id: DFCCMD feature */
  1,     /* number of parameters in DFCMD feature */
  2000,   /* maxwwgap between the end of the WW and the beginning of the commands in ms */
};

static mtb_wwd_nlu_buff_t *wwd_nlu_buff;

static int sodtrigcnt;
static int32_t CMDresult; // -2 = init (or reset), -1 = no (i.e. rejected), 1 = yes (i.e. detected), 0 = indecision
static int32_t feature_buf_cnt;

static mtb_nlu_config_t nlu_config;

// for debugging
#ifdef WWD_NLU_DEBUG
int frame_cnt;
int SODcnt;
#endif

/******************************************************************************
 * Functions
 *****************************************************************************/

static void get_variable_values_by_cmd_index(mtb_nlu_t* nluObj, int* intent_index, mtb_nlu_variable_t* variable_values, int* var_size)
{
    cy_rslt_t result;
    char commandtext[250] = {0};
    int indices[64] = {0};
    int Nindices;
    char number[3][20] = {0};
    char units[3][20] = {0};
    int Nunits;
    int Nnumbers;
    int intent;
    int index;
    int intent_map_array;
    int Nvariables;
    int variable;
    int variable_value;
    int var_idx = 0;

#if defined(ENABLE_TRACE)
    printf("CMD detected \r\n");
#endif
    result = ifx_get_command(dfcmd_obj, commandtext);
#if defined(ENABLE_TRACE)
    if (result)
    {
        printf("Error! IFX get command Failed!! Error code=%x\n\r", result);
    }
    printf("Command is %s \r\n", commandtext);
#endif

    result = ifx_get_command_indices_and_numbers(dfcmd_obj, indices, &Nindices, number, &Nnumbers, units, &Nunits);
    if (result)
    {
#if defined(ENABLE_TRACE)
        printf("Error IFX get command indices !! Error code=%x\n\r", result);
#endif
    }
    else
    {
#if defined(ENABLE_TRACE)
        printf("N indeces: %d (%d) : N numbers: %d (%s) : N Units: %d (%s) \n\r", Nindices, indices[0], Nnumbers, number, Nunits, units);
#endif
        index = indices[0];
        intent_map_array = 0;
        for (int i = 0; i < index; i++)
        {
            intent_map_array += nluObj->nlu_variable_data->intent_map_array_sizes[i];
        }
        intent = nluObj->nlu_variable_data->intent_map_array[intent_map_array];
        *intent_index = intent;        // adding +1 to match with Intent Defines MACROS as per SEROS Appendix 4
#if defined(ENABLE_TRACE)
        printf("Intent: %s\n\r", nluObj->nlu_variable_data->intent_name_list[intent]);
#endif

        Nvariables = nluObj->nlu_variable_data->intent_map_array[intent_map_array+1];
#if defined(ENABLE_TRACE)
        printf("Num variables: %d\n\r", Nvariables);
#endif

        if (Nvariables > 0)
        {
            for (int v = 0; v < Nvariables; v++)
            {
                variable = nluObj->nlu_variable_data->intent_map_array[intent_map_array+2*(v+1)];
#if defined(ENABLE_TRACE)
                printf("Var%d - Variable (%d) name: %s\n\r", v+1, variable, nluObj->nlu_variable_data->variable_name_list[variable]);
#endif
                variable_value = nluObj->nlu_variable_data->intent_map_array[intent_map_array+2*(v+1)+1];

                if (variable_value >= 0)
                {
                    int variable_map_array = 0;
                    int no_var = 0;
                    for (int i = 0; i < variable; i++)
                    {
                    	no_var = nluObj->nlu_variable_data->variable_phrase_sizes[i];
                    	if(0 == no_var)
                    	{
                    		no_var = 1;
                    	}
                        variable_map_array += no_var;
                    }
                    variable_values[var_idx].value = variable_value + variable_map_array;
                    variable_values[var_idx].unit_idx = -1;
                    var_idx++;

#if defined(ENABLE_TRACE)
                    printf("Variable value: (%d + %d) %s\n\r", variable_value, variable_map_array, nluObj->nlu_variable_data->variable_phrase_list[variable_map_array + variable_value]);
#endif
                }
                else
                {
#if defined(ENABLE_TRACE)
                    printf("\r\n");
#endif

                    for (int n = 0; n < Nnumbers; n++)
                    {
                        variable_values[var_idx].value = atoi(number[n]);
                        size_t numElements = nluObj->nlu_variable_data->NUM_UNIT_PHRASES;
                        for(int i = 0; i < numElements; i++)
                        {
                            if(strcasecmp(units[n], nluObj->nlu_variable_data->unit_phrase_list[i]) == 0)
                            {
                                variable_values[var_idx].unit_idx = i;
                                break;
                            }

                        }
                        var_idx++;

#if defined(ENABLE_TRACE)
                        printf("Variable number %d\n\r", n);
                        printf("Number value: %d\n\r", variable_values[var_idx].value);
                        printf("Number unit: %s" , units[n]);
#endif
                    }
                }
            }
        }
        else
        {
#if defined(ENABLE_TRACE)
            printf("No variables\n\r");
#endif
        }
    }

    *var_size = var_idx;
}

/*******************************************************************************
* Function Name: mtb_ml_inference_init
********************************************************************************
* Summary:
*  Initializes the neural network.
*
* Parameters:
*  None
*
* Returns:
*  The status of the initialization.
*
*******************************************************************************/
static cy_rslt_t mtb_ml_inference_init(void)
{
    cy_rslt_t result;

    /* Initialize the Neural Network */
    result = mtb_ml_model_16x8_init(&wwd_nlu_buff->am_model_bin, &wwd_nlu_buff->am_model_buffer, mtb_ml_model_obj);
    if (CY_RSLT_SUCCESS != result)
    {
        return result;
    }
    result = mtb_ml_model_16x8_rnn_reset_all_parameters(mtb_ml_model_obj);
    if (CY_RSLT_SUCCESS != result)
    {
        return result;
    }
    mtb_ml_model_obj->profiling = MTB_ML_PROFILE_DISABLE;
    /* Set the priority of NPU interrupt handler */
    mtb_ml_init(NPU_PRIORITY);

    return result;
}


static void ifx_reset_feature_buf(void)
{
    memset(wwd_nlu_buff->mtb_ml_input_buffer, 0, sizeof(float) * (FEATURE_BUF_SZ * N_SEQ));
}


static uint32_t ifx_reset_itsi_nlu(void)
{
    int ErrorHdl = 0;

    ErrorHdl = ifx_afe_hpf_reset(pre_proc_hpf_obj);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    ErrorHdl = speech_utils_sod_reset(sod_prms, sod_obj);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    ErrorHdl = ifx_itsi_feature_reset(feature_obj);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    ErrorHdl = ifx_dfww_state_reset(dfww_obj);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    ErrorHdl = ifx_dfcmd_state_reset(dfcmd_obj);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;

    ifx_reset_feature_buf();
    // Clear output_scores buffer
    memset(wwd_nlu_buff->output_scores, 0, sizeof(float) * ((N_PHONEMES + 1) * AM_LOOKBACK));

    // counters and flags
    sodtrigcnt = -100;
    CMDresult = -2; // initial non-CMD state
    feature_buf_cnt = 0;

#ifdef WWD_NLU_DEBUG
    frame_cnt = 0;
    SODcnt = 0;
#endif

    return IFX_SP_ENH_SUCCESS;
}


uint32_t mtb_nlu_init(mtb_nlu_t* nluObj, mtb_wwd_nlu_config_t *configObj)
{
    int ErrorHdl = 0;
    ifx_stc_pre_post_process_info_t pre_proc_hpf_info;
    ifx_stc_pre_post_process_info_t sod_info;
    ifx_stc_pre_post_process_info_t feature_info;
    ifx_stc_pre_post_process_info_t dfww_info;
    ifx_stc_pre_post_process_info_t dfcmd_info;
    int32_t scrtach_sz, am_predict_sz, persistent_mem_size = 0;
    (void)persistent_mem_size;


    // Setup WWD and NLU data buffers
    wwd_nlu_buff = configObj->wwd_nlu_buff_data;
    nlu_config.nlu_pre_silence_timeout = configObj->nlu_conf.nlu_config->nlu_pre_silence_timeout;
    nlu_config.nlu_command_timeout = configObj->nlu_conf.nlu_config->nlu_command_timeout;
    nluObj->nlu_variable_data = configObj->nlu_conf.nlu_variable_data;


    // Validate parameters
    if((NULL == nluObj) || (NULL == configObj) || (nlu_config.nlu_pre_silence_timeout > nlu_config.nlu_command_timeout))
    {
        return CY_NLU_RSLT_INVALID_PARAM;
    }

    if((nlu_config.nlu_pre_silence_timeout >= CY_NLU_PRE_SILENCE_MS_MIN) &&
            (nlu_config.nlu_pre_silence_timeout <= CY_NLU_PRE_SILENCE_MS_MAX))
    {
        dfcmd_prms[5] = nlu_config.nlu_pre_silence_timeout;
    }
    else
    {
        return CY_NLU_RSLT_INVALID_PARAM;
    }

    if((nlu_config.nlu_command_timeout < CY_NLU_COMMAND_TIMEOUT_MIN) ||
            (nlu_config.nlu_command_timeout > CY_NLU_COMMAND_TIMEOUT_MAX))
    {
        return CY_NLU_RSLT_INVALID_PARAM;
    }
    wwd_nlu_buff->nlu_timeout_counter = -1;

    /* Step 1: Parse and get required memory from configurations */
#ifdef ENABLE_IFX_PRE_PROCESS_HPF
    ErrorHdl = ifx_pre_post_process_parse(pre_proc_hpf_prms, &pre_proc_hpf_info);
#endif
    ErrorHdl = ifx_pre_post_process_parse(sod_prms, &sod_info);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;

    //AM NN model target for U55
    am_predict_sz = sizeof(mtb_ml_model_16x8_t);
    mtb_ml_model_obj = (mtb_ml_model_16x8_t*)malloc(am_predict_sz);
    if (mtb_ml_model_obj == NULL)
    {
        return IFX_SP_ENH_ERROR(IFX_PRE_PROCESS_IP_COMPONENT_AMPREDICT, IFX_SP_ENH_ERR_PERSISTEMT_MEM);
    }
    /* MTB-ML global memory should be counted as persistent memory */
    am_predict_sz += AM_LSTM_ARENA_SIZE + sizeof(mtb_ml_model_buffer_t) + N_SEQ * FEATURE_BUF_SZ + N_SEQ * FEATURE_BUF_SZ * sizeof(float);
    ErrorHdl = mtb_ml_inference_init();
    if (ErrorHdl) return ErrorHdl;

    /* Above persistent memory has already been defined as global buffers so no need to allocate here */
    persistent_mem_size = am_predict_sz;
    scrtach_sz = 0;

    ErrorHdl = ifx_pre_post_process_parse(denoise_prms, &feature_info);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    ErrorHdl = ifx_pre_post_process_parse(dfww_prms, &dfww_info);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    ErrorHdl = ifx_pre_post_process_parse(dfcmd_prms, &dfcmd_info);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;

    /* Step 2: Allocate memory (AMPREDICT persistent memory allocated in previous step) */
    pre_proc_hpf_info.memory.persistent_mem_pt = (char*)malloc(pre_proc_hpf_info.memory.persistent_mem);
    sod_info.memory.persistent_mem_pt = (char*)malloc(sod_info.memory.persistent_mem);
    feature_info.memory.persistent_mem_pt = (char*)malloc(feature_info.memory.persistent_mem);
    dfww_info.memory.persistent_mem_pt = (char*)malloc(dfww_info.memory.persistent_mem);
    dfcmd_info.memory.persistent_mem_pt = (char*)malloc(dfcmd_info.memory.persistent_mem);

    if (dfcmd_info.memory.persistent_mem_pt == NULL)
    {
        return IFX_SP_ENH_ERROR(IFX_POST_PROCESS_IP_COMPONENT_DFCMD, IFX_SP_ENH_ERR_PERSISTEMT_MEM);
    }
    persistent_mem_size += feature_info.memory.persistent_mem /*+ dfww_info.memory.persistent_mem */+ dfcmd_info.memory.persistent_mem +
                              pre_proc_hpf_info.memory.persistent_mem + sod_info.memory.persistent_mem;

    /* Get maximum scratch memory size */
    scrtach_sz = MAX(pre_proc_hpf_info.memory.scratch_mem, scrtach_sz);
    scrtach_sz = MAX(sod_info.memory.scratch_mem, scrtach_sz);
    scrtach_sz = MAX(feature_info.memory.scratch_mem, scrtach_sz);
    scrtach_sz = MAX(dfww_info.memory.scratch_mem, scrtach_sz);
    scrtach_sz = MAX(dfcmd_info.memory.scratch_mem, scrtach_sz);

    /* Allocate total scratch memory & shared with all components */
    feature_info.memory.scratch_mem_pt = (char*)malloc(scrtach_sz);

    wwd_nlu_buff->ifx_scratch.scratch_pad = feature_info.memory.scratch_mem_pt;
    wwd_nlu_buff->ifx_scratch.scratch_size = scrtach_sz;
    wwd_nlu_buff->ifx_scratch.scratch_cnt = 0;
    dfww_info.memory.scratch_mem_pt = feature_info.memory.scratch_mem_pt;
    dfcmd_info.memory.scratch_mem_pt = feature_info.memory.scratch_mem_pt;
    pre_proc_hpf_info.memory.scratch_mem_pt = feature_info.memory.scratch_mem_pt;
    sod_info.memory.scratch_mem_pt = feature_info.memory.scratch_mem_pt;
    if (feature_info.memory.scratch_mem_pt == NULL)
    {
        return IFX_SP_ENH_ERROR(IFX_PRE_PROCESS_IP_COMPONENT_DENOISE, IFX_SP_ENH_ERR_SCRATCH_MEM_NULL);
    }

    dfww_obj         = wwd_nlu_buff->dfww_obj;
    pre_proc_hpf_obj = wwd_nlu_buff->pre_proc_hpf_obj;
    feature_obj      = wwd_nlu_buff->feature_obj;
    sod_obj          = wwd_nlu_buff->sod_obj;

    /* Step 3: Initialize containers/objects */
    if (pre_proc_hpf_obj == NULL)
    {
        ErrorHdl = ifx_pre_post_process_init(pre_proc_hpf_prms, &pre_proc_hpf_obj, &pre_proc_hpf_info);
        if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    }
    if (sod_obj == NULL)
    {
        ErrorHdl = ifx_pre_post_process_init(sod_prms, &sod_obj, &sod_info);
        if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    }
    if (feature_obj == NULL)
    {
        ErrorHdl = ifx_pre_post_process_init(denoise_prms, &feature_obj, &feature_info);
        if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    }
    if (dfww_obj == NULL)
    {
        ErrorHdl = itsi_dfwwd_init(configObj->ww_model_ptr, &dfww_obj, &(dfww_info.memory), dfww_prms[DFWW_PARM_INDEX]);
        if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    }
    ErrorHdl = itsi_dfcmd_init(configObj->cmd_model_ptr, configObj->nmb_model_ptr, &dfcmd_obj, &(dfcmd_info.memory), dfcmd_prms[DFCMD_PARM_INDEX]);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;

    ErrorHdl = ifx_reset_itsi_nlu();

    return CY_NLU_RSLT_SUCCESS;
}

uint32_t mtb_nlu_denit(mtb_nlu_t* nluObj)
{
    int ErrorHdl = 0;

    // free WWD and NLU persistent memory
#ifdef ENABLE_IFX_PRE_PROCESS_HPF
    if (pre_proc_hpf_obj != NULL)
    {
        free(pre_proc_hpf_obj);
        pre_proc_hpf_obj = NULL;
    }
#endif
    if (sod_obj != NULL)
    {
        free(sod_obj);
        sod_obj = NULL;
    }
    if (feature_obj != NULL)
    {
        ErrorHdl = itsi_feature_deinit(feature_obj);
        if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
        free(feature_obj);
        feature_obj = NULL;
    }
    if (dfww_obj != NULL)
    {
        free(dfww_obj);
        dfww_obj = NULL;
    }
    free(dfcmd_obj);
    dfcmd_obj = NULL;
    free(mtb_ml_model_obj);
    mtb_ml_model_obj = NULL;

    /* free scratch memory */
    ifx_mem_reset(&wwd_nlu_buff->ifx_scratch);
    free(wwd_nlu_buff->ifx_scratch.scratch_pad);
    wwd_nlu_buff->ifx_scratch.scratch_pad = NULL;
    return CY_NLU_RSLT_SUCCESS;
}

uint32_t mtb_nlu_process(mtb_nlu_t* nluObj, int16_t * mic_frame, mtb_nlu_state_t * nlu_state, int* intent_index, mtb_nlu_variable_t* variable_values, int* var_size)
{
    uint32_t ret;

    // NLU COMMAND Timeout Handler

    /* First time executing NLU process after WWD detection */
    if(wwd_nlu_buff->nlu_timeout_counter == -1)
    {
        wwd_nlu_buff->nlu_timeout_counter = (nlu_config.nlu_command_timeout/NLU_PROCESS_EX_TIME);
    }

    if(wwd_nlu_buff->nlu_timeout_counter > 0)
    {
        wwd_nlu_buff->nlu_timeout_counter--;
        if(wwd_nlu_buff->nlu_timeout_counter == 0)
        {
            *nlu_state = CY_NLU_NOT_DETECTED;
            *intent_index = CMDresult = -1;
            return CY_NLU_RSLT_COMMAND_TIMEOUT;
        }
    }
    

    /* Check for the license expiration of the audio library */
    if(cy_afe_lib_is_license_expired())
    {
        return CY_NLU_RSLT_LICENSE_ERROR;
    }

    // run SOD
    bool is_sod_detected;
#if defined(DETAILED_PROFILE) && !defined(_MSC_VER)
    cy_profiler_start();
#endif
    ret = ifx_sod_process((int16_t*)mic_frame, sod_obj, &is_sod_detected);
    if (ret != IFX_SP_ENH_SUCCESS) return ret;
#if defined(DETAILED_PROFILE) && !defined(_MSC_VER)
    cy_profiler_stop();
    cycle0 += cy_profiler_get_cycles();
    sod_fm++;
#endif
#ifdef WWD_NLU_DEBUG
    frame_cnt++;
#endif

    if (wwd_nlu_buff->WWD_DetectEvent)
    {
        wwd_nlu_buff->WWD_DetectEvent = false;
        if (CMDresult == -2)
        {
            sodtrigcnt = 0;
        }
        CMDresult = 0;
        *nlu_state = CMDresult;

        ret = ifx_reset_dfww(dfww_obj);
        if (ret != IFX_SP_ENH_SUCCESS) return ret;

        ret = ifx_reset_dfcmd(dfcmd_obj, -1);
        if (ret != IFX_SP_ENH_SUCCESS) return ret;
    }

    if (is_sod_detected)
    {
#if defined(ENABLE_TRACE)
        printf("NLU_SOD\r\n");
#endif
        if (CMDresult == -2)
        {
            sodtrigcnt = 0;
        }
        CMDresult = 0;
        *nlu_state = CMDresult;

        ret = ifx_reset_dfww(dfww_obj);
        if (ret != IFX_SP_ENH_SUCCESS) return ret;

        ret = ifx_reset_dfcmd(dfcmd_obj, -1);
        if (ret != IFX_SP_ENH_SUCCESS) return ret;

#ifdef WWD_NLU_DEBUG
        SODcnt++;
#if defined(ENABLE_TRACE)
        printf("SOD Detected: %d\n", SODcnt);
#endif
#endif
    }

    /* run pre_process_hpf */
#if defined(DETAILED_PROFILE) && !defined(_MSC_VER)
    cy_profiler_start();
#endif
    ifx_time_pre_process(mic_frame, NULL, pre_proc_hpf_obj, IFX_PRE_PROCESS_IP_COMPONENT_HPF, mic_frame, NULL);
#if defined(DETAILED_PROFILE) && !defined(_MSC_VER)
    cy_profiler_stop();
    cycle1 += cy_profiler_get_cycles();
#endif

    /* do features and AM every frame */
    for (int i = 0; i < FRAME_SIZE_16K; i++)
    {
        wwd_nlu_buff->xIn[i] = (float)mic_frame[i];
    }

    //2. Compute Features
    ret = itsi_feature_process_frame(wwd_nlu_buff->xIn, feature_obj, wwd_nlu_buff->features);
    if (ret != IFX_SP_ENH_SUCCESS)
    {
        return ret;
    }
#if defined(DETAILED_PROFILE) && !defined(_MSC_VER)
    cy_profiler_stop();
    cycle2 += cy_profiler_get_cycles();
#endif

    //3. inference
    float* buf_pt_base = wwd_nlu_buff->mtb_ml_input_buffer;
    int i;
    // update input buffer
    int hop = 1;
    int total_values = N_SEQ * FEATURE_BUF_SZ;
    int value_to_move = (N_SEQ - hop) * FEATURE_BUF_SZ;
    int offset = hop * FEATURE_BUF_SZ;
    for (i = offset; i < total_values; i++)
    {
        buf_pt_base[i - offset] = buf_pt_base[i];
    }
    for (i = 0; i < offset; i++)
    {
        buf_pt_base[i + value_to_move] = wwd_nlu_buff->features[i];
    }

    feature_buf_cnt++;
    if (feature_buf_cnt == FRAMES_HOP)
    {
#if defined(DETAILED_PROFILE) && !defined(_MSC_VER)
        cy_profiler_start();
#endif
        /* shift the output_scores */
        for (i = (N_PHONEMES + 1) * AM_LOOKBACK - 1; i >= (N_PHONEMES + 1); i--)
        {
            wwd_nlu_buff->output_scores[i] = wwd_nlu_buff->output_scores[i - (N_PHONEMES + 1)];
        }

        int16_t* qntz_out = wwd_nlu_buff->data_feed_int;
        float val;
        float factor = 1.0f / mtb_ml_model_obj->input_scale;
        i = mtb_ml_model_obj->input_size;

        while (i > 0)
        {
            val = (*buf_pt_base++) * factor + mtb_ml_model_obj->input_zero_point;
            val += val > 0.0f ? 0.5f : -0.5f; /* Rounding make it more close to float model */
            *qntz_out++ = (int16_t)(__SSAT((int32_t)(val), 16));
            i--;
        }

        ret = mtb_ml_model_16x8_rnn_reset_all_parameters(mtb_ml_model_obj);
        if (CY_RSLT_SUCCESS != ret)
        {
            return IFX_SP_ENH_ERROR(IFX_PRE_PROCESS_IP_COMPONENT_AMPREDICT, IFX_SP_ENH_ERR_INFERERCE);
        }
        /* Feed the Model */
        ret = mtb_ml_model_16x8_run(mtb_ml_model_obj, wwd_nlu_buff->data_feed_int);
        if (CY_RSLT_SUCCESS != ret)
        {
            return IFX_SP_ENH_ERROR(IFX_PRE_PROCESS_IP_COMPONENT_AMPREDICT, IFX_SP_ENH_ERR_INFERERCE);
        }

        // convert result_buffer to output_scores
        {//convert inference output to float32
            int offset = mtb_ml_model_obj->output_zero_point;
            factor = mtb_ml_model_obj->output_scale;
            for (i = 0; i < mtb_ml_model_obj->output_size; i++)
            {
                wwd_nlu_buff->output_scores[i] = ((int)(mtb_ml_model_obj->output[i]) - offset) * factor;
            }
        }

        feature_buf_cnt = 0;
#if defined(DETAILED_PROFILE) && !defined(_MSC_VER)
        cy_profiler_stop();
        featurefm++;
        cycle3 += cy_profiler_get_cycles();
#endif
    }

    // post-WWD CMD processing
    *nlu_state = CMDresult;
    if ((CMDresult == 0) && (sodtrigcnt == 0))
    {// this has to be called every FRAMES_HOP !!
#if defined(DETAILED_PROFILE) && !defined(_MSC_VER)
        cy_profiler_start();
#endif
        ret = ifx_dfcmd(dfww_obj, dfcmd_obj, &wwd_nlu_buff->output_scores[(N_PHONEMES +1) * (AM_LOOKBACK - 2)], &CMDresult);
        *nlu_state = CMDresult;
        if (ret != IFX_SP_ENH_SUCCESS) return ret;
        if (CMDresult == 1)
        {
            CMDresult = -2;

            //Get intent index and variable data
            get_variable_values_by_cmd_index(nluObj, intent_index, variable_values, var_size);
        }
        else if (CMDresult == -1)
        {
            CMDresult = -2;
            return CY_NLU_RSLT_PRE_SILENCE_TIMEOUT;
        }
#if defined(DETAILED_PROFILE) && !defined(_MSC_VER)
        cy_profiler_stop();
        cycle5 += cy_profiler_get_cycles();
        cmdfm++;
#endif
    }

    sodtrigcnt++;
    if (sodtrigcnt == FRAMES_HOP)
    {/* this trigger DFWW/DFCMD to be called every FRAMES_HOP !! */
        sodtrigcnt = 0;
    }

    return CY_NLU_RSLT_SUCCESS;
}

uint32_t mtb_nlu_get_command(mtb_nlu_t* nluObj, char* commandtext)
{
    // Validate parameter
    if (NULL == commandtext)
    {
        return CY_NLU_RSLT_INVALID_PARAM;
    }

    // Get detected command string
    if (ifx_get_command(dfcmd_obj, commandtext))
    {
#if defined(ENABLE_TRACE)
        printf("Error! IFX get command Failed!!\n\r");
#endif
        return CY_NLU_RSLT_INVALID_PARAM;
    }
    return CY_NLU_RSLT_SUCCESS;
}

uint32_t mtb_nlu_timeout(mtb_nlu_t* nluObj, uint32_t timeout)
{
    if ((CY_NLU_COMMAND_TIMEOUT_MIN <= timeout) && (CY_NLU_COMMAND_TIMEOUT_MAX >= timeout))
    {
        nlu_config.nlu_command_timeout = timeout;
        return CY_NLU_RSLT_SUCCESS;
    }
    return CY_NLU_RSLT_INVALID_PARAM;
}
