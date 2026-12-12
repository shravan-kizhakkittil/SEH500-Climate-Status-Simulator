# Generative AI Code Generation Declaration

## Project: Educational Climate Status Simulator

**Course:** SEH500 – Microprocessors  
**Platform:** NXP FRDM-K64F / ARM Cortex-M4  
**Programming Languages:** C and GNU Thumb Assembly

### 1. AI Tools Used

ChatGPT (OpenAI) was used to generate the source-code implementations for this project. Google Gemini was also used for assistance with the background paragraph in the project report.

### 2. AI-Generated Source Code

The complete source-code implementations of the following two files were generated using ChatGPT:

**File 1: `source/Climate_Status_Simulator.c`**

The C source code was AI-generated, including:

- Header inclusions and program structure.
- Global variables and climate status definitions.
- Climate status management and validation.
- RGB LED initialization and control.
- Serial command input and processing through UART.
- Command buffer management and error handling.
- Non-blocking LED blinking functionality.
- SW2 GPIO interrupt handler.
- SysTick initialization and interrupt handler.
- Main program initialization and execution loop.
- Integration and calls to GNU Assembly functions.

**File 2: `source/ClimateLogic.S`**

The GNU Thumb Assembly source code was AI-generated, including all seven functional routines:

1. `ASM_GetNextStatus` – Calculates the next climate status.
2. `ASM_GetBlinkInterval` – Determines the LED blinking interval.
3. `ASM_IsValidStatus` – Validates climate status values.
4. `ASM_GetLedMask` – Calculates the RGB LED output mask.
5. `ASM_ShouldToggleBlink` – Determines whether the blinking interval has elapsed.
6. `ASM_UpdateChangeCount` – Updates the status-change counter.
7. `ASM_ParseCommand` – Identifies commands received through the serial terminal.

**AI-generated code was used throughout both source files. The project team does not claim independent authorship of the generated C or Assembly implementations.**

### 3. Student Contributions

The project team worked on the overall project development and implementation, including:

- Working with and configuring the NXP FRDM-K64F development board.
- Integrating the generated C and Assembly source files into the MCUXpresso project.
- Building and executing the application on the development board.
- Testing RGB LED indications for NORMAL, WARNING and CRITICAL states.
- Testing SW2 button functionality and interrupt-driven status changes.
- Testing UART serial communication and available commands.
- Observing and verifying system behaviour against the project requirements.

### 4. Acknowledgement and Responsibility

The project team openly acknowledges that ChatGPT generated the C and GNU Thumb Assembly source-code implementations.

The team takes responsibility for the integration, execution, testing, verification and presentation of the submitted project. This declaration is provided to transparently identify the use and extent of generative AI in the development process.
