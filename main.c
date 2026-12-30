#include "FreeRTOS.h"
#include "task.h"
#include "led.h"

void LedBlink(void *pvParameters) {
	unsigned char *pucFreq = (unsigned char *)pvParameters;
	while (1) {
		Led_Toggle(0);
		vTaskDelay((1000 / (*pucFreq)) / 2);
	}
}

void LedCtrl(void *pvParameters) {
	unsigned char *pucFreq = (unsigned char *)pvParameters;
	unsigned char ucCounter = 0;
	while (1) {
		if (ucCounter % 2 == 0) {
			*pucFreq = 2;
		} else {
			*pucFreq = 10;
		}
		ucCounter++;
		vTaskDelay(1000);
	}
}

int main(void) {
	unsigned char ucBlinkingFreq = 10;
	Led_Init();
	xTaskCreate(LedBlink, NULL, 100, &ucBlinkingFreq, 2, NULL);
	xTaskCreate(LedCtrl, NULL, 100, &ucBlinkingFreq, 2, NULL);
	vTaskStartScheduler();
	while (1);
}