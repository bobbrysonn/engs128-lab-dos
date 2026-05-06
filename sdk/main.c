/************************************************************************/
/*																		*/
/*	main.c	--	Zybo Audio Codec Passthrough			 				*/
/*																		*/
/************************************************************************/
/*	Author: Kendall Farnham												*/
/*  ENGS 128 - Lab 2 SDK								*/
/************************************************************************/
/*  Modified from Digilent audio DMA demo (demo.c)								*/
/*  Original Author: Sam Lowe	(9/6/2016)								*/
/*	Copyright 2015, Digilent Inc.										*/
/************************************************************************/

#include <stdio.h>
#include "xil_printf.h"
#include "intc.h"
#include "iic.h"
#include "audio.h"

// BSP/platform include files
#include "xparameters.h"
#include "xil_exception.h"
#include "xdebug.h"
#include "xiic.h"
#include "xtime_l.h"
#include "xscugic.h"
#include "sleep.h"
#include "xil_cache.h"


// Device instances
static XIic sIic;
static XScuGic sIntc;

 // Interrupt vector table
 const ivt_t ivt[] = {
 	//IIC
 	{XPAR_FABRIC_AXI_IIC_0_IIC2INTC_IRPT_INTR, (Xil_ExceptionHandler)XIic_InterruptHandler, &sIic}
 };



int main()
{
	int Status;

	//Initialize the interrupt controller
	xil_printf("Init interrupt controller...\r\n");
	Status = fnInitInterruptController(&sIntc);
	if(Status != XST_SUCCESS) {
		xil_printf("Error initializing interrupts");
		return XST_FAILURE;
	}


	// Initialize IIC controller
	xil_printf("Init IIC...\r\n");
	Status = fnInitIic(&sIic);
	if(Status != XST_SUCCESS) {
		xil_printf("Error initializing I2C controller");
		return XST_FAILURE;
	}


	// Initialize Audio Codec I2S
	xil_printf("Init Audio...\r\n");
	Status = fnInitAudio();
	if(Status != XST_SUCCESS) {
		xil_printf("Audio initializing ERROR");
		return XST_FAILURE;
	}

	{
		XTime  tStart, tEnd;

		XTime_GetTime(&tStart);
		do {
			XTime_GetTime(&tEnd);
		}
		while((tEnd-tStart)/(COUNTS_PER_SECOND/10) < 20);
	}

	//Initialize Audio I2S
	Status = fnInitAudio();
	xil_printf("Init Audio again...\r\n");
	if(Status != XST_SUCCESS) {
		xil_printf("Audio initializing ERROR");
		return XST_FAILURE;
	}

	fnSetLineInput();

	// Enable all interrupts in our interrupt vector table
	// Make sure all driver instances using interrupts are initialized first
	xil_printf("Enabling interrupts...\r\n");
	fnEnableInterrupts(&sIntc, &ivt[0], sizeof(ivt)/sizeof(ivt[0]));

    xil_printf("Audio codec initialized.\r\n");
    xil_printf("Successfully ran configuration sequence.\r\n");

    while(1){
    	//wait forever
    }

    return 0;
}
