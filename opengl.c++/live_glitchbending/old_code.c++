// OLD CODE - not built or used anymore.
// ESP32 finger pulse sensor over USB serial, removed from glitchbending_opengl.c++
// on 2026-12-07 (replaced by the Pulsoid watch). kept here for reference.
// the matching Arduino sketch is in esp32_pulse/esp32_pulse.ino
//
// to bring it back: paste the HeartSensor class into glitchbending_opengl.c++
// (after #include <windows.h>), make a "HeartSensor sensor;" in main and call
// sensor.update() every frame; use sensor.bpm while sensor.connected && sensor.fingerOn.

// -------- heart rate sensor (ESP32 over USB) ------
// the ESP32 (esp32_pulse/esp32_pulse.ino) sends a line like "BPM 72" every heartbeat,
// and "NOBEAT" when there's no finger on the sensor.
// this reads those lines without ever pausing the animation.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

// which port the ESP32 is on. "" = find it automatically.
// if it picks the wrong one, put the port from Arduino IDE (Tools > Port) here, e.g. "COM5"
const string SENSOR_PORT = "";

class HeartSensor
{
public:
    bool  connected = false;
    bool  fingerOn  = false;   // true while beats are coming in
    float bpm       = 0.0f;    // latest bpm from the sensor
    string portName;

    // call once per frame
    void update()
    {
        if (!connected)
        {
            // try to (re)connect every 2 seconds, so the ESP32 can be plugged in while running
            if (glfwGetTime() - lastTry > 2.0) { lastTry = glfwGetTime(); connect(); }
            return;
        }

        char buf[256];
        DWORD got = 0;
        // returns straight away with whatever has arrived (maybe nothing)
        while (true)
        {
            if (!ReadFile(port, buf, sizeof(buf), &got, NULL))
            {
                cout << "Heart sensor disconnected (" << portName << ")" << endl;
                close();
                return;
            }
            if (got == 0) break;
            for (DWORD i = 0; i < got; i++)
            {
                if (buf[i] == '\n') { handleLine(line); line.clear(); }
                else if (buf[i] != '\r' && line.size() < 64) line += buf[i];
            }
        }
    }

    ~HeartSensor() { close(); }

private:
    HANDLE port = INVALID_HANDLE_VALUE;
    double lastTry = -10.0;
    string line;

    void handleLine(const string& l)
    {
        if (l.rfind("BPM ", 0) == 0)
        {
            float v = (float)atof(l.c_str() + 4);
            if (v >= 30.0f && v <= 220.0f) { bpm = v; fingerOn = true; }
        }
        else if (l == "NOBEAT")
            fingerOn = false;
    }

    // windows keeps a list of serial ports in the registry. usb-serial chips used on
    // ESP32 boards (CP210x = "Silab", CH340 = "CH34", others = "USBSER") show up there
    static vector<string> findPorts()
    {
        vector<string> found, preferred;
        HKEY key;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DEVICEMAP\\SERIALCOMM", 0, KEY_READ, &key) != ERROR_SUCCESS)
            return found;
        for (DWORD i = 0; ; i++)
        {
            char name[256], value[64];
            DWORD nameLen = sizeof(name), valueLen = sizeof(value), type;
            if (RegEnumValueA(key, i, name, &nameLen, NULL, &type, (BYTE*)value, &valueLen) != ERROR_SUCCESS) break;
            string device = name, com = value;
            if (device.find("Silab") != string::npos || device.find("CH34") != string::npos ||
                device.find("USBSER") != string::npos || device.find("VCP") != string::npos)
                preferred.push_back(com);
            else
                found.push_back(com);
        }
        RegCloseKey(key);
        preferred.insert(preferred.end(), found.begin(), found.end());
        return preferred;
    }

    void connect()
    {
        vector<string> ports = SENSOR_PORT.empty() ? findPorts() : vector<string>{ SENSOR_PORT };
        for (const string& name : ports)
        {
            string path = "\\\\.\\" + name;   // needed for COM10 and up
            HANDLE h = CreateFileA(path.c_str(), GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
            if (h == INVALID_HANDLE_VALUE) continue;

            DCB dcb = {};
            dcb.DCBlength = sizeof(dcb);
            GetCommState(h, &dcb);
            dcb.BaudRate = 115200;        // must match Serial.begin() in the ESP32 sketch
            dcb.ByteSize = 8;
            dcb.Parity   = NOPARITY;
            dcb.StopBits = ONESTOPBIT;
            // don't touch these lines: on ESP32 boards they're wired to reset / boot mode
            dcb.fDtrControl = DTR_CONTROL_DISABLE;
            dcb.fRtsControl = RTS_CONTROL_DISABLE;
            SetCommState(h, &dcb);

            // "return immediately with whatever is there" so the animation never waits
            COMMTIMEOUTS t = {};
            t.ReadIntervalTimeout = MAXDWORD;
            SetCommTimeouts(h, &t);

            port = h;
            portName = name;
            connected = true;
            cout << "Heart sensor connected on " << name << endl;
            return;
        }
    }

    void close()
    {
        if (port != INVALID_HANDLE_VALUE) CloseHandle(port);
        port = INVALID_HANDLE_VALUE;
        connected = false;
        fingerOn = false;
    }
};
