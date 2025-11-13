#include <Arduino.h>
#include <XSpaceBioV10.h>
#include <XSpaceIoT.h>

//PARA PANTALLA OLED
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#define SCREEN_WIDTH 128 // Ancho de la pantalla OLED (en pixeles)
#define SCREEN_HEIGHT 64 // Alto de la pantalla OLED (en pixeles)
#define OLED_RESET -1 // Pin de Reset (-1 si se comparte con el pin RST de Arduino) CHEKEAR 
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

//DEFINICIONES DE BATERÍA
#define BATTERY_PIN 36 // Pin del VBAT_LVL en la placa XSpaceBioV10 (GPIO36/VP) 
unsigned long lastDisplayUpdate = 0; // Temporizador para actualizar la pantalla

XSpaceBioV10Board MyBioBoard;
XSEthernet XSerial;

struct BatteryInfo {
    float voltage;
    int percentage;
};

void drawBatteryIcon(int x, int y, int percentage) {
    display.drawRect(x, y, 18, 9, SSD1306_WHITE);     // Cuerpo principal
    display.fillRect(x + 18, y + 2, 2, 5, SSD1306_WHITE); // Terminal positivo
  
    // Rellena la batería según el porcentaje
    int fillWidth = map(percentage, 0, 100, 0, 15);
    display.fillRect(x + 2, y + 2, fillWidth, 5, SSD1306_WHITE);
}

BatteryInfo getBatteryStatus() {
  BatteryInfo battery;
    
    // Leemos el valor del ADC
    int adcValue = analogRead(BATTERY_PIN);
    
    // Convertimos el valor ADC a voltaje
    battery.voltage = adcValue * (3.3 / 4095.0) * 2.0;

    // Convertimos el voltaje a porcentaje
    battery.percentage = map(battery.voltage * 100, 320, 420, 0, 100);
    battery.percentage = constrain(battery.percentage, 0, 100);

    return battery;
}

void updateDisplay() {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    
    // Obtenemos el estado de la batería
    BatteryInfo battery = getBatteryStatus();
    
    // Dibujamos el ícono y el porcentaje
    drawBatteryIcon(85, 0, battery.percentage);
    display.setCursor(105, 1);
    display.print(battery.percentage);
    display.print("%");

    display.display();
}



void setup() {

  Serial.begin(9600);

  MyBioBoard.init();

  XSerial.Wifi_init("Estudiantes","LaraCroft18");
  XSerial.UDP_Connect("172.28.20.137",55000); //Puedes usar Aurora para recibir los datos en esta IP y Puerto
  
  // Activa los sensores AD8232 conectados a la placa XSpaceBioV10
  MyBioBoard.AD8232_Wake(AD8232_XS1);
  //MyBioBoard.AD8232_Wake(AD8232_XS2);

  //INICIALIZACIÓN PANTALLA OLED
  // El ESP32 usa pines I2C por defecto (SDA=21, SCL=22). 

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { // Si no funciona usar el 0x3D
    Serial.println(F("No se pudo encontrar la pantalla SSD1306"));
    // No detenemos el programa, solo la pantalla no funcionará
  } else {
    Serial.println(F("Pantalla OLED inicializada."));
    display.clearDisplay();
    display.display();
  }

}

void loop() {

  // I   = LA - RA
  // II  = LL - RA
  // III = LL - LA

  double DerivacionI = MyBioBoard.AD8232_GetVoltage(AD8232_XS1); //   V+ -> LA     V- -> RA    I   = LA - RA
  double DerivacionII = MyBioBoard.AD8232_GetVoltage(AD8232_XS2); //   V+ -> LL     V- -> RA    II  = LL - RA
  double DerivacionIII = DerivacionII - DerivacionI;           // III = II - I   ->      II  = (LL - RA) - (LA - RA) = LL - LA

  XSerial.println((String)DerivacionI + " " + (String)DerivacionII + " " + (String)DerivacionIII); // To Aurora
  Serial.println((String)DerivacionI + " " + (String)DerivacionII + " " + (String)DerivacionIII); // To Aurora
  //LÓGICA PARA ACTUALIZACIÓN DE PANTALLA (CADA 1 SEGUNDO)
  unsigned long now = millis();
  if (now - lastDisplayUpdate > 1000) { // Actualizar cada 1000 ms
    
    lastDisplayUpdate = now;
    updateDisplay();
  }

  // Delay de 10 ms para evitar saturar el loop
  delay(10);
}