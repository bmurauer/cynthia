#include <Arduino.h>

#include <pio_usb.h> // before Adafruit_TinyUSB.h, selects the PIO host port
#include <Adafruit_TinyUSB.h>

#include <pico/util/queue.h>

#include "usb_midi_decoder.h"

// Pin mapping, taken from 08_usb_midi_host.net:
//
//   GPIO0  USB_D+    - to J1 via R3 and U2
//   GPIO1  USB_D-    - to J1 via R4 and U2, always D+ + 1 for Pico-PIO-USB
//   GPIO2  LED1      - D1 (MIDI), high = on
//   GPIO3  LED2      - D2 (ERROR), high = on
//   GPIO4  MIDI_OUT  - UART1 TX (Serial2), to the 74HCT1G126 buffer (IC1)
//   GPIO5  USB_EN    - VBUS switch U1, high = on, 100k pull-down (R12)
//   GPIO6  USB_FLT   - VBUS switch U1, open drain, low = fault
constexpr uint8_t kPinUsbDp = 0;
constexpr uint8_t kPinLedMidi = 2;
constexpr uint8_t kPinLedError = 3;
constexpr uint8_t kPinMidiTx = 4;
constexpr uint8_t kPinVbusEnable = 5;
constexpr uint8_t kPinVbusFault = 6;

constexpr uint32_t kMidiBaud = 31250;
constexpr uint32_t kMidiLedMs = 30;
constexpr uint32_t kFaultBlinkMs = 125;

// How long a device may be plugged in without being recognised as a MIDI
// device before the error LED comes on. Detection takes about half a second.
constexpr uint32_t kDetectTimeoutMs = 2000;
// Both data lines are low while nothing is plugged in, but also for 50ms when
// the host resets the device.
constexpr uint32_t kUnpluggedMs = 200;

// Bytes waiting for the UART. 4096 bytes take about 1.3s to send.
constexpr uint32_t kTxQueueSize = 4096;

// Core 1 runs the USB host and decodes packets into MIDI messages.
// Core 0 does everything else: UART, LEDs, VBUS switch and debug console.
// They share only the queue and the volatile values below. Apart from
// queueReady, those are written by core 1 and only read by core 0.
queue_t txQueue;
volatile bool queueReady = false;

volatile bool hostReady = false;
volatile bool deviceMounted = false;
volatile bool midiMounted = false;
volatile uint16_t deviceVid = 0;
volatile uint16_t devicePid = 0;
volatile uint8_t deviceCables = 0;
volatile uint32_t cableMessages[UsbMidiDecoder::kCables] = {};
volatile uint32_t droppedMessages = 0;

// ---------------------------------------------------------------- Core 1

Adafruit_USBH_Host USBHost;
UsbMidiDecoder decoder;

// Queues a message completely or not at all. Core 1 is the only writer, so the
// free space can only grow between the check and the last byte.
void queueMessage(const uint8_t *message, size_t length) {
  if (kTxQueueSize - queue_get_level(&txQueue) < length) {
    droppedMessages = droppedMessages + 1;
    return;
  }
  for (size_t i = 0; i < length; i++) {
    queue_try_add(&txQueue, &message[i]);
  }
}

// TinyUSB callbacks, called from USBHost.task() on core 1.
extern "C" {

void tuh_mount_cb(uint8_t daddr) {
  uint16_t vid = 0, pid = 0;
  tuh_vid_pid_get(daddr, &vid, &pid);
  deviceVid = vid;
  devicePid = pid;
  deviceMounted = true;
}

void tuh_umount_cb(uint8_t daddr) {
  (void)daddr;
  deviceMounted = false;
}

void tuh_midi_mount_cb(uint8_t idx, const tuh_midi_mount_cb_t *info) {
  (void)idx;
  decoder.reset();
  for (volatile uint32_t &count : cableMessages) count = 0;
  deviceCables = info->rx_cable_count;
  midiMounted = true;
}

void tuh_midi_umount_cb(uint8_t idx) {
  (void)idx;
  decoder.reset();
  midiMounted = false;
}

void tuh_midi_rx_cb(uint8_t idx, uint32_t bytes) {
  (void)bytes;
  uint8_t packet[4];
  while (tuh_midi_packet_read(idx, packet)) {
    const uint8_t cable = packet[0] >> 4;
    decoder.decode(packet, [cable](const uint8_t *message, size_t length) {
      cableMessages[cable] = cableMessages[cable] + 1;
      queueMessage(message, length);
    });
  }
}

} // extern "C"

// 8kB of stack for each core instead of sharing 8kB between both.
bool core1_separate_stack = true;

void setup1() {
  while (!queueReady) tight_loop_contents(); // created by core 0

  pio_usb_configuration_t config = PIO_USB_DEFAULT_CONFIG;
  config.pin_dp = kPinUsbDp;
  USBHost.configure_pio_usb(1, &config);
  USBHost.begin(1); // port 0 is the native USB, port 1 the PIO one
  hostReady = true;
}

void loop1() { USBHost.task(); }

// ---------------------------------------------------------------- Core 0

bool vbusOn = false;
bool monitorOn = false;
uint32_t bytesSent = 0;
uint32_t faultCount = 0;
bool faultActive = false;
bool unrecognised = false;
uint32_t midiLedOnAt = 0;

void setVbus(bool on) {
  digitalWrite(kPinVbusEnable, on ? HIGH : LOW);
  vbusOn = on;
}

// Prints outgoing bytes as hex, one message per line. Clock and active sensing
// are left out, as they would bury everything else.
void monitorByte(uint8_t b) {
  if (b == 0xF8 || b == 0xFE) return;
  if (b >= 0x80 && b != 0xF7) Serial.println();
  Serial.printf("%02X ", b);
}

void pumpMidiOut() {
  uint8_t b;
  while (Serial2.availableForWrite() && queue_try_remove(&txQueue, &b)) {
    Serial2.write(b);
    bytesSent++;
    // Clock and active sensing would keep the LED on permanently.
    if (b != 0xF8 && b != 0xFE) {
      digitalWrite(kPinLedMidi, HIGH);
      midiLedOnAt = millis();
    }
    if (monitorOn) monitorByte(b);
  }
  if (millis() - midiLedOnAt >= kMidiLedMs) digitalWrite(kPinLedMidi, LOW);
}

// Reads the pad directly, as Pico-PIO-USB inverts the GPIO inputs.
bool usbLineHigh(uint8_t pin) {
  return io_bank0_hw->io[pin].status & IO_BANK0_GPIO0_STATUS_INFROMPAD_BITS;
}

// True if something is plugged in, but was not recognised as a MIDI device.
bool isUnrecognised() {
  static bool pluggedIn = false;
  static uint32_t pluggedInAt = 0;
  static uint32_t lastHighAt = 0;

  const uint32_t now = millis();
  if (usbLineHigh(kPinUsbDp) || usbLineHigh(kPinUsbDp + 1)) {
    lastHighAt = now;
    if (!pluggedIn) pluggedInAt = now;
    pluggedIn = true;
  } else if (now - lastHighAt >= kUnpluggedMs) {
    pluggedIn = false;
  }

  if (midiMounted) pluggedInAt = now;
  return pluggedIn && now - pluggedInAt >= kDetectTimeoutMs;
}

// Off in normal use, blinking on a VBUS fault, steady for an unrecognised
// device. U1 limits the current by itself, so a fault is only reported here.
void updateErrorLed() {
  const bool fault = vbusOn && digitalRead(kPinVbusFault) == LOW;
  if (fault && !faultActive) faultCount++;
  faultActive = fault;
  unrecognised = isUnrecognised();

  const bool blink = (millis() / kFaultBlinkMs) % 2 == 0;
  digitalWrite(kPinLedError, (fault ? blink : unrecognised) ? HIGH : LOW);
}

// Shows what the USB data lines do, to find wiring faults. A connected
// full-speed device pulls D+ high while the bus is idle, which is most of the
// time.
void printLineState() {
  constexpr uint32_t kSamples = 2000;
  uint32_t dpOnly = 0, dmOnly = 0, both = 0;
  for (uint32_t i = 0; i < kSamples; i++) {
    const bool dp = usbLineHigh(kPinUsbDp);
    const bool dm = usbLineHigh(kPinUsbDp + 1);
    if (dp && dm) both++;
    else if (dp) dpOnly++;
    else if (dm) dmOnly++;
    delayMicroseconds(5);
  }

  const char *meaning = "unclear, check the wiring";
  if (dpOnly > kSamples / 2) meaning = "full-speed device";
  else if (dmOnly > kSamples / 2) meaning = "D+ and D- swapped, or a low-speed device";
  else if (both > kSamples / 2) meaning = "both high, check for a short to 3.3V or 5V";
  else if (dpOnly + dmOnly + both == 0) meaning = "both low, no device signal";

  Serial.printf("lines:    D+ high %lu%%, D- high %lu%%: %s\r\n",
                (unsigned long)((dpOnly + both) * 100 / kSamples),
                (unsigned long)((dmOnly + both) * 100 / kSamples), meaning);
}

void printHelp() {
  Serial.println(F("help      this list"));
  Serial.println(F("status    USB device, VBUS and message counters"));
  Serial.println(F("monitor   toggle printing outgoing MIDI as hex"));
  Serial.println(F("vbus on   switch the USB socket's power on"));
  Serial.println(F("vbus off  switch the USB socket's power off"));
}

void printStatus() {
  Serial.printf("VBUS:     %s, %s, %lu fault(s) since boot\r\n", vbusOn ? "on" : "off",
                faultActive ? "FAULT" : "no fault", (unsigned long)faultCount);

  printLineState();

  Serial.printf("error:    %s\r\n", faultActive    ? "VBUS fault (LED blinking)"
                                    : unrecognised ? "device not recognised (LED on)"
                                                   : "none (LED off)");

  if (!deviceMounted) {
    Serial.println(F("device:   none"));
  } else {
    Serial.printf("device:   %04X:%04X, %s\r\n", deviceVid, devicePid,
                  midiMounted ? "MIDI" : "not a MIDI device");
  }

  if (midiMounted) {
    for (uint8_t i = 0; i < deviceCables && i < UsbMidiDecoder::kCables; i++) {
      Serial.printf("cable %-2u: %lu messages\r\n", i + 1, (unsigned long)cableMessages[i]);
    }
  }

  Serial.printf("MIDI out: %lu bytes sent, %u queued\r\n", (unsigned long)bytesSent,
                queue_get_level(&txQueue));
  Serial.printf("dropped:  %lu messages (queue full), %lu SysEx (too long or unfinished)\r\n",
                (unsigned long)droppedMessages, (unsigned long)decoder.droppedSysEx);
}

void handleCommand(const String &line) {
  if (line == "help") {
    printHelp();
  } else if (line == "status") {
    printStatus();
  } else if (line == "monitor") {
    monitorOn = !monitorOn;
    Serial.println(monitorOn ? F("monitor on") : F("monitor off"));
  } else if (line == "vbus on") {
    setVbus(true);
  } else if (line == "vbus off") {
    setVbus(false);
  } else {
    Serial.println(F("unknown command, try 'help'"));
  }
}

String consoleLine;

void pollConsole() {
  while (Serial.available()) {
    const char c = Serial.read();
    if (c == '\n' || c == '\r') {
      Serial.println();
      if (consoleLine.length() > 0) {
        handleCommand(consoleLine);
        consoleLine = "";
      }
    } else if (c == '\b' || c == 0x7F) { // backspace / DEL
      if (consoleLine.length() > 0) {
        consoleLine.remove(consoleLine.length() - 1);
        Serial.print(F("\b \b"));
      }
    } else if (consoleLine.length() < 63) {
      consoleLine += c;
      Serial.write(c);
    }
  }
}

void setup() {
  pinMode(kPinVbusEnable, OUTPUT);
  setVbus(false);
  // U1's fault output has a 10k pull-up on the PCB (R7). The internal one is
  // for the breadboard, where U1 is missing and the pin is open.
  pinMode(kPinVbusFault, INPUT_PULLUP);
  pinMode(kPinLedMidi, OUTPUT);
  pinMode(kPinLedError, OUTPUT);

  Serial2.setTX(kPinMidiTx);
  Serial2.setRX(UART_PIN_NOT_DEFINED);
  Serial2.begin(kMidiBaud);

  Serial.begin(115200); // USB console, the baud rate has no effect

  queue_init(&txQueue, sizeof(uint8_t), kTxQueueSize);
  queueReady = true;
}

void loop() {
  // Power the device only once the host is ready to enumerate it.
  static bool started = false;
  if (!started && hostReady) {
    setVbus(true);
    started = true;
  }

  pumpMidiOut();
  updateErrorLed();
  pollConsole();
}
