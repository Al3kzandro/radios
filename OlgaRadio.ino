#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/RedRose_Bold14pt7b.h>
#include <Fonts/Aclonica_Regular_30.h>
#include <Fonts/usuzisemital8pt7b.h>
#include <Fonts/usuzisemital9pt7b.h>
#include <Adafruit_VS1053.h>
#include <RDA5807.h>
#include <Preferences.h>
#include <FS.h>
#include <SPIFFS.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include "OlgaRadioImgs.h"

// ==================================================
// WIFI: coloca aquí los datos de tu red
// ==================================================
const char* WIFI_SSID = "wifi";
const char* WIFI_PASSWORD = "pass";

// ==================================================
// LISTA DE EMISORAS
// La primera conserva la URL que aparece en el código
// que compartiste: Kiss Kiss Ibiza.
// ==================================================
struct Emisora {
  const char* nombre;
  const char* url;
};

const Emisora emisoras[] = {
  {
    "80's Zoom",
    "https://29327.live.streamtheworld.com/SAM03AAC226_SC"
  },
  {
    "Radio Ibiza",
    "https://kisskiss.fluidstream.eu/ibiza.mp3"
  },
  {
    "Los 40 Dance",
    "https://playerservices.streamtheworld.com/api/livestream-redirect/LOS40_DANCE_SC"
    //"http://27873.live.streamtheworld.com/LOS40_DANCE_SC"
  },
  {
    "Radio Hyrule",
    "http://listen.radiohyrule.com:8000/listen"
  },
  {
    "80s Games Radio",
    "https://streams.80s80s.de/games/mp3-192/"
  },
  {
    "Solo Piano&Guitar TuneIn",
    "https://tunein-live-b.cdnstream1.com/3605_128.mp3"
  },
  {
    "Tribu Nintendera FM",
    "https://stream.zeno.fm/g7bt7qh41xhvv"
  }
};

const size_t TOTAL_EMISORAS = sizeof(emisoras) / sizeof(emisoras[0]);
size_t emisoraActual = 0;
// ==================================================
// LISTA DE EMISORAS FM
// ==================================================

struct EmisoraFM {
  const char* nombre;
  uint16_t frecuencia;
};

const EmisoraFM emisorasFM[] = {

  {"Fabuestereo", 8810},
  {"Galaxia La Picosa", 8850},
  {"Fabulosa", 8890},
  {"Radio Estrella", 8930},
  {"Emisoras Unidas", 8970},
  {"Yosi Sideral", 9010},
  {"Radio Punto", 9050},
  {"Exitos", 9090},
  {"Ke Buena", 9130},
  {"Rhema Stereo", 9170},
  {"Radio USAC", 9210},
  {"Mas Musica", 9250},
  {"FM Joya", 9290},
  {"Caliente", 9330},
  {"Radio Mia", 9370},
  {"La Marca", 9410},
  {"", 9430},
  {"La Sabrosona", 9450},
  {"Somos 949", 9490},
  {"Radio Viva", 9530},
  {"Radio Ranchera", 9570},
  {"Nuevo Mundo", 9610},
  {"Atmosfera", 9650},
  {"Sonora", 9690},
  {"Alfa", 9730},
  {"Kiss FM", 9770},
  {"Radio Fiesta", 9850},
  {"Globo", 9890},
  {"", 9910},
  {"La Grande", 9930},
  {"El Camino", 9970},
  {"Radio Infinita", 10010},
  {"Cultural TGN", 10050},
  {"Radio Actitud", 10090},
  {"Xtrema", 10130},
  {"Exa FM", 10170},
  {"Los40", 10210},
  {"Clasica", 10250},
  {"Caliente", 10290},
  {"Radio Maria", 10330},
  {"La Tronadora", 10410},
  {"Faro Cultural", 10450},
  {"Tropicalida", 10490},
  {"Romantica", 10530},
  {"Union Radio", 10570},
  {"La Red Rdio", 10610},
  {"Prensa Libre", 10650},
  {"Sonica", 10690},
  {"Radio TGW", 10730},
  {"La Mega", 10770},
  {"La Tronadora", 10790}

};

const size_t TOTAL_EMISORAS_FM =
  sizeof(emisorasFM) / sizeof(emisorasFM[0]);

// ==================================================
// MEMORIA PERMANENTE DE EMISORAS BLOQUEADAS
// ==================================================

Preferences preferenciasFM;

// Un valor 0 significa disponible.
// Un valor 1 significa bloqueada.
uint8_t emisorasFMBloqueadas[TOTAL_EMISORAS_FM] = {0};

// Guardar la lista de bloqueos en la memoria interna
void guardarBloqueosFM() {

  preferenciasFM.putBytes(
    "bloqueadas",
    emisorasFMBloqueadas,
    sizeof(emisorasFMBloqueadas)
  );

}

// Recuperar los bloqueos guardados
void cargarBloqueosFM() {

  size_t bytesGuardados =
    preferenciasFM.getBytesLength("bloqueadas");

  if (bytesGuardados == sizeof(emisorasFMBloqueadas)) {

    preferenciasFM.getBytes(
      "bloqueadas",
      emisorasFMBloqueadas,
      sizeof(emisorasFMBloqueadas)
    );

    Serial.println("Lista de bloqueos FM recuperada.");

  } else {

    // Primera ejecución o formato de datos diferente
    for (size_t i = 0; i < TOTAL_EMISORAS_FM; i++) {
      emisorasFMBloqueadas[i] = 0;
    }

    guardarBloqueosFM();

    Serial.println("Lista de bloqueos FM inicializada.");
  }

}

// 91.7 FM - Rhema Stereo
size_t emisoraFMActual = 9;
// ==================================================
// BUSCAR UNA EMISORA FM DISPONIBLE
// ==================================================

bool seleccionarEmisoraFMDisponible() {

  // Comprobar todas las emisoras comenzando
  // desde la selección actual

  for (size_t i = 0; i < TOTAL_EMISORAS_FM; i++) {

    size_t candidato =
      (emisoraFMActual + i) % TOTAL_EMISORAS_FM;

    // Comprobar si está desbloqueada
    if (emisorasFMBloqueadas[candidato] == 0) {

      emisoraFMActual = candidato;

      return true;
    }
  }

  // No existe ninguna emisora disponible
  return false;
}
// ==================================================
// OLED SSD1306 128 x 64
// ==================================================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);
bool oledOK = false;
String tituloActual = "Esperando informacion";
String estadoRadio = "CONECTANDO";
// Pausar temporalmente las actualizaciones del OLED
volatile bool pantallaPausada = false;
volatile bool transicionVisualActiva = false;
unsigned long inicioTransicionVisual = 0;
// Solicitar actualización del OLED al terminar el cambio
volatile bool pantallaPendienteActualizar = false;
// ==================================================
// DESPLAZAMIENTO DE TEXTOS OLED
// ==================================================

int16_t desplazamientoEmisora = 128;
int16_t desplazamientoCancion = 64;

unsigned long ultimoDesplazamiento = 0;

const unsigned long INTERVALO_DESPLAZAMIENTO = 60;
// ==================================================
// DESPLAZAMIENTO PING-PONG DE NOMBRES FM
// ==================================================

int16_t desplazamientoNombreFM = 0;

int8_t direccionNombreFM = -1;

size_t ultimaEmisoraAnimadaFM = TOTAL_EMISORAS_FM;

unsigned long ultimoDesplazamientoFM = 0;

const unsigned long INTERVALO_DESPLAZAMIENTO_FM = 60;
// ==================================================
// ESPERA ANTES DE REANUDAR ANIMACIONES
// ==================================================

unsigned long ultimoGiroEncoder = 0;

const unsigned long ESPERA_ANIMACION = 1000;
// Detectar cualquier movimiento del encoder
unsigned long ultimoMovimientoEncoder = 0;

// ==================================================
// VS1053
// ==================================================
#define VS1053_RESET 32
#define VS1053_CS    27
#define VS1053_DCS   26
#define VS1053_DREQ  34

#define VS1053_SCK   18
#define VS1053_MISO  19
#define VS1053_MOSI  23

Adafruit_VS1053_FilePlayer musicPlayer(
  VS1053_RESET,
  VS1053_CS,
  VS1053_DCS,
  VS1053_DREQ,
  -1
);
RDA5807 radioFM;

bool vs1053OK = false;
bool spiffsOK = false;

const char* ARCHIVO_TRANSICION = "/cambio.mp3";

// Estado del silencio
bool muteActivo = false;
// ==================================================
// CONTROL GENERAL DE VOLUMEN
// ==================================================

// Niveles generales: 0 = silencio, 1 a 5 = volumen
uint8_t volumenGeneral = 2;
// TEMPORAL - PRUEBA DE EQUILIBRIO DE VOLUMEN
// Control de la pantalla temporal de volumen

volatile bool pantallaVolumenActiva = false;
unsigned long ultimoCambioVolumenPantalla = 0;

const unsigned long TIEMPO_PANTALLA_VOLUMEN = 1500;
// ========================================
// NOTIFICACIONES DE EMISORAS FM
// ========================================

volatile uint8_t pantallaNotificacionFM = 0;
unsigned long inicioNotificacionFM = 0;

const unsigned long TIEMPO_NOTIFICACION_FM = 2000;

// Convertir volumen general a atenuación del VS1053
uint8_t obtenerVolumenWiFi() {

  switch (volumenGeneral) {
//NIVELES DE VOLUMEN RADIO WIFI
    case 1: return 90;
    case 2: return 75;
    case 3: return 60;
    case 4: return 45;
    case 5: return 30;
    case 6: return 15;
    case 7: return 0;

    default: return 254;
  }
}

uint8_t obtenerVolumenFM() {

  switch (volumenGeneral) {
    //NIVELES DE VOLUMEN RADIO FM
    case 1: return 0;
    case 2: return 1;
    case 3: return 3;
    case 4: return 5;
    case 5: return 8;
    case 6: return 11;
    case 7: return 15;

    default: return 0;
  }
}

// ==================================================
// KY-040 Y BOTONES EXTERNOS
// ==================================================

#define ENCODER_CLK 25
#define ENCODER_DT  33
#define ENCODER_SW  13

// Botones de volumen
#define BOTON_VOLUMEN_MAS   4
#define BOTON_VOLUMEN_MENOS 16

// La pulsación del encoder cambiará entre WiFi y FM
#define BOTON_MODO ENCODER_SW
int estadoAnteriorEncoder = 0;
int acumuladorEncoder = 0;

bool estadoAnteriorBoton = HIGH;
bool lecturaAnteriorBoton = HIGH;
unsigned long ultimoCambioBoton = 0;
const unsigned long ANTIRREBOTE_BOTON = 35;
bool lecturaAnteriorModo = HIGH;
bool estadoEstableModo = HIGH;

unsigned long ultimoCambioModo = 0;

const unsigned long ANTIRREBOTE_MODO = 40;

// Tabla de transiciones del encoder incremental.
const int8_t tablaEncoder[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

// ==================================================
// CLIENTES DE INTERNET
// Se usa cliente TLS para HTTPS y cliente normal para HTTP.
// ==================================================
WiFiClientSecure secureClient;
WiFiClient plainClient;
HTTPClient http;
WiFiClient* stream = nullptr;
// ==========================================
// COMUNICACIÓN ENTRE TAREAS
// ==========================================

enum TipoComandoRadio : uint8_t {
  COMANDO_CAMBIAR_EMISORA,
  COMANDO_ALTERNAR_MUTE,
  COMANDO_CAMBIAR_MODO,
  COMANDO_CAMBIAR_EMISORA_FM,
  COMANDO_AJUSTAR_VOLUMEN,
  COMANDO_BLOQUEAR_EMISORA_FM,
  COMANDO_RESTAURAR_EMISORAS_FM
};

struct ComandoRadio {
  TipoComandoRadio tipo;
  int valor;
};

// Cola para enviar órdenes a la tarea de reproducción
QueueHandle_t colaRadio = nullptr;

// Identificador de la futura tarea de reproducción
TaskHandle_t tareaRadioHandle = nullptr;
// ==========================================
// PROTECCIÓN DE DATOS COMPARTIDOS
// ==========================================

SemaphoreHandle_t mutexPantalla = nullptr;
volatile bool wifiOK = false;
SemaphoreHandle_t mutexI2C = nullptr;
volatile bool streamOK = false;
// false = Radio WiFi | true = Radio FM
volatile bool modoFM = true;
// ==========================================
// LECTURA DE INTENSIDAD DE SEÑAL FM (RSSI)
// ==========================================
volatile uint8_t rssiActual = 0;
volatile bool lecturaRSSIValida = false;
// ==========================================
// LECTURA DE INTENSIDAD DE SEÑAL WIFI
// ==========================================
volatile int32_t rssiWiFiActual = -100;
volatile bool lecturaRSSIWiFiValida = false;

void mostrarOLED() {
  if (mutexI2C != nullptr) {
    xSemaphoreTake(mutexI2C, portMAX_DELAY);
    display.display();
    xSemaphoreGive(mutexI2C);
  } else {
    display.display();
  }
}

// ==========================================
// ESTADO DE INICIALIZACIÓN
// ==========================================

volatile bool inicializacionTerminada = false;
volatile bool inicializacionCorrecta = false;

bool conexionInicialIniciada = false;
// Control de la pantalla durante el arranque
volatile bool pantallaInicioPendiente = true;
// ==========================================
// TAREA INDEPENDIENTE DE RADIO
// ==========================================

// Declaraciones anticipadas
void iniciarWiFi();
bool iniciarVS1053();

bool conectarEmisora(size_t indice, bool mute);

void recibirAudio();
void enviarAudio();

// ==========================================
// TAREA INDEPENDIENTE DE RADIO
// ==========================================

// ==========================================
// TAREA INDEPENDIENTE DE RADIO
// ==========================================
void reproducirSonidoTransicion();
void tareaRadio(void *parameter) {
    // Temporizador para actualizar la señal FM cada 2 segundos
  unsigned long ultimaLecturaRSSI = 0;
  const unsigned long INTERVALO_RSSI = 2000;
  // Temporizador para actualizar la señal WiFi cada 2 segundos
unsigned long ultimaLecturaRSSIWiFi = 0;

// ----------------------------------------
// INICIALIZAR RADIO FM
// ----------------------------------------

// PROTEGER INICIALIZACIÓN DEL RDA5807
xSemaphoreTake(mutexI2C, portMAX_DELAY);

radioFM.setup();

radioFM.setBass(true); // BAJOS RADIO FM

// Banda FM: 87.0 MHz a 108.0 MHz
radioFM.setBand(RDA_FM_BAND_USA_EU);

// Separación entre emisoras: 100 kHz
radioFM.setSpace(0);

xSemaphoreGive(mutexI2C);

// ----------------------------------------
// ARRANCAR DIRECTAMENTE EN FM
// ----------------------------------------

if (modoFM) {

  xSemaphoreTake(mutexI2C, portMAX_DELAY);

  radioFM.powerUp();

  xSemaphoreGive(mutexI2C);

  // Buscar una emisora que no esté bloqueada
  if (seleccionarEmisoraFMDisponible()) {

    uint16_t frecuencia =
      emisorasFM[emisoraFMActual].frecuencia;

xSemaphoreTake(mutexI2C, portMAX_DELAY);

radioFM.setFrequency(frecuencia);
radioFM.setVolume(obtenerVolumenFM());
radioFM.setMute(false);

xSemaphoreGive(mutexI2C);

    estadoRadio = "RADIO FM";

    String textoFrecuencia =
      String(frecuencia / 100.0, 1) + " FM";

    guardarTitulo(textoFrecuencia);

    Serial.print("Emisora inicial: ");
    Serial.println(emisorasFM[emisoraFMActual].nombre);

} else {

    // Todas las emisoras están bloqueadas
    xSemaphoreTake(mutexI2C, portMAX_DELAY);

    radioFM.setMute(true);

    xSemaphoreGive(mutexI2C);

    estadoRadio = "SIN EMISORAS";

    guardarTitulo("Sin emisoras disponibles");

    Serial.println("No hay emisoras FM disponibles.");

  }

}
else {

  xSemaphoreTake(mutexI2C, portMAX_DELAY);

  radioFM.powerDown();

  xSemaphoreGive(mutexI2C);

}

  // ----------------------------------------
  // INICIALIZAR VS1053
  // ----------------------------------------

  bool audioInicializado = iniciarVS1053();

// ----------------------------------------
// INICIAR WIFI SIN BLOQUEAR LA RADIO
// ----------------------------------------

iniciarWiFi();

// La radio puede funcionar aunque no haya Internet.
inicializacionCorrecta = audioInicializado;

inicializacionTerminada = true;

  // ----------------------------------------
  // VARIABLES PROPIAS DE ESTA TAREA
  // ----------------------------------------

  size_t emisoraSolicitada = 0;

  bool muteSolicitado = false;

  bool conexionPendiente = true;

  bool wifiEstabaConectado = false;

  ComandoRadio comando;

  // ========================================
  // BUCLE PRINCIPAL DE REPRODUCCIÓN
  // ========================================

  for (;;) {

    // --------------------------------------
    // PROCESAR TODAS LAS ÓRDENES PENDIENTES
    // --------------------------------------

    while (xQueueReceive(colaRadio, &comando, 0) == pdTRUE) {

      if (comando.tipo == COMANDO_CAMBIAR_EMISORA) {

        if (comando.valor >= 0 &&
            comando.valor < (int)TOTAL_EMISORAS) {

          emisoraSolicitada = (size_t)comando.valor;

          conexionPendiente = true;
        }
      }

      else if (comando.tipo == COMANDO_ALTERNAR_MUTE) {

        muteSolicitado = (comando.valor != 0);

        if (vs1053OK) {

          if (muteSolicitado) {
            musicPlayer.setVolume(254, 254);
          } else {
musicPlayer.setVolume(
  obtenerVolumenWiFi(),
  obtenerVolumenWiFi()
);
          }
        }
      }
else if (comando.tipo == COMANDO_CAMBIAR_EMISORA_FM) {

  if (modoFM &&
      comando.valor >= 0 &&
      comando.valor < (int)TOTAL_EMISORAS_FM) {

    emisoraFMActual = (size_t)comando.valor;

    // Obtener la frecuencia seleccionada
    uint16_t frecuencia =
      emisorasFM[emisoraFMActual].frecuencia;

// Sintonizar directamente la frecuencia
xSemaphoreTake(mutexI2C, portMAX_DELAY);

radioFM.setFrequency(frecuencia);

xSemaphoreGive(mutexI2C);

    // Preparar el texto de frecuencia
    String textoFrecuencia =
      String(frecuencia / 100.0, 1) + " FM";

    guardarTitulo(textoFrecuencia);

    pantallaPendienteActualizar = true;

    Serial.print("Emisora FM: ");
    Serial.println(emisorasFM[emisoraFMActual].nombre);

    Serial.print("Frecuencia: ");
    Serial.println(textoFrecuencia);
  }
}
else if (comando.tipo == COMANDO_BLOQUEAR_EMISORA_FM) {

  if (modoFM &&
      comando.valor >= 0 &&
      comando.valor < (int)TOTAL_EMISORAS_FM) {

    size_t indiceBloqueado = (size_t)comando.valor;

    // Bloquear la emisora seleccionada
    emisorasFMBloqueadas[indiceBloqueado] = 1;

    // Guardar permanentemente el cambio
    guardarBloqueosFM();

    Serial.print("EMISORA BLOQUEADA: ");
    Serial.println(emisorasFM[indiceBloqueado].nombre);

    // Buscar la siguiente emisora disponible
    bool encontrada = false;
    size_t nuevoIndice = emisoraFMActual;

    for (size_t i = 1; i <= TOTAL_EMISORAS_FM; i++) {

      size_t candidato =
        (indiceBloqueado + i) % TOTAL_EMISORAS_FM;

      if (emisorasFMBloqueadas[candidato] == 0) {

        nuevoIndice = candidato;
        encontrada = true;
        break;
      }
    }

    if (encontrada) {

      emisoraFMActual = nuevoIndice;

      uint16_t frecuencia =
        emisorasFM[emisoraFMActual].frecuencia;

xSemaphoreTake(mutexI2C, portMAX_DELAY);

radioFM.setFrequency(frecuencia);
radioFM.setMute(false);
radioFM.setVolume(obtenerVolumenFM());

xSemaphoreGive(mutexI2C);

      estadoRadio = "RADIO FM";

      String textoFrecuencia =
        String(frecuencia / 100.0, 1) + " FM";

      guardarTitulo(textoFrecuencia);

      Serial.print("Siguiente emisora: ");
      Serial.println(emisorasFM[emisoraFMActual].nombre);

} else {

      // Todas las emisoras están bloqueadas
      xSemaphoreTake(mutexI2C, portMAX_DELAY);

      radioFM.setMute(true);

      xSemaphoreGive(mutexI2C);

      estadoRadio = "SIN EMISORAS";

      guardarTitulo("Sin emisoras disponibles");

      Serial.println("TODAS LAS EMISORAS ESTAN BLOQUEADAS");
    }

    // Mostrar notificación después de completar el bloqueo
    pantallaNotificacionFM = 1;
    inicioNotificacionFM = millis();

    pantallaPendienteActualizar = true;
  }
}

else if (comando.tipo == COMANDO_RESTAURAR_EMISORAS_FM) {

  if (modoFM) {

    // Desbloquear todas las emisoras
    for (size_t i = 0; i < TOTAL_EMISORAS_FM; i++) {
      emisorasFMBloqueadas[i] = 0;
    }

    // Guardar permanentemente la restauración
    guardarBloqueosFM();

// Recuperar la emisora seleccionada
uint16_t frecuencia =
  emisorasFM[emisoraFMActual].frecuencia;

// Proteger las operaciones I2C del RDA5807
xSemaphoreTake(mutexI2C, portMAX_DELAY);

radioFM.setFrequency(frecuencia);
radioFM.setMute(false);
radioFM.setVolume(obtenerVolumenFM());

xSemaphoreGive(mutexI2C);

    estadoRadio = "RADIO FM";

    String textoFrecuencia =
      String(frecuencia / 100.0, 1) + " FM";

    guardarTitulo(textoFrecuencia);

    // Mostrar notificación después de completar la restauración
    pantallaNotificacionFM = 2;
    inicioNotificacionFM = millis();

    pantallaPendienteActualizar = true;

    Serial.println("TODAS LAS EMISORAS FM RESTAURADAS");
  }
}
else if (comando.tipo == COMANDO_CAMBIAR_MODO) {

  Serial.println();
  Serial.println("=== CAMBIO DE MODO RECIBIDO ===");

  modoFM = (comando.valor != 0);

  Serial.print("Nuevo modo: ");
  Serial.println(modoFM ? "FM" : "WIFI");

  if (modoFM) {

    Serial.println("1. Deteniendo stream WiFi");

    streamOK = false;
    conexionPendiente = false;

    http.end();
    plainClient.stop();
    secureClient.stop();

    stream = nullptr;

    reiniciarBufferAudio();

    Serial.println("2. Stream detenido");

  if (vs1053OK) {
  musicPlayer.setVolume(254, 254);

  //DELAY DE 400 de Radio Wifi a FM
  vTaskDelay(pdMS_TO_TICKS(400));
}

Serial.println("3. VS1053 silenciado");

xSemaphoreTake(mutexI2C, portMAX_DELAY);

radioFM.powerUp();

xSemaphoreGive(mutexI2C);

// Buscar una emisora que no esté bloqueada
if (seleccionarEmisoraFMDisponible()) {

  uint16_t frecuencia =
    emisorasFM[emisoraFMActual].frecuencia;

// Sintonizar la emisora disponible
xSemaphoreTake(mutexI2C, portMAX_DELAY);

radioFM.setFrequency(frecuencia);

radioFM.setVolume(obtenerVolumenFM());
radioFM.setMute(volumenGeneral == 0);

xSemaphoreGive(mutexI2C);

  estadoRadio = "RADIO FM";

  // Actualizar el título
  String textoFrecuencia =
    String(frecuencia / 100.0, 1) + " FM";

  guardarTitulo(textoFrecuencia);

  Serial.print("Emisora FM seleccionada: ");
  Serial.println(emisorasFM[emisoraFMActual].nombre);

} else {

  // Todas las emisoras están bloqueadas
  xSemaphoreTake(mutexI2C, portMAX_DELAY);

  radioFM.setMute(true);

  xSemaphoreGive(mutexI2C);

  estadoRadio = "SIN EMISORAS";

  guardarTitulo("Sin emisoras disponibles");

  Serial.println("No hay emisoras FM disponibles.");

}
// ========================================
// SONIDO DE TRANSICIÓN WIFI → FM
// ========================================

if (vs1053OK) {

// Bajar temporalmente el volumen de la radio FM
xSemaphoreTake(mutexI2C, portMAX_DELAY);

radioFM.setVolume(0);

xSemaphoreGive(mutexI2C);

// Establecer volumen del sonido de transición
musicPlayer.setVolume(35, 35);

  // Reproducir el efecto
  reproducirSonidoTransicion();

  // Silenciar nuevamente el VS1053
  musicPlayer.setVolume(254, 254);

// Recuperar el volumen habitual de la radio FM
xSemaphoreTake(mutexI2C, portMAX_DELAY);

radioFM.setVolume(obtenerVolumenFM());

xSemaphoreGive(mutexI2C);
}
  } else {

    Serial.println("Regresando a WiFi");
// ========================================
// SONIDO DE TRANSICIÓN FM → WIFI
// ========================================

if (vs1053OK) {

// Bajar temporalmente el volumen de la radio FM
xSemaphoreTake(mutexI2C, portMAX_DELAY);

radioFM.setVolume(0);

xSemaphoreGive(mutexI2C);

    //DELAY DE 400 de Radio FM a Wifi
  vTaskDelay(pdMS_TO_TICKS(400));

  // Establecer volumen del sonido de transición
  musicPlayer.setVolume(35, 35);

  // Reproducir el efecto
  reproducirSonidoTransicion();
}

xSemaphoreTake(mutexI2C, portMAX_DELAY);

radioFM.powerDown();

xSemaphoreGive(mutexI2C);

if (vs1053OK) {

      if (muteSolicitado) {
        musicPlayer.setVolume(254, 254);
      } else {
musicPlayer.setVolume(
  obtenerVolumenWiFi(),
  obtenerVolumenWiFi()
);
      }
    }

// REINICIAR ANIMACIÓN DEL NOMBRE DE EMISORA
desplazamientoEmisora = 0;

// Reiniciar desplazamiento del título de canción
desplazamientoCancion = 128;

// Reiniciar temporizador de animación
ultimoDesplazamiento = millis();

emisoraSolicitada = emisoraActual;
conexionPendiente = true;

estadoRadio = "CONECTANDO";

    Serial.println("=== REGRESO A WIFI FINALIZADO ===");

  }

  // ========================================
  // FINALIZAR CAMBIO DE MODO
  // ========================================

// Reactivar la pantalla solamente si no hay una transición visual activa
if (!transicionVisualActiva) {
  pantallaPausada = false;
  pantallaPendienteActualizar = true;
}

  }
else if (comando.tipo == COMANDO_AJUSTAR_VOLUMEN) {

  // ----------------------------------------
  // MODIFICAR VOLUMEN GENERAL
  // ----------------------------------------

if (comando.valor > 0) {
  if (volumenGeneral < 7) volumenGeneral++;
} else if (comando.valor < 0) {
  if (volumenGeneral > 0) volumenGeneral--;
}

  // ----------------------------------------
  // APLICAR VOLUMEN SEGÚN EL MODO ACTIVO
  // ----------------------------------------

if (modoFM) {

  xSemaphoreTake(mutexI2C, portMAX_DELAY);

  radioFM.setVolume(obtenerVolumenFM());
  radioFM.setMute(volumenGeneral == 0);

  xSemaphoreGive(mutexI2C);

  // Actualizar el estado del icono de MUTE
  muteActivo = (volumenGeneral == 0);

} else {

    // No reactivar el audio si MUTE está activo.
    if (!muteSolicitado) {
      musicPlayer.setVolume(
        obtenerVolumenWiFi(),
        obtenerVolumenWiFi()
      );
    }
  }
  // TEMPORAL - PRUEBA DE EQUILIBRIO DE VOLUMEN
  // Activar y reiniciar el temporizador de la pantalla

  pantallaVolumenActiva = true;
  ultimoCambioVolumenPantalla = millis();

  pantallaPendienteActualizar = true;
  Serial.print("VOLUMEN GENERAL: ");
  Serial.println(volumenGeneral);
}
}

// --------------------------------------
// COMPROBAR ESTADO DEL WIFI
// --------------------------------------

bool conectadoAhora = (WiFi.status() == WL_CONNECTED);

if (conectadoAhora) {

  wifiOK = true;

  // Detectar cuando WiFi acaba de conectarse
  if (!wifiEstabaConectado) {

    wifiEstabaConectado = true;

    Serial.println("WiFi conectado.");

    // Al recuperar WiFi, solicitar la emisora
    if (!modoFM) {

      conexionPendiente = true;

      estadoRadio = "CONECTANDO";
    }
  }

} else {

  wifiOK = false;

  // Detectar cuando se pierde una conexión existente
  if (wifiEstabaConectado) {

    wifiEstabaConectado = false;

    streamOK = false;

    http.end();
    plainClient.stop();
    secureClient.stop();

    stream = nullptr;

    reiniciarBufferAudio();

    Serial.println("WiFi desconectado.");

    if (!modoFM) {
      estadoRadio = "SIN WIFI";
    }
  }
}


// --------------------------------------
// COMPROBAR SI DEBEMOS CAMBIAR EMISORA
// --------------------------------------

if (!modoFM &&
    conexionPendiente &&
    inicializacionCorrecta &&
    wifiOK) {

  conexionPendiente = false;

  conectarEmisora(
    emisoraSolicitada,
    muteSolicitado
  );
}

    // --------------------------------------
    // RECIBIR Y REPRODUCIR AUDIO
    // --------------------------------------

    if (!modoFM && streamOK && vs1053OK) {

      if (!stream->connected() &&
          stream->available() == 0) {

        streamOK = false;

        estadoRadio = "DESCONECTADO";

      } else {

        recibirAudio();

        enviarAudio();
      }
    }

    // --------------------------------------
    // CEDER TIEMPO A FREERTOS
    // --------------------------------------
    // ==========================================
    // ACTUALIZAR INTENSIDAD DE SEÑAL FM (RSSI)
    // ==========================================
    if (modoFM &&
        millis() - ultimaLecturaRSSI >= INTERVALO_RSSI) {

      ultimaLecturaRSSI = millis();

      xSemaphoreTake(mutexI2C, portMAX_DELAY);
      int lectura = radioFM.getRssi();
      xSemaphoreGive(mutexI2C);

if (lectura >= 0 && lectura <= 127) {

  if (!lecturaRSSIValida || rssiActual != lectura) {

    rssiActual = (uint8_t)lectura;
    lecturaRSSIValida = true;

    // Solicitar actualización de las barras en la OLED
    pantallaPendienteActualizar = true;
  }
}
    }
        // ==========================================
    // ACTUALIZAR INTENSIDAD DE SEÑAL WIFI
    // ==========================================
    if (!modoFM &&
        WiFi.status() == WL_CONNECTED &&
        millis() - ultimaLecturaRSSIWiFi >= INTERVALO_RSSI) {

      ultimaLecturaRSSIWiFi = millis();

      int lecturaWiFi = WiFi.RSSI();

      if (lecturaWiFi >= -127 && lecturaWiFi < 0) {

        if (!lecturaRSSIWiFiValida ||
            rssiWiFiActual != lecturaWiFi) {

          rssiWiFiActual = lecturaWiFi;
          lecturaRSSIWiFiValida = true;

          // Solicitar actualización de las barras en la OLED
          pantallaPendienteActualizar = true;
        }
      }
    }
    vTaskDelay(1);
  }
}

// ==================================================
// BUFFER CIRCULAR DE AUDIO
// Se conserva la solución que estabilizó la reproducción.
// ==================================================
uint8_t audioBuffer[32];

#define BUFFER_SIZE 16384
uint8_t bufferAudio[BUFFER_SIZE];
uint8_t bufferRed[256];

size_t bufferEscritura = 0;
size_t bufferLectura = 0;
size_t bytesEnBuffer = 0;

// ==================================================
// METADATOS ICY (nombre de canción/artista)
// ==================================================
uint32_t intervaloMetadata = 0;
uint32_t audioRestanteAntesMetadata = 0;
uint16_t metadataRestante = 0;
bool esperandoLongitudMetadata = false;

char textoMetadata[4081];
size_t posicionMetadata = 0;
// ==========================================
// ACCESO SEGURO A LOS TEXTOS DEL OLED
// ==========================================

void guardarTitulo(const String& nuevoTitulo) {

  if (mutexPantalla != nullptr) {
    xSemaphoreTake(mutexPantalla, portMAX_DELAY);
  }

  tituloActual = nuevoTitulo;

  if (mutexPantalla != nullptr) {
    xSemaphoreGive(mutexPantalla);
  }
}

String obtenerTitulo() {

  String copia;

  if (mutexPantalla != nullptr) {
    xSemaphoreTake(mutexPantalla, portMAX_DELAY);
  }

  copia = tituloActual;

  if (mutexPantalla != nullptr) {
    xSemaphoreGive(mutexPantalla);
  }

  return copia;
}
// ==================================================
// FUNCIONES DE PANTALLA
// ==================================================

void mostrarTransicionModo(bool haciaFM) {

  if (!oledOK) return;

  display.clearDisplay();

  if (haciaFM) {

    // TRANSICIÓN WIFI A RADIO FM
    display.drawBitmap(
      0, 0,
      transicionWifiFM,
      128, 64,
      SSD1306_WHITE
    );

  } else {

    // TRANSICIÓN RADIO FM A WIFI
    display.drawBitmap(
      0, 0,
      transicionFMWiFi,
      128, 64,
      SSD1306_WHITE
    );

  }

  mostrarOLED();
}

void imprimirLineaCentrada(const String& texto, int y, uint8_t tamano) {
  display.setTextSize(tamano);
  display.setTextColor(SSD1306_WHITE);

  int16_t x1, y1;
  uint16_t ancho, alto;
  display.getTextBounds(texto.c_str(), 0, y, &x1, &y1, &ancho, &alto);

  int x = (SCREEN_WIDTH - (int)ancho) / 2;
  if (x < 0) x = 0;

  display.setCursor(x, y);
  display.print(texto);
}

void dibujarTituloCancion() {

  display.fillRect(0, 16, 128, 35, SSD1306_BLACK);
    // Evitar que los textos largos salten a otra línea
  display.setTextWrap(false);

  // =================================
  // NOMBRE DE EMISORA - TAMAÑO 2
  // =================================

  String nombreEmisora = emisoras[emisoraActual].nombre;

display.setFont(&RedRose_Bold14pt7b);// Fuente del Nombre de Emisora WiFi
display.setTextSize(1);
display.setTextColor(SSD1306_WHITE);

  int16_t x1, y1;
  uint16_t anchoEmisora, altoEmisora;

  display.getTextBounds(
    nombreEmisora.c_str(),
    0, 16,
    &x1, &y1,
    &anchoEmisora, &altoEmisora
  );

  int posicionEmisora;

  if (anchoEmisora <= 128) {
    posicionEmisora = (128 - anchoEmisora) / 2;
  } else {
    posicionEmisora = desplazamientoEmisora;
  }

display.setCursor(posicionEmisora, 38);
  display.print(nombreEmisora);
  // RESTABLECER LA FUENTE ORIGINAL
display.setFont(NULL);
display.setTextSize(1);

  // =================================

// Fondo blanco para la información de la canción
display.fillRect(0, 46, 128, 18, SSD1306_WHITE);

// Letras negras
display.setTextColor(SSD1306_BLACK);
// Fuente ligeramente más pequeña para la canción
display.setFont(&usuzisemital8pt7b);
display.setTextSize(1);

  // =================================
  // INFORMACIÓN DE CANCIÓN - TAMAÑO 1
  // =================================

  String textoCancion = obtenerTitulo();

  display.setTextSize(1);

  int16_t x2, y2;
  uint16_t anchoCancion, altoCancion;

  display.getTextBounds(
    textoCancion.c_str(),
    0, 40,
    &x2, &y2,
    &anchoCancion, &altoCancion
  );

int posicionCancion;

posicionCancion = desplazamientoCancion;

// Imprimir información de canción
display.setCursor(posicionCancion, 60); //posición en Y
display.print(textoCancion);

// Restablecer fuente original
display.setFont(NULL);
display.setTextSize(1);
}

void actualizarPantalla() {

  if (!oledOK || pantallaPausada) return;

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
    // TEMPORAL - PRUEBA DE EQUILIBRIO DE VOLUMEN
  // Mostrar pantalla dedicada al volumen

  if (pantallaVolumenActiva) {
// Mostrar icono de MUTE cuando el volumen esté en 0
if (volumenGeneral == 0) {

  display.drawBitmap(
  0, 0,
  bocinaMute,
  128, 64,
  SSD1306_WHITE
);

}
// ----------------------------------------
// CENTRAR BOCINA Y BARRAS SEGÚN VOLUMEN
// ----------------------------------------

int desplazamientoX = 0;

if (volumenGeneral > 0) {

  // Extremo derecho del conjunto de barras
  int extremoDerecho = 48 + ((volumenGeneral - 1) * 14) + 8;

  // Ancho total: desde el inicio visible de la bocina
  // hasta el extremo derecho de la última barra
  int anchoConjunto = extremoDerecho - 14;

  // Calcular desplazamiento para centrar todo
  desplazamientoX = (128 - anchoConjunto) / 2 - 14;

} else {

  // Desplazamiento de la bocina y la X en MUTE
  desplazamientoX = 20;
}


// ----------------------------------------
// ICONO GRANDE DE BOCINA
// ----------------------------------------

display.drawBitmap(
  desplazamientoX, 3,
  bocinaGrande,
  128, 64,
  SSD1306_WHITE
);


// ----------------------------------------
// BARRAS INDICADORAS DE VOLUMEN (0 A 5)
// ----------------------------------------

for (uint8_t i = 0; i < volumenGeneral; i++) {

  int alturaBarra = 20 + (i * 5);

  int posicionX = desplazamientoX + 48 + (i * 14);

  int posicionY = 34 - (alturaBarra / 2);

  display.fillRect(
    posicionX,
    posicionY,
    8,
    alturaBarra,
    SSD1306_WHITE
  );
}
// MOSTRAR X GRUESA CUANDO EL VOLUMEN ESTÁ EN MUTE
if (volumenGeneral == 0) {

  display.drawBitmap(
    desplazamientoX, 0,
    equisMute,
    128, 64,
    SSD1306_WHITE
  );

}
  mostrarOLED();

    return;
  }

// ========================================
// NOTIFICACIONES DE EMISORAS FM
// ========================================

if (pantallaNotificacionFM != 0) {

  // Comprobar si ya transcurrió el tiempo de notificación
  if (millis() - inicioNotificacionFM >=
      TIEMPO_NOTIFICACION_FM) {

    pantallaNotificacionFM = 0;

  } else {

    String linea1;
    String linea2;

    if (pantallaNotificacionFM == 1) {

      linea1 = "EMISORA";
      linea2 = "BLOQUEADA";

    } else {

      linea1 = "EMISORAS";
      linea2 = "ACTIVADAS";
    }

    // Utilizar la misma fuente de los nombres WiFi
    display.setFont(&usuzisemital9pt7b);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    // Medir y centrar la primera línea
    int16_t x1, y1;
    uint16_t ancho1, alto1;

    display.getTextBounds(
      linea1.c_str(),
      0, 0,
      &x1, &y1,
      &ancho1, &alto1
    );

    display.setCursor(
      (128 - ancho1) / 2 - x1,
      15
    );

    display.print(linea1);

    // Medir y centrar la segunda línea
    int16_t x2, y2;
    uint16_t ancho2, alto2;

    display.getTextBounds(
      linea2.c_str(),
      0, 0,
      &x2, &y2,
      &ancho2, &alto2
    );

    display.setCursor(
      (128 - ancho2) / 2 - x2,
      60
    );

    display.print(linea2);
// ========================================
// SÍMBOLO DE BLOQUEADO O ACTIVADO
// ========================================

if (pantallaNotificacionFM == 1) {

  //Mostrar bitmap de icono de bloqueo
    display.drawBitmap(
    48, 19,
    blockBitmap,
    26, 25,
    SSD1306_WHITE
  );

} else {

  // Mostrar bitmap de palomita (32 x 32 píxeles)
  display.drawBitmap(
    48, 19,
    palomitaBitmap,
    32, 32,
    SSD1306_WHITE
  );

}

    display.setFont(NULL);
    display.setTextSize(1);

    mostrarOLED();

    return;
  }
}

// ========================================
// PANTALLA RADIO FM
// ========================================

if (modoFM) {

  // LOGO PERSONALIZADO RADIO FM
  display.drawBitmap(
    0, 0,
    logoFM,
    128, 64,
    SSD1306_WHITE
  );

// ICONO DE MUTE
if (volumenGeneral == 0) {

  display.drawBitmap(
    0, 0,
    bocinaMute,
    128, 64,
    SSD1306_WHITE
  );

}
  // =================================
  // INDICADOR DE INTENSIDAD DE SEÑAL FM
  // =================================

  if (lecturaRSSIValida) {

    // Convertir RSSI (0-127) en 0-5 barras
uint8_t nivelRSSI = 0;

if (rssiActual >= 66) {
  nivelRSSI = 5;

} else if (rssiActual >= 60) {
  nivelRSSI = 4;

} else if (rssiActual >= 56) {
  nivelRSSI = 3;

} else if (rssiActual >= 51) {
  nivelRSSI = 2;

} else if (rssiActual >= 45) {
  nivelRSSI = 1;
}

    // Dibujar las cinco barras en la esquina superior derecha
    for (uint8_t i = 0; i < 5; i++) {

      int alturaBarra = 3 + (i * 2);
      int posicionX = 5 + (i * 5);
      int posicionY = 13 - alturaBarra;

      if (i < nivelRSSI) {

        display.fillRect(
          posicionX,
          posicionY,
          3,
          alturaBarra,
          SSD1306_WHITE
        );

      }
    }
  }
  // =================================
  // FRECUENCIA CENTRAL
  // =================================

  uint16_t frecuenciaActual =
    emisorasFM[emisoraFMActual].frecuencia;

String numeroFrecuencia =
    String(frecuenciaActual / 100.0, 1);

String indicadorFM = "FM";

// =================================
// FRECUENCIA CENTRAL
// =================================

// =================================
// MEDIR Y CENTRAR LA FRECUENCIA
// =================================

// Medir número grande
display.setFont(&Aclonica_Regular_30);
display.setTextSize(1);

int16_t xNumero, yNumero;
uint16_t anchoNumero, altoNumero;

display.getTextBounds(
  numeroFrecuencia.c_str(),
  0, 33,
  &xNumero, &yNumero,
  &anchoNumero, &altoNumero
);

// Medir FM con tamaño normal
display.setFont(&FreeSansBold9pt7b);
display.setTextSize(1);

int16_t xFM, yFM;
uint16_t anchoFM, altoFM;

display.getTextBounds(
  indicadorFM.c_str(),
  0, 33,
  &xFM, &yFM,
  &anchoFM, &altoFM
);

// Calcular ancho total entre FM y la Emisora
int anchoTotal = anchoNumero + anchoFM + 7;

// Calcular posición centrada
int bordeIzquierdo = (128 - anchoTotal) / 2;

// Dibujar número grande
display.setFont(&Aclonica_Regular_30);
display.setTextSize(1);

display.setCursor(
  bordeIzquierdo - xNumero,
  42
);

display.print(numeroFrecuencia);

// Dibujar FM pequeño
display.setFont(&FreeSansBold9pt7b);
display.setTextSize(1);

display.setCursor(
  bordeIzquierdo + anchoNumero + 7 - xFM,
  38
);

display.print(indicadorFM);

  // =================================
  // FRANJA INFERIOR CON NOMBRE
  // =================================

  display.setFont(NULL);
  display.fillRect(0, 48, 128, 18, SSD1306_WHITE);

  String nombreEmisora =
    emisorasFM[emisoraFMActual].nombre;

  display.setTextWrap(false);
  display.setFont(&usuzisemital9pt7b);
  display.setTextSize(1);
  display.setTextColor(SSD1306_BLACK);

  int16_t x2, y2;
  uint16_t anchoNombre, altoNombre;

  display.getTextBounds(
    nombreEmisora.c_str(),
    0, 60,
    &x2, &y2,
    &anchoNombre, &altoNombre
  );

  int posicionNombre;

  if (anchoNombre <= 128) {

    // Si el nombre cabe, mantenerlo centrado
    posicionNombre = (128 - anchoNombre) / 2;

  } else {

    // Si es largo, utilizar la posición de la animación
    posicionNombre = desplazamientoNombreFM;

  }

  display.setCursor(posicionNombre, 61);
  display.print(nombreEmisora);

  // RESTABLECER FUENTE ORIGINAL
  display.setFont(NULL);
  display.setTextSize(1);

}
  // ========================================
  // PANTALLA RADIO WIFI
  // ========================================

else {

  // LOGO PERSONALIZADO RADIO WIFI
  display.drawBitmap(
    0, 0,
    logoWiFi,
    128, 64,
    SSD1306_WHITE
  );

if (volumenGeneral == 0) {

  display.drawBitmap(
    0, 0,
    bocinaMute,
    128, 64,
    SSD1306_WHITE
  );

}
    // =================================
    // INDICADOR DE INTENSIDAD WIFI
    // =================================

    if (lecturaRSSIWiFiValida) {

      uint8_t nivelWiFi = 0;

      if (rssiWiFiActual >= -50) {
        nivelWiFi = 5;

      } else if (rssiWiFiActual >= -60) {
        nivelWiFi = 4;

      } else if (rssiWiFiActual >= -70) {
        nivelWiFi = 3;

      } else if (rssiWiFiActual >= -80) {
        nivelWiFi = 2;

      } else if (rssiWiFiActual >= -90) {
        nivelWiFi = 1;
      }

      // Dibujar las cinco barras
      for (uint8_t i = 0; i < 5; i++) {

        int alturaBarra = 3 + (i * 2);
        int posicionX = 5 + (i * 5);
        int posicionY = 13 - alturaBarra;

        if (i < nivelWiFi) {

          display.fillRect(
            posicionX,
            posicionY,
            3,
            alturaBarra,
            SSD1306_WHITE
          );

        }
      }
    }

  dibujarTituloCancion();

  }

  mostrarOLED();
}

void actualizarSoloTitulo() {

  if (!oledOK || pantallaPausada) return;

  // =================================
  // LIMPIAR ZONA DEL NOMBRE
  // =================================

  display.fillRect(0, 13, 128, 38, SSD1306_BLACK);

  display.setTextWrap(false);

  // =================================
  // APLICAR LA MISMA FUENTE
  // QUE UTILIZA dibujarTituloCancion()
  // =================================

  String nombreEmisora = emisoras[emisoraActual].nombre;

  display.setFont(&RedRose_Bold14pt7b);//Fuente 2 del Nombre de Emisora WiFi 
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  int16_t x1, y1;
  uint16_t ancho, alto;

  display.getTextBounds(
    nombreEmisora.c_str(),
    0, 38,
    &x1, &y1,
    &ancho, &alto
  );

  int posicion;

  if (ancho <= 128) {
    posicion = (128 - ancho) / 2;
  } else {
    posicion = desplazamientoEmisora;
  }

  display.setCursor(posicion, 38);
  display.print(nombreEmisora);

  // RESTABLECER FUENTE ORIGINAL

  display.setFont(NULL);
  display.setTextSize(1);

  // =================================
  // TRANSMITIR PÁGINAS 2, 3 Y 4
  // =================================

  uint8_t* buffer = display.getBuffer();

  xSemaphoreTake(mutexI2C, portMAX_DELAY);
  Wire.beginTransmission(0x3C);
  Wire.write(0x00);
  Wire.write(0x21);
  Wire.write(0);
  Wire.write(127);
  Wire.write(0x22);
  Wire.write(2);
  Wire.write(4);
  Wire.endTransmission();

  for (int pagina = 2; pagina <= 4; pagina++) {

    for (int columna = 0; columna < 128; columna += 16) {

      Wire.beginTransmission(0x3C);
      Wire.write(0x40);

      for (int i = 0; i < 16; i++) {

        Wire.write(
          buffer[pagina * 128 + columna + i]
        );
      }

      Wire.endTransmission();
    }
  }
  xSemaphoreGive(mutexI2C);
}
// ==================================================
// ACTUALIZAR DESPLAZAMIENTO DE TEXTOS OLED
// ==================================================

// ==================================================
// CALCULAR POSICIÓN INICIAL DEL NOMBRE DE EMISORA
// ==================================================

int calcularInicioEmisora() {

  String nombre = emisoras[emisoraActual].nombre;

  display.setFont(&RedRose_Bold14pt7b);
  display.setTextSize(1);

  int16_t x1, y1;
  uint16_t ancho, alto;

  display.getTextBounds(
    nombre.c_str(),
    0, 38,
    &x1, &y1,
    &ancho, &alto
  );

  display.setFont(NULL);
  display.setTextSize(1);

  // CENTRAR EL NOMBRE COMPLETO
  return 0;
}


// ==================================================
// ACTUALIZAR DESPLAZAMIENTO DE TEXTOS OLED
// ==================================================

void actualizarDesplazamiento() {
    if (pantallaPausada) return;

// Esperar un segundo después de cualquier movimiento del encoder
if (millis() - ultimoMovimientoEncoder < ESPERA_ANIMACION) {
  return;
}

  if (millis() - ultimoDesplazamiento <
      INTERVALO_DESPLAZAMIENTO) {
    return;
  }

  ultimoDesplazamiento = millis();

  bool actualizar = false;
    // ---------------------------------
  // DETECTAR CAMBIOS EN LA CANCIÓN
  // ---------------------------------

  static String ultimoTituloMostrado = "";

  String cancion = obtenerTitulo();

  if (cancion != ultimoTituloMostrado) {

    ultimoTituloMostrado = cancion;

// Reiniciar el desplazamiento de la canción
desplazamientoCancion = 64;

    // Solicitar actualización inmediata de OLED
    actualizar = true;
  }

// ---------------------------------
// DESPLAZAMIENTO DEL NOMBRE
// ---------------------------------

String nombre = emisoras[emisoraActual].nombre;

display.setFont(&RedRose_Bold14pt7b);
display.setTextSize(1);

int16_t x1, y1;
uint16_t anchoEmisora, altoEmisora;

display.getTextBounds(
  nombre.c_str(),
  0, 38,
  &x1, &y1,
  &anchoEmisora, &altoEmisora
);

if (anchoEmisora > 128) {

  // DESPLAZAR HACIA LA IZQUIERDA
  desplazamientoEmisora--;

  // CUANDO DESAPAREZCA COMPLETAMENTE,
  // VOLVER A ENTRAR DESDE LA DERECHA

  if (desplazamientoEmisora < -(int)anchoEmisora) {

    desplazamientoEmisora = 128;
  }

  actualizar = true;
}

display.setFont(NULL);
display.setTextSize(1);

  // ---------------------------------
  // DESPLAZAMIENTO DE LA CANCIÓN
  // ---------------------------------

display.setFont(&usuzisemital8pt7b);
display.setTextSize(1);

int16_t xCancion, yCancion;
uint16_t anchoCancion, altoCancion;

display.getTextBounds(
  cancion.c_str(),
  0, 58,
  &xCancion, &yCancion,
  &anchoCancion, &altoCancion
);

display.setFont(NULL);
display.setTextSize(1);

  if (anchoCancion > 64) {

    desplazamientoCancion--;

    if (desplazamientoCancion < -anchoCancion) {
      desplazamientoCancion = 128;
    }

    actualizar = true;
  }

  if (actualizar) {
    actualizarPantalla();
  }
}
// ==================================================
// ANIMACIÓN PING-PONG DE NOMBRES RADIO FM
// ==================================================

void actualizarDesplazamientoFM() {

  if (pantallaPausada || pantallaVolumenActiva) return;

  // Esperar un segundo después de cualquier movimiento del encoder
  if (millis() - ultimoMovimientoEncoder < ESPERA_ANIMACION) {
    return;
  }

  // ----------------------------------------
  // CONTROLAR VELOCIDAD DE ANIMACIÓN
  // ----------------------------------------

  if (millis() - ultimoDesplazamientoFM <
      INTERVALO_DESPLAZAMIENTO_FM) {
    return;
  }

  ultimoDesplazamientoFM = millis();

  // ----------------------------------------
  // DETECTAR CAMBIO DE EMISORA
  // ----------------------------------------

  if (ultimaEmisoraAnimadaFM != emisoraFMActual) {

    ultimaEmisoraAnimadaFM = emisoraFMActual;

    desplazamientoNombreFM = 0;

    direccionNombreFM = -1;
  }

  // ----------------------------------------
  // MEDIR EL NOMBRE DE LA EMISORA
  // ----------------------------------------

  String nombre = emisorasFM[emisoraFMActual].nombre;

  display.setFont(&usuzisemital9pt7b);
  display.setTextSize(1);

  int16_t x1, y1;
  uint16_t anchoNombre, altoNombre;

  display.getTextBounds(
    nombre.c_str(),
    0, 60,
    &x1, &y1,
    &anchoNombre, &altoNombre
  );

  // Restablecer fuente
  display.setFont(NULL);
  display.setTextSize(1);

  // ----------------------------------------
  // SI EL NOMBRE CABE, NO ANIMAR
  // ----------------------------------------

  if (anchoNombre <= 128) {
    return;
  }

  // ----------------------------------------
  // CALCULAR LOS EXTREMOS DEL MOVIMIENTO
  // ----------------------------------------

  int posicionIzquierda = 0;

  int posicionDerecha = 128 - anchoNombre;

  // ----------------------------------------
  // MOVER EL NOMBRE
  // ----------------------------------------

  desplazamientoNombreFM += direccionNombreFM;

  // ----------------------------------------
  // CAMBIAR DIRECCIÓN EN LOS EXTREMOS
  // ----------------------------------------

  if (desplazamientoNombreFM <= posicionDerecha) {

    desplazamientoNombreFM = posicionDerecha;

    direccionNombreFM = 1;

  }

  else if (desplazamientoNombreFM >= posicionIzquierda) {

    desplazamientoNombreFM = posicionIzquierda;

    direccionNombreFM = -1;

  }

  // ----------------------------------------
  // ACTUALIZAR PANTALLA
  // ----------------------------------------

  actualizarPantalla();
}

// ==================================================
// INICIAR WIFI SIN ESPERAR LA CONEXIÓN
// ==================================================

void iniciarWiFi() {

  WiFi.mode(WIFI_STA);

  // Permitir reconexión automática
  WiFi.setAutoReconnect(true);

  // Iniciar conexión sin esperar a que termine
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  wifiOK = false;

  Serial.println("WiFi iniciado en segundo plano.");
}

// ==================================================
// INICIALIZAR VS1053
// ==================================================
bool iniciarVS1053() {

  SPI.begin(
    VS1053_SCK,
    VS1053_MISO,
    VS1053_MOSI,
    VS1053_CS
  );

  if (!musicPlayer.begin()) {

    vs1053OK = false;
    return false;
  }

  pinMode(VS1053_DREQ, INPUT);

  vs1053OK = true;
    // ACTIVAR BAJOS DEL MÓDULO MP3 VS1053
  musicPlayer.sciWrite(VS1053_REG_BASS, 0x0048);

musicPlayer.setVolume(
  obtenerVolumenWiFi(),
  obtenerVolumenWiFi()
);

  return true;
}

// ==================================================
// REINICIAR BUFFER Y ESTADO DE METADATOS
// ==================================================
void reiniciarBufferAudio() {
  bufferEscritura = 0;
  bufferLectura = 0;
  bytesEnBuffer = 0;

  intervaloMetadata = 0;
  audioRestanteAntesMetadata = 0;
  metadataRestante = 0;
  esperandoLongitudMetadata = false;
  posicionMetadata = 0;
  textoMetadata[0] = '\0';

  guardarTitulo("Esperando informacion");

}

// ==================================================
// PROCESAR BLOQUE DE METADATOS ICY
// ==================================================
void procesarMetadata() {
  textoMetadata[posicionMetadata] = '\0';

  char* inicio = strstr(textoMetadata, "StreamTitle='");
  char comillaFinal = '\'';

  if (inicio == nullptr) {
    inicio = strstr(textoMetadata, "StreamTitle=\"");
    comillaFinal = '"';
  }

  if (inicio != nullptr) {
    inicio += 13;

    char* fin = strchr(inicio, comillaFinal);
    if (fin != nullptr) {
      *fin = '\0';

      String nuevoTitulo = String(inicio);
      nuevoTitulo.trim();

      if (nuevoTitulo.length() > 0) {
    guardarTitulo(nuevoTitulo);
      }
    }
  }

  posicionMetadata = 0;
}

// ==================================================
// RECIBIR AUDIO Y SEPARAR METADATOS ICY
// ==================================================
void recibirAudio() {
  if (!streamOK || stream == nullptr) return;

  size_t espacioDisponible = BUFFER_SIZE - bytesEnBuffer;
  if (espacioDisponible == 0) return;

  int disponibles = stream->available();
  if (disponibles <= 0) return;

  size_t cantidadLeer = (size_t)disponibles;
  if (cantidadLeer > sizeof(bufferRed)) {
    cantidadLeer = sizeof(bufferRed);
  }
  if (cantidadLeer > espacioDisponible) {
    cantidadLeer = espacioDisponible;
  }

  int recibidos = stream->read(bufferRed, cantidadLeer);
  if (recibidos <= 0) return;

  for (int i = 0; i < recibidos; i++) {
    uint8_t dato = bufferRed[i];

    if (intervaloMetadata == 0) {
      // La emisora no anunció metadatos ICY: todo es audio.
      bufferAudio[bufferEscritura] = dato;
      bufferEscritura = (bufferEscritura + 1) % BUFFER_SIZE;
      bytesEnBuffer++;
      continue;
    }

    if (metadataRestante > 0) {
      if (posicionMetadata < sizeof(textoMetadata) - 1) {
        textoMetadata[posicionMetadata++] = (char)dato;
      }

      metadataRestante--;

      if (metadataRestante == 0) {
        procesarMetadata();
        audioRestanteAntesMetadata = intervaloMetadata;
      }
      continue;
    }

    if (esperandoLongitudMetadata) {
      metadataRestante = (uint16_t)dato * 16;
      esperandoLongitudMetadata = false;

      if (metadataRestante == 0) {
        audioRestanteAntesMetadata = intervaloMetadata;
      } else {
        posicionMetadata = 0;
      }
      continue;
    }

    // Este byte pertenece al audio.
    bufferAudio[bufferEscritura] = dato;
    bufferEscritura = (bufferEscritura + 1) % BUFFER_SIZE;
    bytesEnBuffer++;

    if (audioRestanteAntesMetadata > 0) {
      audioRestanteAntesMetadata--;
    }

    if (audioRestanteAntesMetadata == 0) {
      esperandoLongitudMetadata = true;
    }
  }
}

// ==================================================
// ENVIAR AUDIO AL VS1053 EN BLOQUES DE 32 BYTES
// ==================================================
void enviarAudio() {
  if (!vs1053OK) return;

  while (musicPlayer.readyForData() &&
         bytesEnBuffer >= sizeof(audioBuffer)) {

    for (size_t i = 0; i < sizeof(audioBuffer); i++) {
      audioBuffer[i] = bufferAudio[bufferLectura];
      bufferLectura = (bufferLectura + 1) % BUFFER_SIZE;
    }

    bytesEnBuffer -= sizeof(audioBuffer);
    musicPlayer.playData(audioBuffer, sizeof(audioBuffer));
  }
}

// ==================================================
// CONECTAR A UNA EMISORA
// Ejecutada exclusivamente desde tareaRadio()
// ==================================================

bool conectarEmisora(size_t indice, bool mute) {

  streamOK = false;
  stream = nullptr;

  http.end();
  plainClient.stop();
  secureClient.stop();

  reiniciarBufferAudio();

  estadoRadio = "CONECTANDO";

  const char* url = emisoras[indice].url;

  String direccion(url);

  bool inicioCorrecto = false;

  if (direccion.startsWith("https://")) {

    secureClient.setInsecure();

    inicioCorrecto = http.begin(
      secureClient,
      direccion
    );

  } else if (direccion.startsWith("http://")) {

    inicioCorrecto = http.begin(
      plainClient,
      direccion
    );
  }

  if (!inicioCorrecto) {

    estadoRadio = "ERROR URL";

    guardarTitulo("No se pudo abrir la direccion");

    return false;
  }

http.setTimeout(15000);
http.useHTTP10(true);

// Seguir las redirecciones del servidor de streaming
http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);

  const char* encabezados[] = {
    "icy-metaint",
    "icy-name",
    "icy-br",
    "Content-Type"
  };

  http.collectHeaders(encabezados, 4);

  http.addHeader("Icy-MetaData", "1");

  int codigo = http.GET();

  if (codigo != HTTP_CODE_OK) {

    http.end();

    estadoRadio = "ERROR CONEXION";

    guardarTitulo("Emisora no disponible");

    return false;
  }

  stream = http.getStreamPtr();

  if (stream == nullptr) {

    http.end();

    estadoRadio = "ERROR STREAM";

    guardarTitulo("Flujo no disponible");

    return false;
  }

  String valorMeta = http.header("icy-metaint");

  intervaloMetadata = (uint32_t)valorMeta.toInt();

  audioRestanteAntesMetadata = intervaloMetadata;

  streamOK = true;

  estadoRadio = "REPRODUCIENDO";

  if (intervaloMetadata > 0) {

    guardarTitulo("Esperando informacion");

  } else {

    guardarTitulo("Informacion no disponible");
  }

  // ----------------------------------------
  // APLICAR VOLUMEN
  // ----------------------------------------

if (mute) {

  musicPlayer.setVolume(254, 254);

} else {

  musicPlayer.setVolume(
    obtenerVolumenWiFi(),
    obtenerVolumenWiFi()
  );
}

  return true;
}
// ==================================================
// BUSCAR EMISORA FM
// ==================================================

void buscarEmisoraFM(int direccion) {

  if (colaRadio == nullptr) return;
  if (TOTAL_EMISORAS_FM == 0) return;

  // ----------------------------------------
  // BUSCAR LA SIGUIENTE EMISORA DISPONIBLE
  // ----------------------------------------

  size_t candidato = emisoraFMActual;
  bool encontrada = false;

  for (size_t i = 0; i < TOTAL_EMISORAS_FM; i++) {

    // Avanzar
    if (direccion > 0) {

      candidato++;

      if (candidato >= TOTAL_EMISORAS_FM) {
        candidato = 0;
      }

    }

    // Retroceder
    else {

      if (candidato == 0) {
        candidato = TOTAL_EMISORAS_FM - 1;
      } else {
        candidato--;
      }
    }

    // Comprobar si la emisora está disponible
    if (emisorasFMBloqueadas[candidato] == 0) {

      encontrada = true;
      break;

    }
  }

  // ----------------------------------------
  // SI TODAS ESTÁN BLOQUEADAS
  // ----------------------------------------

  if (!encontrada) {

    Serial.println("No hay emisoras FM disponibles.");
    return;

  }

  // ----------------------------------------
  // ACTUALIZAR SELECCIÓN
  // ----------------------------------------

  emisoraFMActual = candidato;

  // ----------------------------------------
  // ENVIAR FRECUENCIA A LA TAREA DE RADIO
  // ----------------------------------------

  ComandoRadio comando;

  comando.tipo = COMANDO_CAMBIAR_EMISORA_FM;
  comando.valor = (int)emisoraFMActual;

  if (xQueueSend(colaRadio, &comando, 0) != pdTRUE) {

    Serial.println("ERROR: No se pudo enviar el cambio de emisora FM.");

  }
}
// ==================================================
// CAMBIAR DE EMISORA
// ==================================================
void cambiarEmisora(int direccion) {

  // ----------------------------------------
  // ACTUALIZAR SELECCIÓN
  // ----------------------------------------

  if (direccion > 0) {

    emisoraActual++;

    if (emisoraActual >= TOTAL_EMISORAS) {
      emisoraActual = 0;
    }

  } else {

    if (emisoraActual == 0) {
      emisoraActual = TOTAL_EMISORAS - 1;
    } else {
      emisoraActual--;
    }

  }

// ----------------------------------------
// REINICIAR DESPLAZAMIENTO
// ----------------------------------------

// Registrar el momento del último giro
ultimoGiroEncoder = millis();

// Calcular la posición inicial de las primeras palabras
desplazamientoEmisora = calcularInicioEmisora();

desplazamientoCancion = 64;

ultimoDesplazamiento = millis();

  guardarTitulo("Conectando...");

// ----------------------------------------
// ACTUALIZAR SOLAMENTE EL NOMBRE DE EMISORA
// ----------------------------------------

actualizarSoloTitulo();

  // ----------------------------------------
  // SOLICITAR CAMBIO A LA TAREA DE RADIO
  // ----------------------------------------

if (colaRadio != nullptr) {

  ComandoRadio comando;

  comando.tipo = COMANDO_CAMBIAR_EMISORA;

  comando.valor = (int)emisoraActual;

  if (xQueueSend(colaRadio, &comando, 0) != pdTRUE) {

    ComandoRadio comandoAntiguo;

    xQueueReceive(
      colaRadio,
      &comandoAntiguo,
      0
    );

    xQueueSend(
      colaRadio,
      &comando,
      0
    );
  }
}
}

// ==================================================
// MUTE
// ==================================================
// ==================================================
// MUTE
// ==================================================

void alternarMute() {

  muteActivo = !muteActivo;

  actualizarPantalla();

  if (colaRadio != nullptr) {

    ComandoRadio comando;

    comando.tipo = COMANDO_ALTERNAR_MUTE;

    comando.valor = muteActivo ? 1 : 0;

    xQueueSend(
      colaRadio,
      &comando,
      0
    );
  }
}
// ==========================================
// LEER BOTÓN DE CAMBIO DE MODO
// ==========================================

void leerBotonModo() {

  bool lectura = digitalRead(BOTON_MODO);

  // Detectar cualquier cambio eléctrico
  if (lectura != lecturaAnteriorModo) {

    lecturaAnteriorModo = lectura;

    ultimoCambioModo = millis();
  }

  // Esperar a que la lectura se estabilice
  if (millis() - ultimoCambioModo >= ANTIRREBOTE_MODO) {

    if (lectura != estadoEstableModo) {

      estadoEstableModo = lectura;

      // Detectar únicamente la pulsación
      if (estadoEstableModo == LOW) {

        // Calcular el siguiente modo
        bool nuevoModoFM = !modoFM;

        // Preparar el comando
        ComandoRadio comando;

        comando.tipo = COMANDO_CAMBIAR_MODO;
        comando.valor = nuevoModoFM ? 1 : 0;

        // Comprobar que la cola de radio existe
        if (colaRadio != nullptr) {

          // Detener las actualizaciones normales del OLED
          pantallaPausada = true;

          // Dibujar el mensaje de transición
          mostrarTransicionModo(nuevoModoFM);

          // Iniciar el temporizador visual de 1,5 segundos
          transicionVisualActiva = true;
          inicioTransicionVisual = millis();

          // Enviar inmediatamente la orden de cambio de modo
          if (xQueueSend(colaRadio, &comando, 0) == pdTRUE) {

            modoFM = nuevoModoFM;

          } else {

            // Si no se pudo enviar la orden, recuperar la pantalla
            transicionVisualActiva = false;
            pantallaPausada = false;
            pantallaPendienteActualizar = true;

          }
        }
      }
    }
  }
}
// ==================================================
// LEER BOTONES DE VOLUMEN
// ==================================================

void leerBotonesVolumen() {

  // Estados actuales de ambos botones
  bool lecturaMas = digitalRead(BOTON_VOLUMEN_MAS);
  bool lecturaMenos = digitalRead(BOTON_VOLUMEN_MENOS);

  // Variables independientes para el antirrebote
  static bool lecturaAnteriorMas = HIGH;
  static bool lecturaAnteriorMenos = HIGH;

  static bool estadoEstableMas = HIGH;
  static bool estadoEstableMenos = HIGH;

  static unsigned long ultimoCambio = 0;

  static bool inicializado = false;

  // Inicializar estados la primera vez
  if (!inicializado) {

    lecturaAnteriorMas = lecturaMas;
    lecturaAnteriorMenos = lecturaMenos;

    estadoEstableMas = lecturaMas;
    estadoEstableMenos = lecturaMenos;

    ultimoCambio = millis();

    inicializado = true;
  }

  // Detectar cambios eléctricos
  if (lecturaMas != lecturaAnteriorMas ||
      lecturaMenos != lecturaAnteriorMenos) {

    lecturaAnteriorMas = lecturaMas;
    lecturaAnteriorMenos = lecturaMenos;

    ultimoCambio = millis();
  }

  // Esperar a que ambos botones se estabilicen
  if (millis() - ultimoCambio >= 35) {

    // Comprobar si cambió alguno de los estados
    if (lecturaMas != estadoEstableMas ||
        lecturaMenos != estadoEstableMenos) {

      bool nuevoMas = lecturaMas;
      bool nuevoMenos = lecturaMenos;

      // Guardar los nuevos estados
      bool pulsacionMas =
        (estadoEstableMas == HIGH && nuevoMas == LOW);

      bool pulsacionMenos =
        (estadoEstableMenos == HIGH && nuevoMenos == LOW);

      estadoEstableMas = nuevoMas;
      estadoEstableMenos = nuevoMenos;

      // Ignorar pulsaciones simultáneas
      if (nuevoMas == LOW && nuevoMenos == LOW) {
        return;
      }

      // Preparar el comando de volumen
      if (colaRadio != nullptr) {

        ComandoRadio comando;

        comando.tipo = COMANDO_AJUSTAR_VOLUMEN;

        if (pulsacionMas && nuevoMenos == HIGH) {

          comando.valor = 1;

          xQueueSend(colaRadio, &comando, 0);

        } else if (pulsacionMenos && nuevoMas == HIGH) {

          comando.valor = -1;

          xQueueSend(colaRadio, &comando, 0);
        }
      }
    }
  }
}
// ==================================================
// DETECTAR COMBINACIONES ESPECIALES FM
// ==================================================

bool leerCombinacionEspecialFM() {

  static unsigned long inicioCombinacion = 0;
  static bool combinacionEjecutada = false;

  bool botonModo = digitalRead(BOTON_MODO) == LOW;
  bool botonMas = digitalRead(BOTON_VOLUMEN_MAS) == LOW;
  bool botonMenos = digitalRead(BOTON_VOLUMEN_MENOS) == LOW;

  bool bloquearEmisora = botonModo && botonMenos;
  bool restaurarEmisoras = botonModo && botonMas;

  bool combinacionActiva =
    modoFM && (bloquearEmisora || restaurarEmisoras);

  // Si ya no existe una combinación, reiniciar el temporizador
  if (!combinacionActiva) {

    inicioCombinacion = 0;
    combinacionEjecutada = false;

    return false;
  }

  // Registrar el inicio de la combinación
  if (inicioCombinacion == 0) {
    inicioCombinacion = millis();
  }

  // Esperar tres segundos
  if (!combinacionEjecutada &&
      millis() - inicioCombinacion >= 3000) {

if (bloquearEmisora) {

  Serial.println("COMBINACION: BLOQUEAR EMISORA FM");

  if (colaRadio != nullptr) {

    ComandoRadio comando;
    comando.tipo = COMANDO_BLOQUEAR_EMISORA_FM;
    comando.valor = (int)emisoraFMActual;

    xQueueSend(colaRadio, &comando, 0);
  }
}

if (restaurarEmisoras) {

  Serial.println("COMBINACION: RESTAURAR EMISORAS FM");

  if (colaRadio != nullptr) {

    ComandoRadio comando;
    comando.tipo = COMANDO_RESTAURAR_EMISORAS_FM;
    comando.valor = 0;

    xQueueSend(colaRadio, &comando, 0);
  }
}

    combinacionEjecutada = true;
  }

  return true;
}
// ==================================================
// LEER ENCODER KY-040
// ==================================================
void leerEncoder() {
  int clk = digitalRead(ENCODER_CLK);
  int dt = digitalRead(ENCODER_DT);
  int estadoActual = (clk << 1) | dt;
    // Registrar cualquier transición del encoder
  if (estadoActual != estadoAnteriorEncoder) {
    ultimoMovimientoEncoder = millis();
  }

  int indice = (estadoAnteriorEncoder << 2) | estadoActual;
  acumuladorEncoder += tablaEncoder[indice];
  estadoAnteriorEncoder = estadoActual;

if (acumuladorEncoder >= 4) {

  acumuladorEncoder = 0;

  if (modoFM) {
    buscarEmisoraFM(1);
  } else {
    cambiarEmisora(1);
  }

} else if (acumuladorEncoder <= -4) {

  acumuladorEncoder = 0;

  if (modoFM) {
    buscarEmisoraFM(-1);
  } else {
    cambiarEmisora(-1);
  }
}
}

// ==================================================
// SETUP
// ==================================================
void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  if (SPIFFS.begin(false)) {
  spiffsOK = true;
  Serial.println("SPIFFS iniciado correctamente.");
} else {
  spiffsOK = false;
  Serial.println("ERROR: No se pudo iniciar SPIFFS.");
}
    // Inicializar memoria permanente de emisoras FM
  preferenciasFM.begin("olgaFM", false);

  // Recuperar la lista de emisoras bloqueadas
  cargarBloqueosFM();

if (display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
  oledOK = true;
  display.setTextWrap(false);

  // ========================================
  // ANIMACIÓN DE INICIO OLGA RADIO
  // ========================================

  // Desplazar jipoteBitmap desde abajo hacia arriba

  for (int16_t posicionY = 14; posicionY >= -100; posicionY -= 2) {

    display.clearDisplay();

display.drawBitmap(
  0, posicionY,
  jipoteBitmap,
  128, 192,
  SSD1306_WHITE
);

// Mantener apagadas las primeras 10 líneas
display.fillRect(0, 0, 128, 16, SSD1306_BLACK);
// Escribir RADIO en la franja superior
display.setFont(&usuzisemital8pt7b);// FUENTE RADIO JIPOTE
display.setTextSize(1);
display.setTextColor(SSD1306_WHITE);

// Centrar horizontalmente la palabra
int16_t x1, y1;
uint16_t ancho, alto;

display.getTextBounds("RADIO JIPOTE", 0, 13, &x1, &y1, &ancho, &alto);

display.setCursor((128 - ancho) / 2, 13);
display.print("RADIO JIPOTE");

// Restablecer fuente
display.setFont(NULL);
display.setTextSize(1);

display.display();

    delay(3);
  }
    // Mantener la imagen visible durante 2 segundos
  delay(3000);

}

  pinMode(ENCODER_CLK, INPUT_PULLUP);
  pinMode(ENCODER_DT, INPUT_PULLUP);
  pinMode(ENCODER_SW, INPUT_PULLUP);
  pinMode(BOTON_MODO, INPUT_PULLUP);
  // Botones de volumen
pinMode(BOTON_VOLUMEN_MAS, INPUT_PULLUP);
pinMode(BOTON_VOLUMEN_MENOS, INPUT_PULLUP);

lecturaAnteriorModo = digitalRead(BOTON_MODO);
estadoEstableModo = lecturaAnteriorModo;
ultimoCambioModo = millis();

  estadoAnteriorEncoder =
    (digitalRead(ENCODER_CLK) << 1) | digitalRead(ENCODER_DT);

  lecturaAnteriorBoton = digitalRead(ENCODER_SW);
  estadoAnteriorBoton = lecturaAnteriorBoton;
  ultimoCambioBoton = millis();

// ==========================================
// CREAR COLA DE COMUNICACIÓN
// ==========================================

colaRadio = xQueueCreate(
  5,
  sizeof(ComandoRadio)
);
mutexPantalla = xSemaphoreCreateMutex();
mutexI2C = xSemaphoreCreateMutex();

if (mutexPantalla == nullptr || mutexI2C == nullptr) {
  estadoRadio = "ERROR MUTEX";
  actualizarPantalla();
  return;
}

if (colaRadio == nullptr) {
  estadoRadio = "ERROR COLA";
  actualizarPantalla();
  return;
}

// ==========================================
// INICIAR TAREA INDEPENDIENTE DE RADIO
// ==========================================

BaseType_t resultadoTarea = xTaskCreatePinnedToCore(
  tareaRadio,
  "TareaRadio",
  8192,
  nullptr,
  1,
  &tareaRadioHandle,
  0
);

if (resultadoTarea != pdPASS) {

  estadoRadio = "ERROR TAREA";
  actualizarPantalla();

  vQueueDelete(colaRadio);
  colaRadio = nullptr;

  return;
}
}

// ==================================================
// LOOP
// ==================================================
// ==================================================
// LOOP PRINCIPAL
// Control de encoder y OLED
// ==================================================

void loop() {

  // Esperar a que termine la inicialización de la radio
  if (!inicializacionTerminada) {
    delay(1);
    return;
  }

  leerEncoder();

  // Detectar primero las combinaciones especiales
  bool combinacionActiva = leerCombinacionEspecialFM();

  // Ejecutar controles normales solamente si
  // no hay una combinación especial presionada
  if (!combinacionActiva) {

    leerBotonModo();

    leerBotonesVolumen();
  }
    // TEMPORAL - PRUEBA DE EQUILIBRIO DE VOLUMEN
  // Regresar a la pantalla normal después del tiempo establecido

  if (pantallaVolumenActiva &&
      millis() - ultimoCambioVolumenPantalla >= TIEMPO_PANTALLA_VOLUMEN) {

    pantallaVolumenActiva = false;
    pantallaPendienteActualizar = true;
  }
  // ========================================
// FINALIZAR NOTIFICACIÓN DE EMISORAS FM
// ========================================

if (pantallaNotificacionFM != 0 &&
    millis() - inicioNotificacionFM >= TIEMPO_NOTIFICACION_FM) {

  pantallaNotificacionFM = 0;
  pantallaPendienteActualizar = true;
}
// Finalizar la animación de transición después de 1,5 segundos
if (transicionVisualActiva &&
    millis() - inicioTransicionVisual >= 1500) {

  transicionVisualActiva = false;
  pantallaPausada = false;
  pantallaPendienteActualizar = true;
}
  // Actualizar OLED cuando termine el cambio de modo
  if (pantallaPendienteActualizar && !pantallaPausada) {

    pantallaPendienteActualizar = false;

    actualizarPantalla();
  }

// Animar los textos según el modo de radio

if (!modoFM) {

  actualizarDesplazamiento();

} else {

  actualizarDesplazamientoFM();

}

  delay(1);
}
void reproducirSonidoTransicion() {

  if (!spiffsOK || !vs1053OK) {
    Serial.println("ERROR: SPIFFS o VS1053 no están disponibles.");
    return;
  }

  File archivo = SPIFFS.open(ARCHIVO_TRANSICION, "r");

  if (!archivo) {
    Serial.println("ERROR: No se pudo abrir cambio.mp3.");
    return;
  }

  Serial.println("Reproduciendo sonido de transición...");

  uint8_t bufferMP3[32];

  // ========================================
  // ENVIAR EL CONTENIDO DEL ARCHIVO MP3
  // ========================================

  while (archivo.available()) {

    unsigned long inicioEspera = millis();

    while (!musicPlayer.readyForData()) {

      if (millis() - inicioEspera >= 2000) {
        Serial.println("ERROR: Tiempo de espera agotado al enviar MP3.");
        archivo.close();
        return;
      }

      vTaskDelay(pdMS_TO_TICKS(1));
    }

    int bytesLeidos = archivo.read(bufferMP3, sizeof(bufferMP3));

    if (bytesLeidos > 0) {
      musicPlayer.playData(bufferMP3, bytesLeidos);
    }
  }

  archivo.close();

  // ========================================
  // OBTENER EL BYTE DE RELLENO DEL VS1053
  // ========================================

  musicPlayer.sciWrite(0x07, 0x1E06);

  uint8_t endFillByte =
    musicPlayer.sciRead(0x06) & 0xFF;

  uint8_t bufferRelleno[32];

  for (int i = 0; i < 32; i++) {
    bufferRelleno[i] = endFillByte;
  }

  // ========================================
  // ACTIVAR LA FINALIZACIÓN DEL MP3
  // ========================================

  uint16_t modoVS1053 = musicPlayer.sciRead(0x00);

  musicPlayer.sciWrite(
    0x00,
    modoVS1053 | 0x0008
  );

  // ========================================
  // ESPERAR HASTA QUE TERMINE LA DECODIFICACIÓN
  // ========================================

  unsigned long inicioFinalizacion = millis();

  while (millis() - inicioFinalizacion < 3000) {

    if (musicPlayer.readyForData()) {

      // Enviar bytes de relleno para completar
      // la finalización controlada del MP3.
      musicPlayer.playData(bufferRelleno, 32);

      // Comprobar si el VS1053 ya terminó.
      modoVS1053 = musicPlayer.sciRead(0x00);

      if (!(modoVS1053 & 0x0008)) {

        Serial.println("Sonido de transición finalizado.");
        return;
      }

    } else {

      vTaskDelay(pdMS_TO_TICKS(1));
    }
  }

  Serial.println(
    "ADVERTENCIA: El VS1053 no confirmó el final del MP3."
  );
}