/** NtpClock: a clock that sets itself from the Internet.
 *
 *  Connect the board's Ethernet jack to a router with an Internet
 *  connection, or straight to a Mac sharing its connection ("Internet
 *  Sharing" to the Ethernet port), and open the Serial Monitor (115200).
 *  The date and time appear once a second:
 *
 *      2026-12-24 15:04:05
 *
 *  The sketch asks a time server with NTP (one UDP packet each way), counts
 *  on from the answer with millis(), and asks again every hour. The green
 *  LED blinks once a second when the clock is set.
 *
 *  Change UTC_OFFSET to your time zone.
 *
 *  FRDM-MCXN947 only (the other boards have no Ethernet). Wiring: none.
 */

#include <MCXEthernet.h>
#include <time.h>

const long UTC_OFFSET = 9 * 3600L;  // seconds ahead of UTC: 9 hours for Japan
const char SERVER[] = "time.google.com";

const uint16_t NTP_PORT = 123;
const uint16_t LOCAL_PORT = 8888;
const int NTP_PACKET_SIZE = 48;
const uint32_t SECONDS_1900_TO_1970 = 2208988800UL;  // NTP counts from 1900, time.h from 1970

const unsigned long ASK_INTERVAL = 3600000UL;  // ms between questions once the clock is set
const unsigned long RETRY_INTERVAL = 15000UL;  // ms to wait after no answer

EthernetUDP udp;

bool isSet = false;
uint32_t setSeconds;       // UTC, seconds since 1970, ...
unsigned long setMillis;   // ... when millis() was this
unsigned long lastAsk;
unsigned long waitToAsk = 0;
uint32_t lastShown = 0;

// asks the server for the time and sets the clock; false if there is no good answer
bool askTime() {
  uint8_t packet[NTP_PACKET_SIZE] = { 0 };
  packet[0] = 0x23;  // version 4, mode 3 (client)

  while (udp.parsePacket() > 0) {}  // drop a late answer to an earlier question

  if (!udp.beginPacket(SERVER, NTP_PORT)) return false;  // looks the name up with DNS
  udp.write(packet, sizeof(packet));
  if (!udp.endPacket()) return false;

  unsigned long sent = millis();
  while (udp.parsePacket() < NTP_PACKET_SIZE) {
    if (millis() - sent > 2000) return false;
    delay(1);
  }
  unsigned long received = millis();
  udp.read(packet, sizeof(packet));

  // a server's answer is mode 4; stratum 0 means "don't use this"
  if ((packet[0] & 0x07) != 4 || packet[1] == 0) return false;

  // bytes 40-43 are the seconds, and 44 is the start of the fraction (1/256 s)
  uint32_t seconds = ((uint32_t)packet[40] << 24) | ((uint32_t)packet[41] << 16)
                     | ((uint32_t)packet[42] << 8) | packet[43];
  setSeconds = seconds - SECONDS_1900_TO_1970;
  setMillis = received - packet[44] * 1000UL / 256;  // when that second began
  isSet = true;
  return true;
}

void showTime(uint32_t utc) {
  time_t local = (time_t)utc + UTC_OFFSET;
  struct tm t;
  gmtime_r(&local, &t);  // the offset is already added

  char text[32];
  strftime(text, sizeof(text), "%Y-%m-%d %H:%M:%S", &t);
  Serial.println(text);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);  // the board's LEDs light at LOW
  delay(1000);  // time to open the Serial Monitor

  Serial.println("asking for an address...");
  if (Ethernet.begin() == 0) {  // waits up to 60 s
    Serial.print("no address: ");
    Serial.println(Ethernet.linkStatus() == LinkOFF ? "the cable isn't connected" : "no answer from a DHCP server");
    while (true) delay(1);
  }
  Serial.print("IP address: ");
  Serial.println(Ethernet.localIP());
  udp.begin(LOCAL_PORT);
  lastAsk = millis();
}

void loop() {
  if (millis() - lastAsk >= waitToAsk) {
    lastAsk = millis();
    if (askTime()) {
      waitToAsk = ASK_INTERVAL;
      Serial.print("set from ");
      Serial.println(SERVER);
    } else {
      waitToAsk = RETRY_INTERVAL;
      Serial.print("no time from ");
      Serial.print(SERVER);
      Serial.println(": is the network connected to the Internet?");
    }
  }

  if (!isSet) return;

  unsigned long passed = millis() - setMillis;  // ms since setSeconds
  uint32_t now = setSeconds + passed / 1000;
  if (now != lastShown) {
    lastShown = now;
    showTime(now);
  }
  digitalWrite(LED_BUILTIN, passed % 1000 < 100 ? LOW : HIGH);
}
