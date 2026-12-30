#include <LPC210X.H>
#include "strings.h"
#include "uart.h"

#define NULL  0

#define ON	  1
#define OFF   0

#define TRUE  1
#define FALSE 0

struct RecieverBuffer {
	char								cData[RECIEVER_SIZE];
	unsigned char				ucCharCtr;
	enum RecieverStatus	eStatus;
};

typedef struct TransmiterBuffer {
	char 									cData[TRANSMITER_SIZE];
	enum TransmiterStatus eStatus;
	unsigned char 				fLastCharacter;
	unsigned char 				ucCharCtr;
} TransmiterBuffer;

/************ UART ************/
// U0LCR Line Control Register
#define mDIVISOR_LATCH_ACCES_BIT                   0x00000080
#define m8BIT_UART_WORD_LENGTH                     0x00000003

// UxIER Interrupt Enable Register
#define mRX_DATA_AVALIABLE_INTERRUPT_ENABLE        0x00000001
#define mTHRE_INTERRUPT_ENABLE                     0x00000002

// UxIIR Pending Interrupt Identification Register
#define mINTERRUPT_PENDING_IDETIFICATION_BITFIELD  0x0000000F
#define mTHRE_INTERRUPT_PENDING                    0x00000002
#define mRX_DATA_AVALIABLE_INTERRUPT_PENDING       0x00000004

/************ Interrupts **********/
// VIC (Vector Interrupt Controller) channels
#define VIC_UART0_CHANNEL_NR  6
#define VIC_UART1_CHANNEL_NR  7

// VICVectCntlx Vector Control Registers
#define mIRQ_SLOT_ENABLE                           0x00000020

/*********Reciever Buffer************/
#define TERMINATOR		0x0D					//Enter

// ************************************************************************************************* 

////////////// Zmienne globalne ////////////


struct RecieverBuffer 	sRecieverBuffer;
struct TransmiterBuffer	sTransmiterBuffer;

// ************************************************************************************************* 

void Reciever_PutCharacterToBuffer(char cCharacter) {
	
	if(sRecieverBuffer.ucCharCtr < RECIEVER_SIZE) {
		if(cCharacter != TERMINATOR) {
			sRecieverBuffer.cData[sRecieverBuffer.ucCharCtr] = cCharacter;
			sRecieverBuffer.ucCharCtr++;
			sRecieverBuffer.eStatus = EMPTY;
		}
		else if(cCharacter == TERMINATOR) {
			sRecieverBuffer.cData[sRecieverBuffer.ucCharCtr] = NULL;
			sRecieverBuffer.ucCharCtr = 0;
			sRecieverBuffer.eStatus = READY;
		}
	}
	else {
		sRecieverBuffer.ucCharCtr = 0;
		sRecieverBuffer.eStatus = OVERFLOW;
	}
}

// ************************************************************************************************* 

enum RecieverStatus eReciever_GetStatus(void) {
	return sRecieverBuffer.eStatus;
}

// ************************************************************************************************* 

void Reciever_GetStringCopy(char * ucDestination) {
	
	CopyString(sRecieverBuffer.cData, ucDestination);
	sRecieverBuffer.eStatus = EMPTY;
}

// ************************************************************************************************* 

char cTransmiter_GetCharacterFromBuffer(void) {
	
	if(ON == sTransmiterBuffer.fLastCharacter) {	
	  sTransmiterBuffer.fLastCharacter = OFF;
		sTransmiterBuffer.ucCharCtr = 0;
		sTransmiterBuffer.eStatus = FREE;		
		return NULL;		
	}
	else if(NULL == sTransmiterBuffer.cData[sTransmiterBuffer.ucCharCtr]) {
		sTransmiterBuffer.fLastCharacter = ON;		
		return TERMINATOR;
	}
	else {
		char c = sTransmiterBuffer.cData[sTransmiterBuffer.ucCharCtr];	
		sTransmiterBuffer.ucCharCtr++;	
		return c;  	
	}	
}

// ************************************************************************************************* 

void Transmiter_SendString(char cString[]) {
	CopyString(cString, sTransmiterBuffer.cData);
	sTransmiterBuffer.ucCharCtr = 0;
	sTransmiterBuffer.eStatus = BUSY;
	U0LCR  &= (~mDIVISOR_LATCH_ACCES_BIT);                       // DLAB = 0
	U0THR = sTransmiterBuffer.cData[sTransmiterBuffer.ucCharCtr];
	sTransmiterBuffer.ucCharCtr++;
}

// ************************************************************************************************* 

enum TransmiterStatus eTransmiter_GetStatus(void) {
	return sTransmiterBuffer.eStatus;
}



// ************************************************************************************************* 

__irq void ISR (void) {
   // jesli przerwanie z odbiornika (Rx)
   
   unsigned int uiCopyOfU0IIR=U0IIR; // odczyt U0IIR powoduje jego kasowanie wiec lepiej pracowac na kopii

   if ((uiCopyOfU0IIR & mINTERRUPT_PENDING_IDETIFICATION_BITFIELD) == mRX_DATA_AVALIABLE_INTERRUPT_PENDING) // odebrano znak
   {
     char cOdebranyZnak = U0RBR;
		 Reciever_PutCharacterToBuffer (cOdebranyZnak);
   } 
   
   if ((uiCopyOfU0IIR & mINTERRUPT_PENDING_IDETIFICATION_BITFIELD) == mTHRE_INTERRUPT_PENDING)              // wyslano znak - nadajnik pusty 
   {
		  char c = cTransmiter_GetCharacterFromBuffer();
      if(NULL != c) {
				U0THR = c;
			}
   }

   VICVectAddr = 0; // Acknowledge Interrupt
}

// ************************************************************************************************* 

void UART_InitWithInt(unsigned int uiBaudRate){
	
	unsigned long ulDivisor, ulWantedClock;
	ulWantedClock=uiBaudRate*16;
	ulDivisor=15000000/ulWantedClock;
	// UART
	PINSEL0 = PINSEL0 | 0x55;                                     // ustawic piny uar0 odbiornik nadajnik
	U0LCR  |= m8BIT_UART_WORD_LENGTH | mDIVISOR_LATCH_ACCES_BIT; // d³ugosc s³owa, DLAB = 1
	U0DLL = ( unsigned char ) ( ulDivisor & ( unsigned long ) 0xff );
	ulDivisor >>= 8;
	U0DLM = ( unsigned char ) ( ulDivisor & ( unsigned long ) 0xff );
	U0LCR  &= (~mDIVISOR_LATCH_ACCES_BIT);                       // DLAB = 0
	U0IER  |= mRX_DATA_AVALIABLE_INTERRUPT_ENABLE | mTHRE_INTERRUPT_ENABLE ;               

	// INT
	VICVectAddr1  = (unsigned long) ISR;             // set interrupt service routine address
	VICVectCntl1  = mIRQ_SLOT_ENABLE | VIC_UART0_CHANNEL_NR;     // use it for UART 0 Interrupt
	VICIntEnable |= (0x1 << VIC_UART0_CHANNEL_NR);               // Enable UART 0 Interrupt Channel

}
