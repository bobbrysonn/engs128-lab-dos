/************************************************************************/
/*																		*/
/*	main.c	--	Zybo Audio Recorder			 				*/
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
#include "dma.h"
#include "intc.h"
#include "userio.h"
#include "iic.h"
#include "audio.h"
#include "dma.h"
#include "demo.h"

// BSP/platform include files
#include "xparameters.h"
#include "xil_exception.h"
#include "xdebug.h"
#include "xiic.h"
#include "xtime_l.h"
#include "xscugic.h"
#include "sleep.h"
#include "xil_cache.h"
#include "xaxidma.h"

// Number of samples to record/playback
#define NR_AUDIO_SAMPLES		(5*96000) // 5 seconds at 48 kHz
volatile sDemo_t Demo;

// Device instances
static XIic sIic;
static XScuGic sIntc;
static XAxiDma sAxiDma;
static XGpio sUserIO;

 // Interrupt vector table
 const ivt_t ivt[] = {
	//IIC
	{XPAR_FABRIC_AXI_IIC_0_IIC2INTC_IRPT_INTR, (Xil_ExceptionHandler)XIic_InterruptHandler, &sIic},
	//DMA Stream to MemoryMap Interrupt handler
	{XPAR_FABRIC_AXI_DMA_0_S2MM_INTROUT_INTR, (Xil_ExceptionHandler)fnS2MMInterruptHandler, &sAxiDma},
	//DMA MemoryMap to Stream Interrupt handler
	{XPAR_FABRIC_AXI_DMA_0_MM2S_INTROUT_INTR, (Xil_ExceptionHandler)fnMM2SInterruptHandler, &sAxiDma},
	//User I/O (buttons, switches, LEDs)
	{XPAR_FABRIC_AXI_GPIO_0_IP2INTC_IRPT_INTR, (Xil_ExceptionHandler)fnUserIOIsr, &sUserIO}
};



int main()
{
	int Status;

	//Initialize the interrupt controller
	Status = fnInitInterruptController(&sIntc);
	if(Status != XST_SUCCESS) {
		xil_printf("Error initializing interrupts");
		return XST_FAILURE;
	}

    // Initialize User I/O driver
    Status = fnInitUserIO(&sUserIO);
    if(Status != XST_SUCCESS) {
    	xil_printf("User I/O ERROR");
    	return XST_FAILURE;
    }


	//Initialize DMA
	Status = fnConfigDma(&sAxiDma);
	if(Status != XST_SUCCESS) {
		xil_printf("DMA configuration ERROR");
		return XST_FAILURE;
	}


	// Initialize IIC controller
	Status = fnInitIic(&sIic);
	if(Status != XST_SUCCESS) {
		xil_printf("Error initializing I2C controller");
		return XST_FAILURE;
	}


	// Initialize Audio Codec I2S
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
	if(Status != XST_SUCCESS) {
		xil_printf("Audio initializing ERROR");
		return XST_FAILURE;
	}

	fnSetLineInput();
	//fnSetHpOutput();	// NOTE: do not set HP output for audio passthrough

	// Enable all interrupts in our interrupt vector table
	// Make sure all driver instances using interrupts are initialized first
	fnEnableInterrupts(&sIntc, &ivt[0], sizeof(ivt)/sizeof(ivt[0]));


    print("Audio codec initialized.\n\r");
    print("Successfully ran configuration sequence.");

    while(1){
    	// Checking the DMA S2MM event flag
    		if (Demo.fDmaS2MMEvent)
    		{
    			xil_printf("\r\nRecording Done...");


    			Xil_DCacheInvalidateRange((u32) MEM_BASE_ADDR, 5*NR_AUDIO_SAMPLES);
    			// Reset S2MM event and record flag
    			Demo.fDmaS2MMEvent = 0;
    			Demo.fAudioRecord = 0;
    		}

    		// Checking the DMA MM2S event flag
    		if (Demo.fDmaMM2SEvent)
    		{
    			xil_printf("\r\nPlayback Done...");

    			//Flush cache
    			Xil_DCacheFlushRange((u32) MEM_BASE_ADDR, 5*NR_AUDIO_SAMPLES);
    			//Reset MM2S event and playback flag
    			Demo.fDmaMM2SEvent = 0;
    			Demo.fAudioPlayback = 0;
    		}

    		// Checking the DMA Error event flag
    		if (Demo.fDmaError)
    		{
    			xil_printf("\r\nDma Error...");
    			xil_printf("\r\nDma Reset...");


    			Demo.fDmaError = 0;
    			Demo.fAudioPlayback = 0;
    			Demo.fAudioRecord = 0;
    		}

    		// Checking the btn change event
    		if(Demo.fUserIOEvent) {

    			switch(Demo.chBtn) {
					// Button BTN3
					case '3':
						xil_printf("\r\nStart Recording from Line Input...\r\n");
						fnSetLineInput();
						fnAudioRecord(sAxiDma,NR_AUDIO_SAMPLES);
						Demo.fAudioRecord = 1;
						break;

    				// Button BTN2
    				case '2':
						xil_printf("\r\nStart Playback...\r\n");
						fnSetHpOutput();
						fnAudioPlay(sAxiDma,NR_AUDIO_SAMPLES);
						Demo.fAudioPlayback = 1;
						break;

					// Button BTN1
    				//case '1':
						//xil_printf("\r\nStart Recording from Mic Input...\r\n");
						//fnSetMicInput();
						//fnAudioRecord(sAxiDma,NR_AUDIO_SAMPLES);
						//Demo.fAudioRecord = 1;
						//break;
    				default:
    					break;
    			}

    			// Reset the user I/O flag
    			Demo.chBtn = 0;
    			Demo.fUserIOEvent = 0;


    		}

        }

    	xil_printf("\r\n--- Exiting main() --- \r\n");


    	return XST_SUCCESS;

}
