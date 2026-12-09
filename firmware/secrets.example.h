// Copy this file to secrets.h and fill in your own values. Never commit secrets.h.
#include <pgmspace.h>

#define THINGNAME "SecuritySensor01"

const char WIFI_SSID[]        = "Wokwi-GUEST";
const char WIFI_PASSWORD[]    = "";
const char AWS_IOT_ENDPOINT[] = "YOUR_ENDPOINT-ats.iot.us-east-1.amazonaws.com";

// Amazon Root CA 1
static const char AWS_CERT_CA[] PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
PASTE_HERE
-----END CERTIFICATE-----
)EOF";

// Device certificate
static const char AWS_CERT_CRT[] PROGMEM = R"KEY(
-----BEGIN CERTIFICATE-----
PASTE_HERE
-----END CERTIFICATE-----
)KEY";

// Device private key
static const char AWS_CERT_PRIVATE[] PROGMEM = R"KEY(
-----BEGIN RSA PRIVATE KEY-----
PASTE_HERE
-----END RSA PRIVATE KEY-----
)KEY";
