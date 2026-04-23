# Voice assistant

## What's included?
Refer to [README.md](./README.md) for more details

## Change log

### v2.1.0

* Added WWD and NLU state reset methods
* Updated memory management for single-mode NLU and WWD
* Updated utility documentation

### v2.0.0

* **API Changes:** Updated return types from `cy_rslt_t` to `uint32_t` and modified input structures
* Simplified memory management with independent WWD/NLU object handling
* Replaced timer-based NLU timeout with counter implementation
* Fixed memory deallocation order in cleanup functions
* Improved error handling in initialization routines
* Improved ML model inference and quantization handling
* Updated utility documentation

### v1.0.0
* Voice assistant middleware release
