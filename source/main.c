//###########################################################################
// released by Bennyziio / 2019.04.08
//###########################################################################

#include "../include/DSP28x_Project.h"     // Device Headerfile and Examples Include File

#define FLASH_program		0	// 1 = Flash Download, 0 = RAM Control

#define TX_SOFT 5

#define BAUD_TIME_SOFT_SERIAL 826

void tx_byte_soft(unsigned char * b);
interrupt void timer2_isr(void);

void main(void)
{
// Step 1. Initialize System Control:
// PLL, WatchDog, enable Peripheral Clocks
// This example function is found in the DSP2833x_SysCtrl.c file.
   InitSysCtrl();

// Step 2. Initialize GPIO:
// This example function is found in the DSP2833x_Gpio.c file and
// illustrates how to set the GPIO to it's default state.
   InitGpio();  // Skipped for this example

	#if FLASH_program
	   MemCopy(&RamfuncsLoadStart, &RamfuncsLoadEnd, &RamfuncsRunStart);
	#endif

// Step 3. Clear all interrupts and initialize PIE vector table:
// Disable CPU interrupts
   DINT;

// Initialize the PIE control registers to their default state.
// The default state is all PIE interrupts disabled and flags
// are cleared.
// This function is found in the DSP2833x_PieCtrl.c file.
   InitPieCtrl();

// Disable CPU interrupts and clear all CPU interrupt flags:
   IER = 0x0000;
   IFR = 0x0000;

   InitPieVectTable();

   InitCpuTimers();   // For this example, only initialize the Cpu Timers

   //InitFlash();

// Enable CPU int1 which is connected to CPU-Timer 0, CPU int13
// which is connected to CPU-Timer 1, and CPU int 14, which is connected
// to CPU-Timer 2:
   IER |= M_INT1;
   IER |= M_INT13;
   IER |= M_INT14;

// Enable TINT0 in the PIE: Group 1 interrupt 7
   PieCtrlRegs.PIEIER1.bit.INTx7 = 1;

// Enable global Interrupts and higher priority real-time debug events:
   EINT;   // Enable Global interrupt INTM
   ERTM;   // Enable Global realtime interrupt DBGM

   CpuTimer2Regs.PRD.all = BAUD_TIME_SOFT_SERIAL;
   CpuTimer2Regs.TCR.bit.TRB = 1;  //CPU Timer Timer reload
   CpuTimer2Regs.TCR.bit.FREE = 1; //CPU Timer Free Run
   CpuTimer2Regs.TCR.bit.TIE = 1;  //CPU Timer Interrupt Enable
   CpuTimer2Regs.TCR.bit.TIF = 1;  //CPU Timer Overflow Flag
   CpuTimer2Regs.TPR.all  = 0;     //CPU Timer Prescale Register
   CpuTimer2Regs.TPRH.all = 0;     //CPU Timer Prescale Register High
   CpuTimer2Regs.TCR.bit.TSS = 1;  //CPU Timer stop status bit
  
   EALLOW;
   PieVectTable.TINT2 = &timer2_isr;
   GpioCtrlRegs.GPAMUX1.bit.GPIO5 = 0;
   GpioCtrlRegs.GPADIR.bit.GPIO5 = 1;
   EDIS;
   //GpioDataRegs.GPASET.bit.GPIO5 = 0;
   GpioDataRegs.GPADAT.bit.GPIO5 = 1;
   //GpioDataRegs.GPASET.bit.GPIO5 = 1;

   unsigned char b = (unsigned char)0xFF;

	tx_byte_soft(&b);
   //GpioDataRegs.GPADAT.bit.GPIO5 = 1;
   while(1);

}


unsigned char *ptr_global;
unsigned char parity_bit;

void tx_byte_soft(unsigned char * b)
{
    ptr_global = b;       // ponteiro para o byte
    unsigned char i;
    parity_bit = (*ptr_global >> 0) & 0x01;
    CpuTimer2.InterruptCount = 0;

    for(i = 1; i < 8; i++)
    {
        parity_bit ^= (*ptr_global >> i) & 0x01;
    }
    
   
    //Start bit
    //GpioDataRegs.GPACLEAR.bit.GPIO5 = 1;
    //GpioDataRegs.GPADAT.bit.GPIO5 = 0;
    CpuTimer2Regs.TCR.bit.TSS = 0;
    //CpuTimer2Regs.TCR.bit.TRB = 1;
    /*
    
    while (CpuTimer2Regs.TCR.bit.TIF == 0);

    for(i = 0; i < 8; i++)
    {
      
        CpuTimer2Regs.TCR.bit.TIF = 1; // limpa flag
        GpioDataRegs.GPADAT.bit.GPIO5 = (*ptr >> i) & 0x01; 
        CpuTimer2Regs.TCR.bit.TRB = 1;  //CPU Timer Timer reload
        //CpuTimer2Regs.TCR.bit.TSS = 0;
        while (CpuTimer2Regs.TCR.bit.TIF == 0);
       
    }

    //Parity bit
    CpuTimer2Regs.TCR.bit.TIF = 1; // limpa flag
    GpioDataRegs.GPADAT.bit.GPIO5 = parity_bit;
    CpuTimer2Regs.TCR.bit.TRB = 1;
    while(CpuTimer2Regs.TCR.bit.TIF == 0);

    //Stop bit
    //GpioDataRegs.GPASET.bit.GPIO5 = 1;
    CpuTimer2Regs.TCR.bit.TIF = 1; // limpa flag
    GpioDataRegs.GPADAT.bit.GPIO5 = (*ptr >> 0) | 0x01;
    CpuTimer2Regs.TCR.bit.TRB = 1;
    while(CpuTimer2Regs.TCR.bit.TIF == 0);
    CpuTimer2Regs.TCR.bit.TIF = 1; // limpa flag
    CpuTimer2Regs.TCR.bit.TSS = 1;
    */
}



interrupt void timer2_isr(void){
   
   if(CpuTimer2.InterruptCount == 0)
   {
       GpioDataRegs.GPADAT.bit.GPIO5 = (*ptr_global >> CpuTimer2.InterruptCount) & 0x00;
   }
   else if(CpuTimer2.InterruptCount < 9)
   {
       GpioDataRegs.GPADAT.bit.GPIO5 = (*ptr_global >> (CpuTimer2.InterruptCount - 1)) & 0x01;
   }
   else if(CpuTimer2.InterruptCount == 9)
   {
       GpioDataRegs.GPADAT.bit.GPIO5 = parity_bit;
   }
   else if(CpuTimer2.InterruptCount == 10)
   {
       GpioDataRegs.GPADAT.bit.GPIO5 = 1;
       CpuTimer2Regs.TCR.bit.TSS = 1;
   }
    ++CpuTimer2.InterruptCount;
    CpuTimer2Regs.TCR.bit.TIF = 1; // limpa flag
    CpuTimer2Regs.TCR.bit.TRB = 1;  //CPU Timer Timer reload
}