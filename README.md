# DEEPCRAFT voice assistant library

The DEEPCRAFT voice assistant is a Edge AI software product used to create and deploy voice assistants (Wake Word Detection + Natural Language Understanding) into an embedded environment. it works in combination with the DEEPCRAFT Voice Assistant cloud tool, which is used to define the wake word and commands to be detected.

## Features and functionality

The voice-assistant middleware is split in two libraries:

- **Wake-word detection (WWD) library**: performs the wake-word detection

- **Natural language understanding (NLU) library**: performs the intents/commands detection
  
## Quick start

- Define COMPONENTS in the application's Makefile as follows:
     ```
       COMPONENTS+=ML_TFLM ML_INT8x8 MW_MDL_VA MW_MDL_DSNS MW_MDL_DSES MW_DSNS_MODEL
     ```
- Add the following macros in the code example's Makefile to use the voice assistant as a standalone library.
    ```
    DEFINES+=ENABLE_IFX_SOD ENABLE_IFX_PRE_PROCESS_HPF ENABLE_IFX_VA_WWD ENABLE_IFX_VA_CMD
    ```
- If you are using the publicly available GitHub audio-voice-core library, you need to add the following component:
  ```
    COMPONENTS+=AVC_DEMO 
  ```
  This version has a time limit (30 minutes) when running the library.
- If you have access the full version of the audio-voice-core library, add the following component:
  ```
    COMPONENTS+=AVC_FULL
  ```


## Supported platforms

This library and its features are supported on the following Infineon MCUs:
* PSoC&trade; Edge E84 MCU

## Supported toolchains
* Arm&reg; Embedded Compiler 6.22
* LLVM Embedded Toolchain for Arm&reg; v19.1.5

## Header files

Applications using the voice assistant library must include:
- *mtb_wwd_nlu_common.h* (always)
- *mtb_wwd.h* (when WWD is required)
- *mtb_nlu.h* (when NLU is required)

#### **Dependencies**

Voice-assistant library depends on the following libraries.

- *audio-voice-core:*
	  `mtb://audio-voice-core#latest-v1.X#$$ASSET_REPO$$/audio-voice-core/latest-v2.X`
- *speech-onset-detection:* 
    `mtb://speech-onset-detection#latest-v1.X#$$ASSET_REPO$$/speech-onset-detection/latest-v1.X`
- *ml-middleware:*
    `mtb://ml-middleware#latest-v3.X#$$ASSET_REPO$$/ml-middleware/latest-v3.X`

## Additional information

- [ModusToolbox&trade; software environment, quick start guide, documentation, and videos](https://www.infineon.com/cms/en/design-support/tools/sdk/modustoolbox-software/)
- [DEEPCRAFT™ Voice Assistant cloud tool](https://deepcraft.infineon.com/solutions/voice-assistant )
- [PSoC™ Edge E84 Microcontrollers](https://www.infineon.com/products/microcontroller/32-bit-psoc-arm-cortex/32-bit-psoc-edge-arm/psoc-edge-e84)

