#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include "card_secret.h"

constexpr uint8_t RC522_SS_PIN = 10;
constexpr uint8_t RC522_RST_PIN = 7;
constexpr uint8_t RC522_SCK_PIN = 12;
constexpr uint8_t RC522_MISO_PIN = 8;
constexpr uint8_t RC522_MOSI_PIN = 11;
constexpr uint8_t DATA_BLOCK = 4;

MFRC522 rfid(RC522_SS_PIN, RC522_RST_PIN);
MFRC522::MIFARE_Key defaultKey;

void printHex(const byte *buffer, byte bufferSize) {
  for (byte i = 0; i < bufferSize; i++) {
    if (buffer[i] < 0x10) {
      Serial.print('0');
    }
    Serial.print(buffer[i], HEX);
    Serial.print(' ');
  }
  Serial.println();
}

void stopCardCommunication() {
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}

void writeCard() {
  Serial.println("Card detected");
  Serial.print("UID: ");
  printHex(rfid.uid.uidByte, rfid.uid.size);

  MFRC522::PICC_Type cardType = rfid.PICC_GetType(rfid.uid.sak);
  Serial.print("Card type: ");
  Serial.println(rfid.PICC_GetTypeName(cardType));

  if (cardType != MFRC522::PICC_TYPE_MIFARE_MINI &&
      cardType != MFRC522::PICC_TYPE_MIFARE_1K &&
      cardType != MFRC522::PICC_TYPE_MIFARE_4K) {
    Serial.println("Error: this test writes only MIFARE Classic cards.");
    stopCardCommunication();
    return;
  }

  MFRC522::StatusCode status = rfid.PCD_Authenticate(
      MFRC522::PICC_CMD_MF_AUTH_KEY_A,
      DATA_BLOCK,
      &defaultKey,
      &(rfid.uid));

  if (status != MFRC522::STATUS_OK) {
    Serial.print("Authentication failed: ");
    Serial.println(rfid.GetStatusCodeName(status));
    Serial.println("The card may not use the default key FF FF FF FF FF FF.");
    stopCardCommunication();
    return;
  }

  status = rfid.MIFARE_Write(DATA_BLOCK, (byte *)cardDataToWrite, 16);
  if (status != MFRC522::STATUS_OK) {
    Serial.print("Write failed: ");
    Serial.println(rfid.GetStatusCodeName(status));
    stopCardCommunication();
    return;
  }

  Serial.println("Write successful. Reading the block back...");

  byte readBuffer[18];
  byte readBufferSize = sizeof(readBuffer);
  status = rfid.MIFARE_Read(DATA_BLOCK, readBuffer, &readBufferSize);
  if (status != MFRC522::STATUS_OK) {
    Serial.print("Read-back failed: ");
    Serial.println(rfid.GetStatusCodeName(status));
    stopCardCommunication();
    return;
  }

  Serial.print("Data in block ");
  Serial.print(DATA_BLOCK);
  Serial.print(": ");
  printHex(readBuffer, 16);

  Serial.println("Card programming complete.");
  stopCardCommunication();
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  SPI.begin(
      RC522_SCK_PIN,
      RC522_MISO_PIN,
      RC522_MOSI_PIN,
      RC522_SS_PIN);

  rfid.PCD_Init();

  for (byte i = 0; i < 6; i++) {
    defaultKey.keyByte[i] = 0xFF;
  }

  Serial.println("RC522 writer ready.");
  Serial.println("Place a MIFARE Classic card on the reader.");
}

void loop() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    delay(50);
    return;
  }

  writeCard();

  // Wait until the card is removed before allowing another write.
  while (rfid.PICC_IsNewCardPresent()) {
    delay(100);
  }

  Serial.println("Remove the card, then place it again for another write.");
}
