/******************************************************************************
* File Name:   main.c
*
* Description: This is the source code for the TCPWM Asymmetric PWM Generation
*              Example for ModusToolbox.
*
* Related Document: See README.md
*
*
*******************************************************************************
 * (c) 2026, Infineon Technologies AG, or an affiliate of Infineon
 * Technologies AG. All rights reserved.
 * This software, associated documentation and materials ("Software") is
 * owned by Infineon Technologies AG or one of its affiliates ("Infineon")
 * and is protected by and subject to worldwide patent protection, worldwide
 * copyright laws, and international treaty provisions. Therefore, you may use
 * this Software only as provided in the license agreement accompanying the
 * software package from which you obtained this Software. If no license
 * agreement applies, then any use, reproduction, modification, translation, or
 * compilation of this Software is prohibited without the express written
 * permission of Infineon.
 *
 * Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
 * IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
 * THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
 * SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
 * Infineon reserves the right to make changes to the Software without notice.
 * You are responsible for properly designing, programming, and testing the
 * functionality and safety of your intended application of the Software, as
 * well as complying with any legal requirements related to its use. Infineon
 * does not guarantee that the Software will be free from intrusion, data theft
 * or loss, or other breaches ("Security Breaches"), and Infineon shall have
 * no liability arising out of any Security Breaches. Unless otherwise
 * explicitly approved by Infineon, the Software may not be used in any
 * application where a failure of the Product or any consequences of the use
 * thereof can reasonably be expected to result in personal injury.
*******************************************************************************/
/*********************************************************************************************************************/
/*-----------------------------------------------------Includes------------------------------------------------------*/
/*********************************************************************************************************************/
#include "cy_pdl.h"
#include "cybsp.h"
#include "cy_retarget_io.h"
#include "mtb_hal.h"

/*********************************************************************************************************************/
/*------------------------------------------------------Macros-------------------------------------------------------*/
/*********************************************************************************************************************/
#define COMPARE_VALUE_DELTA     (1000)
#define DELAY_BETWEEN_READ_MS   (100)

#if defined (CY_IP_M7CPUSS)
#if defined (CY_DEVICE_TVIIC2D6M) || defined (CY_DEVICE_TVIIC2D4M)
#define TCPWM_TR_BASE           TCPWM_TR_ONE_CNT_NR
#define TCPWM_TR_LINE           TRIG_OUT_MUX_4_TCPWM0_ALL_CNT_TR_IN0
#else
#define TCPWM_TR_BASE           TCPWM1_TR_ONE_CNT_NR
#define TCPWM_TR_LINE           TRIG_OUT_MUX_4_TCPWM0_ALL_CNT_TR_IN0
#endif
#else
#define TCPWM_TR_BASE           TCPWM_TR_ONE_CNT_NR
#define TCPWM_TR_LINE           TRIG_OUT_MUX_4_TCPWM_ALL_CNT_TR_IN0
#endif

/*********************************************************************************************************************/
/*-------------------------------------------------Global variables--------------------------------------------------*/
/*********************************************************************************************************************/
uint32_t        g_period;               /* Variable to store period value of TCPWM block */
int32_t         g_compare0Value;        /* Variable to store the CC0 value of TCPWM block */
int32_t         g_compare1Value;        /* Variable to store the CC1 value of TCPWM block */

/* For the Retarget -IO (Debug UART) usage */
static cy_stc_scb_uart_context_t    UART_context;          /** UART context */
static mtb_hal_uart_t               UART_hal_obj;          /** Debug UART HAL object */

/*********************************************************************************************************************/
/*------------------------------------------------Function Prototypes------------------------------------------------*/
/*********************************************************************************************************************/

/*********************************************************************************************************************/
/*---------------------------------------------Function Implementations----------------------------------------------*/
/*********************************************************************************************************************/

/**********************************************************************************************************************
 * Function Name: print_Instructions
 * Summary:
 *  Prints set of instructions.
 * Parameters:
 *  none
 * Return:
 *  none
 **********************************************************************************************************************
 */
void print_Instructions(void)
{
    printf("====================================================\r\n"
           "Instructions:\r\n"
           "====================================================\r\n"
           "Press 's' : To increase the duty cycle\r\n"
           "Press 'w' : To decrease the duty cycle\r\n"
           "Press 'a' : To shift waveform towards left\r\n"
           "Press 'd' : To shift waveform towards right\r\n"
           "====================================================\r\n");
}

/**********************************************************************************************************************
 * Function Name: process_Key_Press
 * Summary:
 *  Function to process the key pressed. Depending on the command passed as parameter, new compare values are calculated.
 *  The values are written to the respective buffer registers and a compare swap is issued.
 * Parameters:
 *  keyPressed - command read through terminal
 * Return:
 *  none
 **********************************************************************************************************************
 */
void process_Key_Press(char keyPressed)
{
    printf("Pressed key: %c\r\n", keyPressed);

    switch(keyPressed)
    {
        /* Increase duty cycle */
        case 's':
            g_compare0Value += COMPARE_VALUE_DELTA;
            g_compare1Value += COMPARE_VALUE_DELTA;
            if( g_compare0Value > g_period )
                g_compare0Value = g_period;
            if( g_compare1Value > g_period )
                g_compare1Value = g_period;
            break;
        /* Decrease duty cycle */
        case 'w':
            g_compare0Value -= COMPARE_VALUE_DELTA;
            g_compare1Value -= COMPARE_VALUE_DELTA;
            if( g_compare0Value < 0 )
                g_compare0Value = 0;
            if( g_compare1Value < 0 )
                g_compare1Value = 0;
            break;
        /* Shift waveform to left */
        case 'a':
            g_compare0Value -= COMPARE_VALUE_DELTA;
            g_compare1Value += COMPARE_VALUE_DELTA;
            if( g_compare0Value < 0 )
                g_compare0Value = 0;
            if( g_compare1Value > g_period )
                g_compare1Value = g_period;
            break;
        /* Shift waveform to right */
        case 'd':
            g_compare0Value += COMPARE_VALUE_DELTA;
            g_compare1Value -= COMPARE_VALUE_DELTA;
            if( g_compare0Value > g_period )
                g_compare0Value = g_period;
            if( g_compare1Value < 0 )
                g_compare1Value = 0;
            break;
        default:
            printf("Wrong key pressed !! See below instructions:\r\n");
            print_Instructions();
            return;
    }

    printf("Period: %lu\tCompare0: %ld\tCompare1: %ld\r\n",
          (unsigned long)g_period, (long)g_compare0Value,
          (long)g_compare1Value);

    /* Set new values for CC0/1 compare buffers */
    Cy_TCPWM_PWM_SetCompare0BufVal(PWM_VARIABLE_HW,
                                   PWM_VARIABLE_NUM,
                                   g_compare0Value);
    Cy_TCPWM_PWM_SetCompare1BufVal(PWM_VARIABLE_HW,
                                   PWM_VARIABLE_NUM,
                                   g_compare1Value);

    /* Trigger compare swap with its buffer values */
    Cy_TCPWM_TriggerCaptureOrSwap_Single(PWM_VARIABLE_HW,
                                         PWM_VARIABLE_NUM);
}

/**********************************************************************************************************************
 * Function Name: main
 * Summary:
 *  This is the main function.
 * Parameters:
 *  none
 * Return:
 *  int
 **********************************************************************************************************************
 */
int main(void)
{
    cy_rslt_t result;
    char uart_read_value; /* Variable to store the read command through UART */

    /* Initialize the device and board peripherals */
    result = cybsp_init() ;
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Enable global interrupts */
    __enable_irq();

    /* Debug UART init */
    result = (cy_rslt_t)Cy_SCB_UART_Init(UART_HW, &UART_config, &UART_context);

    /* UART init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    Cy_SCB_UART_Enable(UART_HW);

    /* Setup the HAL UART */
    result = mtb_hal_uart_setup(&UART_hal_obj, &UART_hal_config, &UART_context, NULL);

    /* HAL UART init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    result = cy_retarget_io_init(&UART_hal_obj);

    /* HAL retarget_io init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Change the TCPWM configuration to use group trigger #0 as its starting trigger.
     * To use a group trigger, 'startInput' requires value calculated with this formula:
     * 2 (for fixed value 0/1) + TCPWM_TR_BASE + groupTriggerNo
     */
    PWM_VARIABLE_config.startInputMode = CY_TCPWM_INPUT_RISINGEDGE;
    PWM_VARIABLE_config.startInput = 2 + TCPWM_TR_BASE;
    PWM_FIXED_config.startInputMode = CY_TCPWM_INPUT_RISINGEDGE;
    PWM_FIXED_config.startInput = 2 + TCPWM_TR_BASE;

    /* Initialize the TCPWM block */
    Cy_TCPWM_PWM_Init(PWM_VARIABLE_HW, PWM_VARIABLE_NUM,
                      &PWM_VARIABLE_config);
    Cy_TCPWM_PWM_Init(PWM_FIXED_HW, PWM_FIXED_NUM,
                      &PWM_FIXED_config);

    /* Enable the TCPWM block */
    Cy_TCPWM_PWM_Enable(PWM_VARIABLE_HW, PWM_VARIABLE_NUM);
    Cy_TCPWM_PWM_Enable(PWM_FIXED_HW, PWM_FIXED_NUM);

    /* Fetch the initial values of period, CC0 and CC1 registers configured
     * through the design file
     */
    g_period = Cy_TCPWM_PWM_GetPeriod0(PWM_VARIABLE_HW, PWM_VARIABLE_NUM);
    g_compare1Value = Cy_TCPWM_PWM_GetCompare1Val(PWM_VARIABLE_HW,
                                                 PWM_VARIABLE_NUM);
    g_compare0Value = Cy_TCPWM_PWM_GetCompare0Val(PWM_VARIABLE_HW,
                                                 PWM_VARIABLE_NUM);

    /* Start the TCPWM block simultaneously */
    Cy_TrigMux_SwTrigger(TCPWM_TR_LINE, CY_TRIGGER_TWO_CYCLES);

    /* \x1b[2J\x1b[;H - ANSI ESC sequence for clear screen */
    printf("\x1b[2J\x1b[;H");

    printf("***********************************************************\r\n"
           "PDL: TCPWM in PWM Mode with Dual Compare/Capture\r\n"
           "***********************************************************\r\n\n");

    print_Instructions();

    for (;;)
    {
        /* Begin asynchronous RX read */
        uart_read_value = Cy_SCB_UART_Get(UART_HW);
        if (uart_read_value != 0xff)
        {
            /* Process the command and modify the compare values to change the
             * duty cycle and phase.
             */
            process_Key_Press(uart_read_value);
        }

        /* Delay between next read */
        Cy_SysLib_Delay(DELAY_BETWEEN_READ_MS);
    }
}

/* [] END OF FILE */