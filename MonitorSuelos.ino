// Monitor de suelo - ESP32 + BLE (prueba de avance)
// Librerias a instalar desde el Gestor de librerias: OneWire y DallasTemperature

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <OneWire.h>
#include <DallasTemperature.h>

#define SERVICE_UUID "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHAR_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

// ---------- PINES ----------
const int PIN_HUMEDAD    = 34;  // sensor capacitivo (salida analogica)
const int PIN_EC         = 35;  // sensor resistivo (salida AO)
const int PIN_TEMP       = 18;  // DS18B20 (con resistencia de 4.7k a 3.3V)
const int PIN_PH         = 32;  // PH-4502C, salida Po (a traves del divisor de voltaje)

// ---------- CALIBRACION pH ----------
// Para la demo: true = el pH se inventa entre PH_SIM_MIN y PH_SIM_MAX; false = lee el sensor real
const bool  SIMULAR_PH = true;
const float PH_SIM_MIN = 5.0;
const float PH_SIM_MAX = 7.0;

const float R_ARRIBA_PH = 10000.0;  // resistencia entre Po y el pin de la ESP32
const float R_ABAJO_PH  = 5600.0;   // resistencia entre el pin de la ESP32 y GND
const float DIVISOR_PH  = (R_ARRIBA_PH + R_ABAJO_PH) / R_ABAJO_PH;   // = 2.786: V_Po = V_pin * 2.786
const float V_PH7  = 2.50;      // voltios en Po con buffer pH 7.00. MEDIR Y CAMBIAR
const float V_PH4  = 3.04;      // voltios en Po con buffer pH 4.01. MEDIR Y CAMBIAR
const float T_CAL  = 25.0;      // temperatura (C) de los buffers al calibrar

// ---------- CALIBRACION HUMEDAD ----------
const int valorSeco   = 2822;   // sensor al aire
const int valorHumedo = 1198;   // sensor en agua

// ---------- ESTIMACION DE CONDUCTIVIDAD ----------
const float R_FIJA  = 10000.0;  // resistencia en serie del modulo (ohm). VERIFICAR
const float K_CELDA = 1.0;      // factor de calibracion. CAMBIAR con el sensor de referencia
const float ALFA    = 0.02;     // la EC cambia aprox. 2 % por cada grado C
const float HUM_REF = 50.0;     // humedad (%) a la que se normaliza la lectura
const float HUM_MIN = 20.0;     // por debajo de esto no se estima la EC

OneWire oneWire(PIN_TEMP);
DallasTemperature ds18b20(&oneWire);

BLECharacteristic *pChar;
bool conectado = false;

class Callbacks : public BLEServerCallbacks {
  void onConnect(BLEServer*) { conectado = true; Serial.println("Cliente BLE conectado"); }

  void onDisconnect(BLEServer *s) {
    conectado = false;
    Serial.println("Cliente BLE desconectado");
    s->startAdvertising();
  }
};

void iniciarBLE() {
  BLEDevice::init("ESP32-Sensores");
  BLEDevice::setMTU(185);
  BLEServer *server = BLEDevice::createServer();
  server->setCallbacks(new Callbacks());
  BLEService *svc = server->createService(SERVICE_UUID);
  pChar = svc->createCharacteristic(CHAR_UUID, BLECharacteristic::PROPERTY_NOTIFY);
  pChar->addDescriptor(new BLE2902());
  svc->start();
  BLEAdvertising *adv = BLEDevice::getAdvertising();
  adv->addServiceUUID(SERVICE_UUID);
  adv->setScanResponse(true);
  BLEDevice::startAdvertising();
  Serial.println("BLE listo: busca ESP32-Sensores");
}

// Escribe un numero en texto, o "null" si no hay dato valido
void formatear(char *destino, size_t n, float valor, int decimales) {
  if (isnan(valor)) snprintf(destino, n, "null");
  else snprintf(destino, n, "%.*f", decimales, valor);
}

// Envia los 4 valores al cliente conectado
void enviarDatos(float ph, float hum, float temp, float ec) {
  char sPh[12], sHum[12], sTemp[12], sEc[12];
  formatear(sPh, sizeof(sPh), ph, 1);
  formatear(sHum, sizeof(sHum), hum, 1);
  formatear(sTemp, sizeof(sTemp), temp, 1);
  formatear(sEc, sizeof(sEc), ec, 0);

  char json[80];
  snprintf(json, sizeof(json), "{\"ph\":%s,\"hum\":%s,\"temp\":%s,\"ec\":%s}", sPh, sHum, sTemp, sEc);
  Serial.println(json);
  if (conectado) {
    pChar->setValue((uint8_t*)json, strlen(json));
    pChar->notify();
  }
}

// Promedia varias lecturas para reducir el ruido del ADC
int leerPromedio(int pin) {
  long suma = 0;
  for (int i = 0; i < 20; i++) {
    suma += analogRead(pin);
    delay(2);
  }
  return suma / 20;
}

// ---------- SENSOR DE HUMEDAD ----------
float leerHumedad() {
  int lectura = leerPromedio(PIN_HUMEDAD);
  int porcentaje = map(lectura, valorSeco, valorHumedo, 0, 100);
  return constrain(porcentaje, 0, 100);
}

// ---------- SENSOR DE TEMPERATURA ----------
float leerTemperatura() {
  float t = ds18b20.getTempCByIndex(0);  // resultado de la conversion anterior
  ds18b20.requestTemperatures();         // inicia la siguiente (no bloquea)
  if (t == DEVICE_DISCONNECTED_C) return NAN;
  return t;
}

// ---------- CONDUCTIVIDAD (ESTIMADA) ----------
float estimarEC(float temp, float hum) {
  int raw = leerPromedio(PIN_EC);

  Serial.print("ADC resistivo: ");
  Serial.println(raw);

  if (raw <= 10 || raw >= 4085) {            // corto, circuito abierto o saturado
    Serial.println("EC: lectura fuera de rango (revisar cableado del resistivo)");
    return NAN;
  }

  // Para pruebas: si falla la temperatura se asume 25 C; si la humedad
  // es baja o falla, no se aplica la correccion por humedad
  bool tempOk = !isnan(temp);
  if (!tempOk) {
    Serial.println("EC: sin temperatura, se asume 25 C (valor aproximado)");
    temp = 25.0;
  }
  bool humOk = (hum >= HUM_MIN);
  if (!humOk) Serial.println("EC: humedad baja o sin dato, sin correccion por humedad");

  // Divisor: 3.3V -- R_FIJA -- AO -- sonda -- GND
  float resistencia = R_FIJA * raw / (4095.0 - raw);

  // Conductividad aparente en uS/cm
  float ecAparente = 1000000.0 / resistencia;

  // Compensacion a 25 C
  float ec25 = ecAparente / (1.0 + ALFA * (temp - 25.0));

  // Correccion aproximada por humedad
  float ecSinCalibrar = humOk ? ec25 * (HUM_REF / hum) : ec25;

  Serial.print("EC sin calibrar (para hallar K_CELDA): ");
  Serial.println(ecSinCalibrar);

  return K_CELDA * ecSinCalibrar;
}

// ---------- pH (PH-4502C) ----------
float leerPH(float temp) {
  // Promedio de varias lecturas en milivoltios (usa la calibracion de fabrica del ADC)
  long suma = 0;
  for (int i = 0; i < 40; i++) {
    suma += analogReadMilliVolts(PIN_PH);
    delay(2);
  }
  float vAdc = suma / 40.0 / 1000.0;      // voltios en el pin de la ESP32
  float vMod = vAdc * DIVISOR_PH;         // voltios reales en la salida Po del modulo

  Serial.print("pH -> V en ESP32: ");
  Serial.print(vAdc, 3);
  Serial.print(" | V en modulo (Po): ");
  Serial.println(vMod, 3);               // usa este valor para calibrar V_PH7 y V_PH4

  if (vAdc < 0.05 || vAdc > 3.2) return NAN;  // sin modulo, corto o saturado

  // Recta de calibracion con dos puntos (pH 7 y pH 4)
  float pendiente = (4.0 - 7.0) / (V_PH4 - V_PH7);   // unidades de pH por voltio
  // Compensacion por temperatura (la pendiente del electrodo cambia con T)
  float tC = isnan(temp) ? T_CAL : temp;
  float factorT = (T_CAL + 273.15) / (tC + 273.15);

  float ph = 7.0 + (vMod - V_PH7) * pendiente * factorT;

  if (ph < 0.0 || ph > 14.0) return NAN;
  return ph;
}

// ---------- pH SIMULADO (SOLO PARA DEMOSTRACION) ----------
// Genera un valor entre PH_SIM_MIN y PH_SIM_MAX que varia poco cada segundo
// (se mueve de a poco para que parezca una medicion, pero NO es una medicion).
float simularPH() {
  static float valor = (PH_SIM_MIN + PH_SIM_MAX) / 2.0;
  valor += random(-10, 11) / 100.0;                    // cambia hasta +-0.10 por segundo
  valor = constrain(valor, PH_SIM_MIN, PH_SIM_MAX);
  return valor;
}

void setup() {
  Serial.begin(115200);
  randomSeed(micros());

  if (SIMULAR_PH) Serial.println("*** AVISO: el pH es SIMULADO (no viene del sensor) ***");

  ds18b20.begin();
  ds18b20.setWaitForConversion(false);
  ds18b20.requestTemperatures();

  iniciarBLE();
}

unsigned long ultimoEnvio = 0;

void loop() {
  if (millis() - ultimoEnvio >= 1000) {
    ultimoEnvio = millis();

    float hum  = leerHumedad();
    float temp = leerTemperatura();
    float ec   = estimarEC(temp, hum);
    float ph   = SIMULAR_PH ? simularPH() : leerPH(temp);

    enviarDatos(ph, hum, temp, ec);
  }
}















