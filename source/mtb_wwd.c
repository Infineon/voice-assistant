/***************************************************************************//**
 * \file mtb_nlu.c
 *
 * \brief
 * The file contains WWD related API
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
#include "mtb_wwd.h"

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


#if defined(ENABLE_TRACE)
#include "cy_retarget_io.h"
#endif
/******************************************************************************
 * Defines
 *****************************************************************************/
#undef AM_LOOKBACK
#define AM_LOOKBACK 5
//#define MIPS_REDUCE
/******************************************************************************
 * Constants
 *****************************************************************************/

/******************************************************************************
 * Variables
 *****************************************************************************/
/* Model structure */
static mtb_ml_model_16x8_t* mtb_ml_model_obj;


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

#ifdef MIPS_REDUCE
static int32_t test_dfcmd_prms[] = {
  0,     /* manunally generated configuration file set configuration version to zero */
  16000,   /* sampling rate */
  160,   /* audio frmae size in samples */
  IFX_POST_PROCESS_IP_COMPONENT_DFCMD,     /* IP_compnent_id: DFCCMD feature */
  1,     /* number of parameters in DFCMD feature */
  2000,   /* maxwwgap between the end of the WW and the beginning of the commands in ms */
};
#endif


static mtb_wwd_nlu_buff_t *wwd_nlu_buff;

// for debugging
#ifdef WWD_NLU_DEBUG
int frame_cnt;
int SODcnt;
#endif

/******************************************************************************
 * Functions
 *****************************************************************************/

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


static uint32_t ifx_reset_itsi_wwd(mtb_wwd_t* wwdObj)
{
    int ErrorHdl = 0;

    ErrorHdl = ifx_afe_hpf_reset(wwdObj->pre_proc_hpf_obj);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    ErrorHdl = speech_utils_sod_reset(sod_prms, wwdObj->sod_obj);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    ErrorHdl = ifx_itsi_feature_reset(wwdObj->feature_obj);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    ErrorHdl = ifx_dfww_state_reset(wwdObj->dfww_obj);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;

    ifx_reset_feature_buf();
    // Clear output_scores buffer
    memset(wwd_nlu_buff->output_scores, 0, sizeof(float) * ((N_PHONEMES + 1) * AM_LOOKBACK));

    // counters and flags
    wwdObj->sodtrigcnt = -100;
    wwdObj->WWDresult = -2; // initial non-WWD state
    wwdObj->feature_buf_cnt = 0;

#ifdef WWD_NLU_DEBUG
    frame_cnt = 0;
    SODcnt = 0;
#endif

    return IFX_SP_ENH_SUCCESS;
}


uint32_t mtb_wwd_init(mtb_wwd_t* wwdObj, mtb_wwd_nlu_config_t *configObj)
{
    int ErrorHdl = 0;
    ifx_stc_pre_post_process_info_t pre_proc_hpf_info;
    ifx_stc_pre_post_process_info_t sod_info;
    ifx_stc_pre_post_process_info_t feature_info;
    ifx_stc_pre_post_process_info_t dfww_info;
#ifdef MIPS_REDUCE
    ifx_stc_pre_post_process_info_t dfcmd_info;
#endif
    int32_t scrtach_sz, am_predict_sz, persistent_mem_size = 0;
    (void)persistent_mem_size;

    // Validate parameter
    if((NULL == wwdObj) || (NULL == configObj))
    {
        return CY_WWD_RSLT_INVALID_PARAM;
    }

    // Setup callback
    wwdObj->callback.cb_for_event = configObj->ww_conf->callback.cb_for_event;
    wwdObj->callback.cb_function = configObj->ww_conf->callback.cb_function;

    // Setup data buffers
    wwd_nlu_buff = configObj->wwd_nlu_buff_data;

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

#ifdef MIPS_REDUCE
    ErrorHdl = ifx_pre_post_process_parse(test_dfcmd_prms, &dfcmd_info);
        if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
#endif

    /* Step 2: Allocate memory (AMPREDICT persistent memory allocated in previous step) */
    pre_proc_hpf_info.memory.persistent_mem_pt = (char*)malloc(pre_proc_hpf_info.memory.persistent_mem);
    sod_info.memory.persistent_mem_pt = (char*)malloc(sod_info.memory.persistent_mem);
    feature_info.memory.persistent_mem_pt = (char*)malloc(feature_info.memory.persistent_mem);
    dfww_info.memory.persistent_mem_pt = (char*)malloc(dfww_info.memory.persistent_mem);

#ifdef MIPS_REDUCE
    dfcmd_info.memory.persistent_mem_pt = (char*)malloc(dfcmd_info.memory.persistent_mem);
    if (dfcmd_info.memory.persistent_mem_pt == NULL)
    {
        return IFX_SP_ENH_ERROR(IFX_POST_PROCESS_IP_COMPONENT_DFCMD, IFX_SP_ENH_ERR_PERSISTEMT_MEM);
    }
#endif

    persistent_mem_size += feature_info.memory.persistent_mem + dfww_info.memory.persistent_mem /*+ dfcmd_info.memory.persistent_mem*/ +
                              pre_proc_hpf_info.memory.persistent_mem + sod_info.memory.persistent_mem;

    /* Get maximum scratch memory size */
    scrtach_sz = MAX(pre_proc_hpf_info.memory.scratch_mem, scrtach_sz);
    scrtach_sz = MAX(sod_info.memory.scratch_mem, scrtach_sz);
    scrtach_sz = MAX(feature_info.memory.scratch_mem, scrtach_sz);
    scrtach_sz = MAX(dfww_info.memory.scratch_mem, scrtach_sz);

    /* Allocate total scratch memory & shared with all components */
    feature_info.memory.scratch_mem_pt = (char*)malloc(scrtach_sz);

    wwd_nlu_buff->ifx_scratch.scratch_pad = feature_info.memory.scratch_mem_pt;
    wwd_nlu_buff->ifx_scratch.scratch_size = scrtach_sz;
    wwd_nlu_buff->ifx_scratch.scratch_cnt = 0;
    dfww_info.memory.scratch_mem_pt = feature_info.memory.scratch_mem_pt;
    pre_proc_hpf_info.memory.scratch_mem_pt = feature_info.memory.scratch_mem_pt;
    sod_info.memory.scratch_mem_pt = feature_info.memory.scratch_mem_pt;
    if (feature_info.memory.scratch_mem_pt == NULL)
    {
        return IFX_SP_ENH_ERROR(IFX_PRE_PROCESS_IP_COMPONENT_DENOISE, IFX_SP_ENH_ERR_SCRATCH_MEM_NULL);
    }

    /* Step 3: Initialize containers/objects */
    ErrorHdl = ifx_pre_post_process_init(pre_proc_hpf_prms, &(wwdObj->pre_proc_hpf_obj), &pre_proc_hpf_info);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    ErrorHdl = ifx_pre_post_process_init(sod_prms, &(wwdObj->sod_obj), &sod_info);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    ErrorHdl = ifx_pre_post_process_init(denoise_prms, &(wwdObj->feature_obj), &feature_info);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    ErrorHdl = itsi_dfwwd_init(configObj->ww_model_ptr, &(wwdObj->dfww_obj), &(dfww_info.memory), dfww_prms[DFWW_PARM_INDEX]);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;

    ErrorHdl = ifx_reset_itsi_wwd(wwdObj);

    wwd_nlu_buff->dfww_obj = wwdObj->dfww_obj;
    wwd_nlu_buff->sod_obj = wwdObj->sod_obj;
    wwd_nlu_buff->pre_proc_hpf_obj = wwdObj->pre_proc_hpf_obj;
    wwd_nlu_buff->feature_obj = wwdObj->feature_obj;

    return CY_WWD_RSLT_SUCCESS;
}

uint32_t mtb_wwd_deinit(mtb_wwd_t* wwdObj)
{
    int ErrorHdl = 0;

    // free WWD and NLU persistent memory
#ifdef ENABLE_IFX_PRE_PROCESS_HPF
    free(wwdObj->pre_proc_hpf_obj);
    wwdObj->pre_proc_hpf_obj = NULL;
#endif
    free(wwdObj->sod_obj);
    wwdObj->sod_obj = NULL;
    ErrorHdl = itsi_feature_deinit(wwdObj->feature_obj);
    if (ErrorHdl != IFX_SP_ENH_SUCCESS) return ErrorHdl;
    free(wwdObj->feature_obj);
    wwdObj->feature_obj = NULL;
    free(wwdObj->dfww_obj);
    wwdObj->dfww_obj = NULL;
    free(mtb_ml_model_obj);
    mtb_ml_model_obj = NULL;

    /* free scratch memory */
    ifx_mem_reset(&wwd_nlu_buff->ifx_scratch);
    free(wwd_nlu_buff->ifx_scratch.scratch_pad);
    wwd_nlu_buff->ifx_scratch.scratch_pad = NULL;
    return CY_WWD_RSLT_SUCCESS;
}

uint32_t mtb_wwd_process(mtb_wwd_t* wwdObj, int16_t * mic_frame, mtb_wwd_state_t * ww_state)
{
    uint32_t ret;

    /* Check for the license expiration of the audio library */
    if(cy_afe_lib_is_license_expired())
    {
        return CY_WWD_RSLT_LICENSE_ERROR;
    }

    // run SOD
    bool is_sod_detected;
#if defined(DETAILED_PROFILE) && !defined(_MSC_VER)
    cy_profiler_start();
#endif
    ret = ifx_sod_process((int16_t*)mic_frame, wwdObj->sod_obj, &is_sod_detected);
    if (ret != IFX_SP_ENH_SUCCESS) return ret;
#if defined(DETAILED_PROFILE) && !defined(_MSC_VER)
    cy_profiler_stop();
    cycle0 += cy_profiler_get_cycles();
    sod_fm++;
#endif
#ifdef WWD_NLU_DEBUG
    frame_cnt++;
#endif

    if (is_sod_detected)
    {
        if (wwdObj->WWDresult == -2)
        {
            wwdObj->sodtrigcnt = 0;
        }
        wwdObj->WWDresult = 0;
        *ww_state = wwdObj->WWDresult;
        ret = ifx_reset_dfww(wwdObj->dfww_obj);
        if (ret != IFX_SP_ENH_SUCCESS) return ret;

        if((NULL != wwdObj->callback.cb_function) && ((CY_EVENT_SOD == wwdObj->callback.cb_for_event) || (CY_EVENT_SOD_WWD == wwdObj->callback.cb_for_event)))
        {
            if(NULL != wwdObj->callback.cb_function)
            {
                wwdObj->callback.cb_function(CY_EVENT_SOD);
            }
#if defined(ENABLE_TRACE)
            printf("wwd callback executed on SOD\r\n");
#endif
        }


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
    ifx_time_pre_process(mic_frame, NULL, wwdObj->pre_proc_hpf_obj, IFX_PRE_PROCESS_IP_COMPONENT_HPF, mic_frame, NULL);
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
    ret = itsi_feature_process_frame(wwd_nlu_buff->xIn, wwdObj->feature_obj, wwd_nlu_buff->features);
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

    wwdObj->feature_buf_cnt++;
    if (wwdObj->feature_buf_cnt == FRAMES_HOP)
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

        wwdObj->feature_buf_cnt = 0;
#if defined(DETAILED_PROFILE) && !defined(_MSC_VER)
        cy_profiler_stop();
        featurefm++;
        cycle3 += cy_profiler_get_cycles();
#endif
    }

    // post-inference processing
    if ((wwdObj->WWDresult == 0) && (wwdObj->sodtrigcnt == 0))
    {// this has to be called every FRAMES_HOP !!
#if defined(DETAILED_PROFILE) && !defined(_MSC_VER)
        cy_profiler_start();
#endif

        ret = ifx_wwd(wwdObj->dfww_obj, &wwd_nlu_buff->output_scores[(N_PHONEMES + 1) * (AM_LOOKBACK - 1)], &(wwdObj->WWDresult));
        if (ret != IFX_SP_ENH_SUCCESS) return ret;

        *ww_state = wwdObj->WWDresult;
        if (wwdObj->WWDresult == 1)
        {
            wwdObj->WWDresult = -2;
            ret = ifx_reset_dfww(wwdObj->dfww_obj);
            if (ret != IFX_SP_ENH_SUCCESS) return ret;
            wwd_nlu_buff->WWD_DetectEvent = true;

            // Check callback is configured for wake-word detection
            if((NULL != wwdObj->callback.cb_function) && ((CY_EVENT_WWD == wwdObj->callback.cb_for_event) || (CY_EVENT_SOD_WWD == wwdObj->callback.cb_for_event)))
            {
                if(NULL != wwdObj->callback.cb_function)
                {
                    wwdObj->callback.cb_function(CY_EVENT_WWD);
                }
    #if defined(ENABLE_TRACE)
                printf("wwd callback executed on SOD\r\n");
    #endif
            }

        }
        else if (wwdObj->WWDresult == -1)
        {
            wwdObj->WWDresult = -2;
            ret = ifx_reset_dfww(wwdObj->dfww_obj);
            if (ret != IFX_SP_ENH_SUCCESS) return ret;
        }
#if defined(DETAILED_PROFILE) && !defined(_MSC_VER)
        cy_profiler_stop();
        cycle4 += cy_profiler_get_cycles();
        wwdfm++;
#endif
    }

    wwdObj->sodtrigcnt++;
    if (wwdObj->sodtrigcnt == FRAMES_HOP)
    {/* this trigger DFWW/DFCMD to be called every FRAMES_HOP !! */
        wwdObj->sodtrigcnt = 0;

        /* Set shared timeout timer */
        wwd_nlu_buff->nlu_timeout_counter = -1;
    }

    return CY_WWD_RSLT_SUCCESS;
}
