// ------ ESP32 heart rate -> glitchbending ------
//
// reads the Pulse Sensor using the official PulseSensor Playground library
// (Arduino IDE: Tools > Manage Libraries > "PulseSensor Playground"),
// and sends the BPM to the computer over USB (serial) so glitchbending_opengl.c++ can use it.
//
// what it sends:
//   BPM 72                       -> every heartbeat
//   NOBEAT                       -> no beats for 3 seconds (finger off the sensor)
//   WAITING raw=512              -> once a second while waiting for beats, so you can
//                                   see it's alive + check the wiring
//     raw = what the sensor pin reads (0 - 1023).
//           about 400 - 600 with nothing touching it = wired right
//           stuck at 0 or 1023 = the S wire isn't connected properly
//
// ---- board: regular ESP32 (ESP32-WROOM-32 dev board) ----
// arduino IDE, Tools menu:
//   Board:  "ESP32 Dev Module"   (the Espressif "esp32" one, not "Arduino ESP32 Boards")
//   Port:   the COM port that shows up when you plug it in
// if uploading is stuck on "Connecting...": hold BOOT until it starts writing
//
// ---- wiring ----
//   Pulse Sensor  +  (red)    -> ESP32 3V3   (NOT 5V / VIN: the pins can only read up to 3.3V)
//   Pulse Sensor  -  (black)  -> ESP32 GND
//   Pulse Sensor  S  (purple) -> ESP32 VP     (= GPIO 36, an analog-input-only pin)
//
// ---- debugging ----
// set PLOT_RAW to true and open Tools > Serial Plotter (115200 baud) to see the raw wave.
// you should see a clear bump for every heartbeat. (turn it back to false for glitchbending)

#include <PulseSensorPlayground.h>

const int  SENSOR_PIN = 36;  // VP = GPIO 36
const bool PLOT_RAW   = false;

// the signal sits around 512 with nothing touching the sensor.
// a beat is counted when it rises above this. if beats are missed, lower it a bit (e.g. 530);
// if it counts beats with no finger on it, raise it (e.g. 600).
// (once beats are found, the library adjusts it automatically to fit your pulse)
const int THRESHOLD = 550;

const unsigned long NO_BEAT_MS = 3000;   // no beat for this long -> finger is probably off

PulseSensorPlayground pulseSensor;

unsigned long lastBeat   = 0;
unsigned long lastStatus = 0;
bool fingerOn = false;

void setup()
{
  Serial.begin(115200);


  // the library is built around 10-bit readings (0 - 1023, like an Arduino Uno).
  // the ESP32 reads 12-bit (0 - 4095) by default, so switch it to 10-bit to match
  analogReadResolution(10);
  analogSetAttenuation(ADC_11db);   // read the full 0 - 3.3V range

  pulseSensor.analogInput(SENSOR_PIN);
  pulseSensor.setThreshold(THRESHOLD);

  if (!pulseSensor.begin())
  {
    // begin() starts a hardware timer that reads the sensor 500 times a second.
    // if that fails, nothing else will work
    while (true)
    {
      Serial.println("ERROR pulse sensor timer failed to start");
      delay(1000);
    }
  }
}

void loop()
{
  unsigned long now = millis();

  if (PLOT_RAW)
  {
    Serial.println(pulseSensor.getLatestSample());
    delay(10);
    return;
  }

  if (pulseSensor.sawStartOfBeat())
  {
    lastBeat = now;
    fingerOn = true;
    Serial.print("BPM ");
    Serial.println(pulseSensor.getBeatsPerMinute());
  }

  // no beats for a while -> finger off
  if (fingerOn && now - lastBeat > NO_BEAT_MS)
  {
    fingerOn = false;
    Serial.println("NOBEAT");
  }

  // still alive: once a second while no beats are coming in
  if (!fingerOn && now - lastStatus > 1000)
  {
    lastStatus = now;
    Serial.print("WAITING raw=");
    Serial.println(pulseSensor.getLatestSample());
  }

  delay(20);
}
