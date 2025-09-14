/*
   File Name: record-state-machine.ino
   Description: Uses a state machine for a clear record/idle cycle.
   1. IDLE: Waits for a press.
   2. Press -> PLAYS SAMPLE, then starts recording.
   3. Press again -> STOPS recording and returns to IDLE.
*/

// Libraries
#include <TMRpcm.h>
#include <SD.h>
#include <SPI.h>

// --- Pin and Configuration Settings ---
const int SD_CSPin = 10;
const int recordLed = 2;
const int mic_pin = A0;
const int switchPin = 3; // Trigger switch

// --- Audio Settings ---
const int sample_rate = 32000;
const char* sampleFile = "rec.wav"; // The file to play on trigger

TMRpcm audio;

// --- Variables for state and filenames ---
int fileNumber = 0;
char currentFileName[16];

// NEW: System state variable
// 0 = IDLE (waiting for first press)
// 1 = ARMED_TO_RECORD (sample is playing, ready to record) -> This state is handled instantly
// 2 = RECORDING (actively recording)
int systemState = 0;

void setup() {
  Serial.begin(9600);
  
  audio.speakerPin = 9;

  // Set pin modes
  pinMode(mic_pin, INPUT);
  pinMode(recordLed, OUTPUT);
  digitalWrite(recordLed, LOW);
  pinMode(switchPin, INPUT_PULLUP);

  // Initialize the SD card
  Serial.println("Initializing SD card...");
  if (!SD.begin(SD_CSPin)) {
    Serial.println("SD card failed! Check connections.");
    while (1);
  }

  if (!SD.exists(sampleFile)) {
    Serial.print("Error: ");
    Serial.print(sampleFile);
    Serial.println(" not found on the SD card!");
    while (1);
  }

  Serial.println("System is IDLE. Press button to start.");
  Serial.println("-------------------------------------");
  
  audio.CSPin = SD_CSPin;
}

void loop() {
  // Check if the button has been pressed
  if (digitalRead(switchPin) == LOW) {
    delay(50); // Debounce delay

    // --- State 0: System is IDLE ---
    if (systemState == 0) {
      // Action: Arm the system and start the recording process.
      
      Serial.println("Button pressed! Playing sample... 🔊");
      audio.play(sampleFile);
      while (audio.isPlaying()) {
        // Wait for the sample to finish
      }
      
      // Now, immediately start the recording
      sprintf(currentFileName, "rec%d.wav", fileNumber);
      Serial.print("STARTING recording to file: ");
      Serial.println(currentFileName);
      
      digitalWrite(recordLed, HIGH); // LED ON
      audio.startRecording(currentFileName, sample_rate, mic_pin);
      
      // Update state to RECORDING
      systemState = 2;
    }

    // --- State 2: System is RECORDING ---
    else if (systemState == 2) {
      // Action: Stop the recording and return to the IDLE state.
      
      Serial.print("STOPPING recording for file: ");
      Serial.println(currentFileName);
      
      audio.stopRecording(currentFileName);
      digitalWrite(recordLed, LOW); // LED OFF
      
      Serial.println("Recording saved.");
      fileNumber++; // Increment file number for the next session
      
      // CRITICAL: Return state to IDLE
      systemState = 0; 
      
      Serial.println("\nSystem is now IDLE. Press button to start again.");
      Serial.println("-------------------------------------");
    }

    // Wait for the button to be released to prevent state-change glitches
    while (digitalRead(switchPin) == LOW) {
      // Do nothing until button is released
    }
  }
}