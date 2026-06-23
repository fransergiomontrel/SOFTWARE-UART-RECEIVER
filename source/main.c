//###########################################################################
// released by Bennyziio / 2019.04.08
//###########################################################################

#include "../include/DSP28x_Project.h"     // Device Headerfile and Examples Include File

#define FLASH_program		0	// 1 = Flash Download, 0 = RAM Control

#define RX_SOFT 6

#define BAUD_TIME_SOFT_SERIAL 868

#define ONE_HALF_BIT_TIME 1708

//void tx_byte_soft(unsigned char * b);

void rx_byte_soft(void);

interrupt void timer2_isr(void);

interrupt void xint1_isr(void);

unsigned char b = 0x00;

unsigned char rec_parity_bit;

void main(void)
{
// Step 1. Initialize System Control:
// PLL, WatchDog, enable Peripheral Clocks
// This example function is found in the DSP2833x_SysCtrl.c file.
   InitSysCtrl();

// Step 2. Initialize GPIO:
// This example function is found in the DSP2833x_Gpio.c file and
// illustrates how to set the GPIO to it's default state.
// InitGpio();  // Skipped for this example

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

   //Enable TINT0 in the PIE: Group 1 interrupt 7
   PieCtrlRegs.PIEIER1.bit.INTx7 = 1;

   //Enable global Interrupts and higher priority real-time debug events:
   EINT;   // Enable Global interrupt INTM
   ERTM;   // Enable Global realtime interrupt DBGM

   PieCtrlRegs.PIECTRL.bit.ENPIE = 1;

   CpuTimer2Regs.PRD.all = ONE_HALF_BIT_TIME;
   CpuTimer2Regs.TCR.bit.TRB = 1;  //CPU Timer Timer reload
   CpuTimer2Regs.TCR.bit.FREE = 1; //CPU Timer Free Run
   CpuTimer2Regs.TCR.bit.TIE = 1;  //CPU Timer Interrupt Enable
   CpuTimer2Regs.TCR.bit.TIF = 1;  //CPU Timer Overflow Flag
   CpuTimer2Regs.TPR.all  = 0;     //CPU Timer Prescale Register
   CpuTimer2Regs.TPRH.all = 0;     //CPU Timer Prescale Register High
   CpuTimer2Regs.TCR.bit.TSS = 1;  //CPU Timer stop status bit
  
   EALLOW;
   PieVectTable.TINT2 = &timer2_isr;
   // Vetor da XINT1
   PieVectTable.XINT1 = &xint1_isr;

   GpioCtrlRegs.GPAMUX1.bit.GPIO6 = 0;
   GpioCtrlRegs.GPADIR.bit.GPIO6 = 0;
   GpioCtrlRegs.GPAPUD.bit.GPIO6 = 0;  // habilita pull-up interno
   GpioCtrlRegs.GPAQSEL1.bit.GPIO6 = 3;
   // Seleciona GPIO6 como fonte da XINT1
   GpioIntRegs.GPIOXINT1SEL.bit.GPIOSEL = RX_SOFT;

   GpioCtrlRegs.GPAMUX1.bit.GPIO5 = 0;
   GpioCtrlRegs.GPADIR.bit.GPIO5 = 1;
   GpioDataRegs.GPADAT.bit.GPIO5 = 0;
   EDIS;
   
   rx_byte_soft();
   
   while(1)
   {
       if (b == (unsigned char)0xA2)
       {
           //printf("b = 0x%02X\n", b);
           //GpioDataRegs.GPADAT.bit.GPIO5 = (b >> 1) & 0x01;
           GpioDataRegs.GPATOGGLE.bit.GPIO5 = 1;
           b = (unsigned char)0x00;
       }
   }

}

void rx_byte_soft(void)
{
    //CpuTimer2.InterruptCount = 0;
    //Configura borda de descida
    XIntruptRegs.XINT1CR.bit.POLARITY = 0;
    //Habilita XINT1
    XIntruptRegs.XINT1CR.bit.ENABLE = 1;
    //Habilita canal da XINT1 no PIE
    PieCtrlRegs.PIEIER1.bit.INTx4 = 1;    
}


interrupt void xint1_isr(void)
{
    //Tratamento da interrupção
    CpuTimer2Regs.TCR.bit.TSS = 0;
    //GpioDataRegs.GPADAT.bit.GPIO5 = 0;
    //GpioDataRegs.GPATOGGLE.bit.GPIO5 = 1;
    b = (unsigned char)0x00;
    CpuTimer2.InterruptCount = 0;
    // Desabilita XINT1
    XIntruptRegs.XINT1CR.bit.ENABLE = 0;
    // Desabilita XINT1 dentro do PIE Group 1 / INTx4
    PieCtrlRegs.PIEIER1.bit.INTx4 = 0;

    PieCtrlRegs.PIEACK.all = PIEACK_GROUP1;
}

interrupt void timer2_isr(void){
   
    if(CpuTimer2.InterruptCount == 0)
    {
        b |= (((unsigned char)GpioDataRegs.GPADAT.bit.GPIO6) << CpuTimer2.InterruptCount);
        CpuTimer2Regs.PRD.all = BAUD_TIME_SOFT_SERIAL;
    }
    else if((0 < CpuTimer2.InterruptCount) && (CpuTimer2.InterruptCount < 8))
    {
        b |= (((unsigned char)GpioDataRegs.GPADAT.bit.GPIO6) << CpuTimer2.InterruptCount);
    }
    else if(CpuTimer2.InterruptCount == 8)
    {
        rec_parity_bit = GpioDataRegs.GPADAT.bit.GPIO6;
        CpuTimer2Regs.TCR.bit.TSS = 1;
        //Configura borda de descida
        //XIntruptRegs.XINT1CR.bit.POLARITY = 0;
        //CpuTimer2.InterruptCount = 0;
        CpuTimer2Regs.PRD.all = ONE_HALF_BIT_TIME;
        //Habilita XINT1
        XIntruptRegs.XINT1CR.bit.ENABLE = 1;
        //Habilita canal da XINT1 no PIE
        PieCtrlRegs.PIEIER1.bit.INTx4 = 1;
    }
    
    ++CpuTimer2.InterruptCount;
    CpuTimer2Regs.TCR.bit.TIF = 1; // limpa flag
    CpuTimer2Regs.TCR.bit.TRB = 1;  //CPU Timer Timer reload
}
