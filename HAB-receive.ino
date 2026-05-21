#include <Arduino.h>
#include <RadioLib.h>
#include "LoRaBoards.h" // Handles PMU, SPI, and Pin definitions for LilyGO boards

// --- Radio Initialization ---
// Uses the same pinout as your transmitter
SX1262 radio = new Module(RADIO_CS_PIN, RADIO_DIO1_PIN, RADIO_RST_PIN, RADIO_BUSY_PIN);

// Flag to indicate that a packet was received (used by the interrupt)
volatile bool receivedFlag = false;

// Default string values for display
static String dispRssi = "0dBm";
static String dispSnr = "0dB";
static String dispPacket = "0";

// Interrupt Service Routine (ISR)
// This function is called automatically when the LoRa module receives a packet
#if defined(ESP8266) || defined(ESP32)
  ICACHE_RAM_ATTR
#endif
void setFlag(void) {
    receivedFlag = true;
}

void setup() {
    // 115200 baud provides reliable high-bandwidth serial transmission to the laptop
    Serial.begin(115200); 
    delay(3000); 

    // Initialize Board Hardware (Turns on PMU, powers up Radio)
    setupBoards();

    // Initialize the LoRa Radio with the EXACT same parameters as your transmitter:
    // Freq: 915.0 MHz, BW: 125.0 kHz, SF: 10, CR: 8, SyncWord: 18, TX Power: 22
    int state = radio.begin(915.0, 125.0, 10, 8, 18, 22);
    
    if (state == RADIOLIB_ERR_NONE) {
        // Set the interrupt function to trigger on DIO1 (Packet received)
        radio.setDio1Action(setFlag);
        
        // Start listening for packets
        state = radio.startReceive();
        if (state != RADIOLIB_ERR_NONE) {
            Serial.printf("{\"error\":\"Failed to start receive, code %d\"}\n", state);
            while (true) delay(10);
        }
    } else {
        Serial.printf("{\"error\":\"Radio initialization failed, code %d\"}\n", state);
        while (true) delay(10); // Halt if radio fails
    }
    
    // Send a boot debug message (The Python script is designed to ignore/print non-JSON text)
    Serial.println("Receiver ready. Listening for telemetry...");
    drawMain();
}

void loop() {
    // Check if the flag was set by the interrupt
    if (receivedFlag) {
        // Reset the flag immediately
        receivedFlag = false;

        String payload;
        
        // Read the received string
        int state = radio.readData(payload);

        if (state == RADIOLIB_ERR_NONE) {
            // Fetch Signal Strength (RSSI) and Signal-to-Noise Ratio (SNR)
            float rssi = radio.getRSSI();
            float snr = radio.getSNR();

            // Write to display
            dispRssi = String(rssi) + "dBm";
            dispSnr =  String(snr) + "dB";
            int commaIndex = payload.indexOf(',');
            dispPacket = (commaIndex != -1) ? payload.substring(0, commaIndex) : "E";
            drawMain();

            // Format data as a clean JSON string for the laptop to parse easily
            // e.g. {"payload":"1,34.12345,-118.12345,150.5,22.5,1013.25,21.0", "rssi":-95.5, "snr":6.2}
            Serial.print("{\"payload\":\"");
            Serial.print(payload);
            Serial.print("\",\"rssi\":");
            Serial.print(rssi);
            Serial.print(",\"snr\":");
            Serial.print(snr);
            Serial.println("}");

        } else if (state == RADIOLIB_ERR_CRC_MISMATCH) {
            // Received a packet but data is corrupted
            Serial.println("{\"error\":\"CRC Mismatch (Corrupted Packet)\"}");
        } else {
            // Other receive errors
            Serial.printf("{\"error\":\"Receive failed, code %d\"}\n", state);
        }

        // Put module back into receive mode to catch the next packet
        radio.startReceive();
    }
}

void drawMain()
{
    if (disp) {
        disp->clearBuffer();
        disp->drawRFrame(0, 0, 128, 64, 5);
        disp->setFont(u8g2_font_pxplusibmvga8_mr);
        disp->setCursor(15, 20);
        disp->print("RX:");
        disp->setCursor(15, 35);
        disp->print("SNR:");
        disp->setCursor(15, 50);
        disp->print("RSSI:");

        disp->setFont(u8g2_font_crox1h_tr);
        disp->setCursor( U8G2_HOR_ALIGN_RIGHT(dispPacket.c_str()) - 21, 20 );
        disp->print(dispPacket);
        disp->setCursor( U8G2_HOR_ALIGN_RIGHT(dispSnr.c_str()) - 21, 35 );
        disp->print(dispSnr);
        disp->setCursor( U8G2_HOR_ALIGN_RIGHT(dispRssi.c_str()) - 21, 50 );
        disp->print(dispRssi);
        disp->sendBuffer();
    }
}