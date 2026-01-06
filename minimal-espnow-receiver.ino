#include <esp_now.h>
#include <WiFi.h>

enum switch_id_t {
  SW_ARM_DISARM,
  SW_SPDT_L,
  SW_SPDT_R,
  SW_SP3T_L,
  SW_SP3T_R,
};

QueueHandle_t queue;

// Callback function executed when data is received
void OnDataRecv(const esp_now_recv_info_t *info,
                const uint8_t *data,
                int len)
{
    BaseType_t woken = pdFALSE;
    if (len == sizeof(uint8_t) * 5) {
        xQueueSendFromISR(queue, data, &woken);  // directly copy 5 bytes from data
    }
    if (woken) portYIELD_FROM_ISR();
}


void printTask(void * pvParameters) {
  uint8_t myData[5];
  while(1) {
    if ( xQueueReceive(queue, myData, portMAX_DELAY) ) {
      Serial.print("Arm/Disarm: ");
      Serial.println(myData[SW_ARM_DISARM]);
      Serial.print("SPDT L: ");
      Serial.println(myData[SW_SPDT_L]);
      Serial.print("SPDT R: ");
      Serial.println(myData[SW_SPDT_R]);
      Serial.print("SP3T L: ");
      Serial.println(myData[SW_SP3T_L]);
      Serial.print("SP3T R: ");
      Serial.println(myData[SW_SP3T_R]);
      Serial.println();
    };
  }
}
 
void setup() {
  /*------- Initialize Wi-Fi and ESPNOW -------*/
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.setChannel(1);
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
  
  /*------- Initialize Queue -------*/
  queue = xQueueCreate( 10, sizeof(uint8_t) * 5 );
  if (queue == NULL) {
    Serial.println("Queue Creation Failed");
    return;
  }
  
  /*------- Register callback after queue creation -------*/
  esp_now_register_recv_cb(OnDataRecv);


  /*------- Create Task -------*/
  BaseType_t xReturned = xTaskCreate(
                    printTask,       /* Function that implements the task. */
                    "Print Task",          /* Text name for the task. */
                    2048,      /* Stack size in words, not bytes. */
                    NULL,    /* Parameter passed into the task. */
                    tskIDLE_PRIORITY + 5,/* Priority at which the task is created. */
                    NULL);      /* Used to pass out the created task's handle. */
  if (xReturned != pdPASS) {
    Serial.println("Task creation failed");
    return;
  }
}
 
void loop() {

}
