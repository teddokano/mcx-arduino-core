/** WebTemperatureGraph: the on-board temperature sensor as a moving graph in a browser.
 *
 *  Connect the board's Ethernet jack to a router, or straight to a PC that
 *  hands out addresses (on a Mac, "Internet Sharing" to the Ethernet port).
 *  Open the Serial Monitor (115200) to see the address, then open
 *  http://<that address>/ in a browser on the same network. Put a finger on
 *  the sensor (P3T1755), and the line climbs.
 *
 *  The board reads the sensor twice a second and keeps the last minute, so
 *  the graph is there as soon as the page opens. A script in the page asks
 *  for /data and draws it; it loads nothing from the Internet.
 *
 *    /         the page
 *    /data     {"interval_ms":500,"celsius":[24.56,24.62, ...]}, the newest last
 *
 *  FRDM-MCXN947 only (the other boards have no Ethernet). Wiring: none.
 */

#include <MCXEthernet.h>
#include <Wire.h>

const uint8_t SENSOR_ADDR = 0x48;  // P3T1755, on Wire1
const uint8_t TEMP_REG = 0x00;

const unsigned long INTERVAL = 500;  // ms between readings
const int HISTORY = 120;             // readings kept: a minute

float history[HISTORY];  // a ring: the oldest is overwritten
int count = 0;           // how many are in it
int next = 0;            // where the next one goes
unsigned long lastRead = 0;

EthernetServer server(80);

const char PAGE[] = R"HTML(<!DOCTYPE html>
<html><head><title>FRDM-MCXN947 temperature</title>
<meta name="viewport" content="width=device-width">
<style>
body { font-family: sans-serif; max-width: 720px; margin: 1em auto; padding: 0 1em }
#now { font-size: 3em; margin: 0 }
svg { width: 100%; border: 1px solid #ccc }
text { font-size: 14px; fill: #666 }
</style></head><body>
<p id="now">-</p>
<svg viewBox="0 0 700 300">
<line x1="50" x2="690" y1="20" y2="20" stroke="#ddd"/>
<line x1="50" x2="690" y1="270" y2="270" stroke="#ddd"/>
<text id="top" x="5" y="25"></text>
<text id="bottom" x="5" y="275"></text>
<text x="50" y="292">1 minute ago</text>
<text x="660" y="292">now</text>
<path id="line" fill="none" stroke="#e4572e" stroke-width="3"/>
</svg>
<script>
const SLOTS = 120;
const el = id => document.getElementById(id);
function draw(values) {
  const good = values.filter(v => v !== null);
  const last = values[values.length - 1];
  el('now').textContent = last == null ? 'no answer from the sensor' : last.toFixed(2) + ' \u00b0C';
  if (!good.length) return;
  let low = Math.min(...good), high = Math.max(...good);
  const spare = Math.max(0, 2 - (high - low)) / 2 + 0.2;
  low -= spare;
  high += spare;
  el('top').textContent = high.toFixed(1);
  el('bottom').textContent = low.toFixed(1);
  let path = '', pen = 'M';
  values.forEach((v, i) => {
    if (v === null) { pen = 'M'; return; }
    const x = 690 - (values.length - 1 - i) * 640 / (SLOTS - 1);
    const y = 270 - (v - low) * 250 / (high - low);
    path += pen + x.toFixed(1) + ' ' + y.toFixed(1);
    pen = 'L';
  });
  el('line').setAttribute('d', path);
}
async function poll() {
  try {
    draw((await (await fetch('/data')).json()).celsius);
  } catch (e) {
    el('now').textContent = 'no answer from the board';
  }
  setTimeout(poll, 500);
}
poll();
</script></body></html>
)HTML";

// the temperature in degrees Celsius, NAN if the sensor doesn't answer
float readCelsius() {
  Wire1.beginTransmission(SENSOR_ADDR);
  Wire1.write(TEMP_REG);
  if (Wire1.endTransmission(false) != 0) return NAN;
  if (Wire1.requestFrom(SENSOR_ADDR, (uint8_t)2) != 2) return NAN;
  uint8_t msb = Wire1.read();
  uint8_t lsb = Wire1.read();
  return (int16_t)((msb << 8) | lsb) / 256.0;  // 12 bits, 0.0625 degC a step
}

void sendData(EthernetClient &client) {
  // built whole, then sent at once: each print() to a client is a packet
  String json = "{\"interval_ms\":" + String(INTERVAL) + ",\"celsius\":[";
  for (int i = 0; i < count; i++) {
    float celsius = history[(next - count + i + HISTORY) % HISTORY];
    if (i > 0) json += ',';
    json += isnan(celsius) ? String("null") : String(celsius, 2);  // JSON has no NaN
  }
  json += "]}";

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: application/json");
  client.println("Cache-Control: no-store");
  client.println("Connection: close");
  client.println();
  client.print(json);
}

void setup() {
  Serial.begin(115200);
  delay(1000);  // time to open the Serial Monitor
  Wire1.begin();

  Serial.println("asking for an address...");
  if (Ethernet.begin() == 0) {  // waits up to 60 s
    Serial.print("no address: ");
    Serial.println(Ethernet.linkStatus() == LinkOFF ? "the cable isn't connected" : "no answer from a DHCP server");
    while (true) delay(1);
  }
  server.begin();
  Serial.print("open http://");
  Serial.print(Ethernet.localIP());
  Serial.println("/");
}

void loop() {
  if (millis() - lastRead >= INTERVAL) {
    lastRead = millis();
    history[next] = readCelsius();
    next = (next + 1) % HISTORY;
    if (count < HISTORY) count++;
  }

  EthernetClient client = server.available();
  if (!client) return;

  // the request line, as "GET /data HTTP/1.1"; the headers after it are skipped
  String request = client.readStringUntil('\n');
  while (client.connected()) {
    String header = client.readStringUntil('\n');
    if (header.length() <= 1) break;  // the empty line ("\r") ends the headers
  }

  if (request.startsWith("GET /data ")) {
    sendData(client);
  } else if (request.startsWith("GET / ")) {
    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: text/html");
    client.println("Connection: close");
    client.println();
    client.print(PAGE);
  } else {
    client.println("HTTP/1.1 404 Not Found");
    client.println("Connection: close");
    client.println();
  }
  client.stop();
}
