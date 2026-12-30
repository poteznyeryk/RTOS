#define RECIEVER_SIZE 40
#define TRANSMITER_SIZE 40

void UART_InitWithInt(unsigned int uiBaudRate);

enum RecieverStatus {EMPTY, READY, OVERFLOW};
void Reciever_GetStringCopy(char * ucDestination);
enum RecieverStatus eReciever_GetStatus(void);

enum TransmiterStatus {FREE, BUSY};
void Transmiter_SendString(char cString[]);
enum TransmiterStatus eTransmiter_GetStatus(void);
