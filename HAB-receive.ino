#include <Arduino.h>
#include <RadioLib.h>
#include "LoRaBoards.h" // Handles PMU, SPI, and Pin definitions for LilyGO boards

// --- Radio Initialization ---
SX1262 radio = new Module(RADIO_CS_PIN, RADIO_DIO1_PIN, RADIO_RST_PIN, RADIO_BUSY_PIN);

// Flag to indicate that a packet was received (used by the interrupt)
volatile bool receivedFlag = false;

// Default string values for display
static String dispRssi = "0dBm";
static String dispSnr = "0dB";
static String dispPacket = "0";

// Interrupt Service Routine (ISR)
#if defined(ESP8266) || defined(ESP32)
  ICACHE_RAM_ATTR
#endif
void setFlag(void) {
    receivedFlag = true;
}

// Safely escape control/quote characters to guarantee valid JSON string representation
String escapeJSON(const String& input) {
    String output = "";
    output.reserve(input.length() + 8); // Small buffer optimization
    for (size_t i = 0; i < input.length(); i++) {
        char c = input[i];
        if (c == '"')  output += "\\\"";
        else if (c == '\\') output += "\\\\";
        else if (c == '\n') output += "\\n";
        else if (c == '\r') output += "\\r";
        else if (c == '\t') output += "\\t";
        else if (c >= 32 && c <= 126) output += c; // Keep standard printable chars
    }
    return output;
}

// Safe function to calculate right-alignment on the screen without using 'u8g2' macros
int getRightAlignX(const char* str) {
    if (disp) {
        return disp->getDisplayWidth() - disp->getUTF8Width(str) - 21;
    }
    return 0;
}

void setup() {
    Serial.begin(115200); 
    
    // On ESP32-S3 (native USB CDC), wait up to 3 seconds for the Serial port to open
    unsigned long serialStart = millis();
    while (!Serial && (millis() - serialStart < 3000)) {
        delay(10);
    }

    // Initialize Board Hardware (Turns on PMU, powers up Radio)
    setupBoards();

    // Initialize the LoRa Radio
    int state = radio.begin(915.0, 125.0, 10, 8, 18, 22);
    
    if (state == RADIOLIB_ERR_NONE) {
        // Safe mapping using RadioLib's standard packet received action
        radio.setPacketReceivedAction(setFlag);
        
        // Start listening for packets
        state = radio.startReceive();
        if (state != RADIOLIB_ERR_NONE) {
            Serial.printf("{\"error\":\"Failed to start receive, code %d\"}\n", state);
            while (true) delay(10);
        }
    } else {
        Serial.printf("{\"error\":\"Radio initialization failed, code %d\"}\n", state);
        while (true) delay(10); 
    }
    
    Serial.println("Receiver ready. Listening for telemetry...");
    drawMain();
}

void loop() {
    bool gotPacket = false;

    // Critical section: Safely read and clear the interrupt flag
    noInterrupts();
    if (receivedFlag) {
        gotPacket = true;
        receivedFlag = false;
    }
    interrupts();

    if (gotPacket) {
        String payload;
        int state = radio.readData(payload);

        float rssi = 0;
        float snr = 0;

        if (state == RADIOLIB_ERR_NONE) {
            rssi = radio.getRSSI();
            snr = radio.getSNR();
        }

        // --- IMMEDIATELY put the module back into RX mode ---
        // Doing this here drastically reduces our blind spot while we print and update the screen
        int rxState = radio.startReceive();
        if (rxState != RADIOLIB_ERR_NONE) {
            Serial.printf("{\"error\":\"Failed to restart receive, code %d\"}\n", rxState);
        }

        if (state == RADIOLIB_ERR_NONE) {
            // Update display values
            dispRssi = String(rssi) + "dBm";
            dispSnr =  String(snr) + "dB";
            int commaIndex = payload.indexOf(',');
            dispPacket = (commaIndex != -1) ? payload.substring(0, commaIndex) : "E";
            
            // Draw to screen (now safe since radio is already actively receiving)
            drawMain();

            // Safe JSON printing
            String safePayload = escapeJSON(payload);
            Serial.print("{\"payload\":\"");
            Serial.print(safePayload);
            Serial.print("\",\"rssi\":");
            Serial.print(rssi);
            Serial.print(",\"snr\":");
            Serial.print(snr);
            Serial.println("}");

        } else if (state == RADIOLIB_ERR_CRC_MISMATCH) {
            Serial.println("{\"error\":\"CRC Mismatch (Corrupted Packet)\"}");
        } else {
            Serial.printf("{\"error\":\"Receive failed, code %d\"}\n", state);
        }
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
        
        // Calculated positions avoiding macro reliance
        disp->setCursor(getRightAlignX(dispPacket.c_str()), 20);
        disp->print(dispPacket);
        disp->setCursor(getRightAlignX(dispSnr.c_str()), 35);
        disp->print(dispSnr);
        disp->setCursor(getRightAlignX(dispRssi.c_str()), 50);
        disp->print(dispRssi);
        
        disp->sendBuffer();
    }
}