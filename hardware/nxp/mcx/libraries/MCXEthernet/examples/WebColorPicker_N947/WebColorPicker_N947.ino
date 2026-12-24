/** WebColorPicker: choose a color on a phone or PC, and the RGB LED takes it.
 *
 *  Connect the board's Ethernet jack to a router, or straight to a PC that
 *  hands out addresses (on a Mac, "Internet Sharing" to the Ethernet port).
 *  Open the Serial Monitor (115200) to see the address, then open
 *  http://<that address>/ in a browser on the same network. A phone on the
 *  same router's Wi-Fi works too.
 *
 *  The page has a color picker, and the LED follows it as it moves. The
 *  LED's pins have no PWM hardware, so analogWrite() dims them from a timer
 *  interrupt (package version 1.1.0 or later).
 *
 *    /                     the page
 *    /color                {"rgb":"ff8800"}, the color now
 *    /color?rgb=ff8800     sets it: red, green and blue, two hex digits each
 *
 *  FRDM-MCXN947 only (the other boards have no Ethernet). Wiring: none.
 */

#include <MCXEthernet.h>

EthernetServer server(80);

uint32_t color = 0x001040;  // 0xRRGGBB

const char PAGE[] = R"HTML(<!DOCTYPE html>
<html><head><title>FRDM-MCXN947 color</title>
<meta name="viewport" content="width=device-width">
<style>
body { font-family: sans-serif; text-align: center; margin: 2em 1em }
#pick { width: 100%; max-width: 400px; height: 200px }
button { font-size: 1.2em; margin: 1em .3em; padding: .4em 1em }
</style></head><body>
<h1>RGB LED</h1>
<input type="color" id="pick">
<p id="text">-</p>
<button onclick="choose('#ffffff')">white</button>
<button onclick="choose('#ff6000')">orange</button>
<button onclick="choose('#000000')">off</button>
<script>
const pick = document.getElementById('pick');
const text = document.getElementById('text');
let wanted = null, busy = false;
function choose(c) { pick.value = c; send(); }
async function send() {
  wanted = pick.value;
  if (busy) return;
  busy = true;
  while (wanted !== null) {
    const c = wanted;
    wanted = null;
    try {
      await fetch('/color?rgb=' + c.slice(1));
      text.textContent = c;
    } catch (e) {
      text.textContent = 'no answer from the board';
    }
  }
  busy = false;
}
pick.addEventListener('input', send);
fetch('/color').then(r => r.json()).then(s => {
  pick.value = text.textContent = '#' + s.rgb;
});
</script></body></html>
)HTML";

// lights one color of the LED, 0 (off) to 255
void setLed(int pin, int value) {
  value = value * value / 255;    // the eye sees dim light as brighter than it is
  analogWrite(pin, 255 - value);  // the board's LEDs light at LOW
}

void showColor() {
  setLed(LEDR, (color >> 16) & 0xFF);
  setLed(LEDG, (color >> 8) & 0xFF);
  setLed(LEDB, color & 0xFF);
}

// "ff8800" to 0xff8800; false if it isn't six hex digits
bool parseColor(const String &text, uint32_t &result) {
  if (text.length() != 6) return false;
  for (unsigned int i = 0; i < text.length(); i++)
    if (!isxdigit((unsigned char)text[i])) return false;
  result = strtoul(text.c_str(), nullptr, 16);
  return true;
}

void sendColor(EthernetClient &client) {
  char json[24];
  snprintf(json, sizeof(json), "{\"rgb\":\"%06lx\"}", (unsigned long)color);
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: application/json");
  client.println("Cache-Control: no-store");
  client.println("Connection: close");
  client.println();
  client.print(json);
}

void sendError(EthernetClient &client, const char *status) {
  client.print("HTTP/1.1 ");
  client.println(status);
  client.println("Connection: close");
  client.println();
}

void setup() {
  Serial.begin(115200);
  showColor();
  delay(1000);  // time to open the Serial Monitor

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
  EthernetClient client = server.available();
  if (!client) return;

  // the request line, as "GET /color?rgb=ff8800 HTTP/1.1"; the headers after it are skipped
  String request = client.readStringUntil('\n');
  while (client.connected()) {
    String header = client.readStringUntil('\n');
    if (header.length() <= 1) break;  // the empty line ("\r") ends the headers
  }

  const String SET = "GET /color?rgb=";
  if (request.startsWith(SET)) {
    String text = request.substring(SET.length(), request.indexOf(' ', SET.length()));
    if (parseColor(text, color)) {
      showColor();
      sendColor(client);
    } else {
      sendError(client, "400 Bad Request");
    }
  } else if (request.startsWith("GET /color ")) {
    sendColor(client);
  } else if (request.startsWith("GET / ")) {
    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: text/html");
    client.println("Connection: close");
    client.println();
    client.print(PAGE);
  } else {
    sendError(client, "404 Not Found");
  }
  client.stop();
}
