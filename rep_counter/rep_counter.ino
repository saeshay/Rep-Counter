#include <U8x8lib.h>
#include <HCSR04.h>


// Definitions
const int button = 6;
const int rotary = A0;
const int ledPin = 4; // Changed to avoid conflict with ultrasonic sensor
const int buzzerPin = 9; // Buzzer connected to digital pin 9


// Variables to track exercise type and mode
int exercise = 0; // 1 = Squats, 2 = Pushups, 3 = Situps
int type = 0;     // 1 = Count reps, 2 = Challenge
int reps = 0;     // Number of reps for challenge mode
bool startWorkout = false; // Flag to indicate start of workout
int counter = 0;  // Counter for counting reps
int repsDone = 0;


const int downThreshold = 15;
const int upThreshold = 45;
bool downDetected = false;
bool upDetected = false;


HCSR04 ultrasonic(11,12); // Ensure these pins are correct


// Create an instance for the OLED display
U8X8_SSD1306_128X64_NONAME_HW_I2C u8x8(/* reset=*/ U8X8_PIN_NONE);


void setup(void) {
  // Set pin modes for button, rotary encoder, and buzzer
  pinMode(button, INPUT);
  pinMode(rotary, INPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT); // Set buzzer pin as output


  // Initialize serial communication for debugging
  Serial.begin(9600);


  // Initialize the OLED display
  u8x8.begin();
  u8x8.setFlipMode(1); // Set flip mode for display orientation
  u8x8.setFont(u8x8_font_amstrad_cpc_extended_r);
  u8x8.setCursor(0, 0);
  u8x8.print("Coachuino 1.0"); // Display initial message
  delay(1000); // Pause for 1 second
  u8x8.setFont(u8x8_font_chroma48medium8_r);
  u8x8.setCursor(0, 3);
  u8x8.print("Enjoy your");
  u8x8.setCursor(0, 4);
  u8x8.print("workout");
  delay(1000); // Pause for 1 second
  u8x8.clearDisplay(); // Clear the display
}


void loop(void) {
  // Display and select the type of exercise
  u8x8.setCursor(0, 0);
  u8x8.print("Exercise:");
  while (1) {
    // Map the rotary encoder value to select an exercise
    exercise = map(analogRead(rotary), 0, 1023, 1, 3);
    u8x8.setCursor(9, 0);
    switch (exercise) {
      case 1:
        u8x8.print("SQ"); // Squats
        break;
      case 2:
        u8x8.print("PU"); // Pushups
        break;
      case 3:
        u8x8.print("SU"); // Situps
        break;
      default:
        break;
    }


    // Check if the button is pressed to confirm selection
    if (digitalRead(button) == HIGH) {
      delay(50); // Debounce delay
      while (digitalRead(button) == HIGH); // Wait for button release
      break;
    }
  }


  // Display and select the type of workout mode
  u8x8.setCursor(0, 2);
  u8x8.print("Type:");
  while (1) {
    // Map the rotary encoder value to select the workout mode
    type = map(analogRead(rotary), 0, 1023, 1, 2);
    u8x8.setCursor(5, 2);
    switch (type) {
      case 1:
        u8x8.print("Counter   "); // Count reps
        break;
      case 2:
        u8x8.print("Challenge "); // Challenge mode
        break;
      default:
        break;
    }


    // Check if the button is pressed to confirm selection
    if (digitalRead(button) == HIGH) {
      delay(50); // Debounce delay
      while (digitalRead(button) == HIGH); // Wait for button release
      break;
    }
  }


  // Set the number of reps for challenge mode
  if (type == 2) {
    u8x8.setCursor(0, 4);
    u8x8.print("# reps:");
    while (1) {
      // Map the rotary encoder value to set the number of reps
      reps = map(analogRead(rotary), 0, 1023, 1, 99);
      u8x8.setCursor(7, 4);
      u8x8.print(reps);
      if (reps < 99) {
        u8x8.setCursor(9, 4);
        u8x8.print(" "); // Clear trailing characters if needed
        if (reps < 10) {
          u8x8.setCursor(8, 4);
          u8x8.print(" ");
        }
      }


      // Check if the button is pressed to confirm the number of reps
      if (digitalRead(button) == HIGH) {
        delay(50); // Debounce delay
        while (digitalRead(button) == HIGH); // Wait for button release
        break;
      }
    }
  }


  // Prompt user to start the workout
  while (1) {
    // Read rotary encoder to toggle between "Ready?" options
    startWorkout = map(analogRead(rotary), 0, 1023, 0, 1);
    u8x8.setCursor(0, 6);
    u8x8.print("Ready?");
    u8x8.setCursor(7, 6);
    switch (startWorkout) {
      case false:
        u8x8.print("No ");
        break;
      case true:
        u8x8.print("Yes");
        break;
      default:
        break;
    }


    // Start workout if "Yes" is selected and button is pressed
    if (startWorkout && digitalRead(button) == HIGH) {
      delay(50); // Debounce delay
      u8x8.clearDisplay(); // Clear display
      u8x8.setFont(u8x8_font_amstrad_cpc_extended_r);
      u8x8.draw2x2String(6, 3, "3");
      delay(1000); // Countdown
      u8x8.draw2x2String(6, 3, "2");
      delay(1000);
      u8x8.draw2x2String(6, 3, "1");
      delay(1000);
      u8x8.draw2x2String(6, 3, "GO");
      delay(2000);
      u8x8.clearDisplay(); // Clear display
      u8x8.setCursor(0, 0);
      u8x8.print("Number of reps:");


      // Initialize the countdown for Challenge mode
      if (type == 2) {
        counter = reps;
        u8x8.clearDisplay();
        u8x8.setCursor(0, 0);
        u8x8.print("Remaining reps:");
      } else {
        counter = 0;
      }


      // Count reps based on proximity sensor
      int previousCounter = -1;
      while (true) {
        if (counter != previousCounter) {
          u8x8.setCursor(0, 2);
          u8x8.print("      ");
          u8x8.setCursor(0, 2);
          u8x8.print(counter);
          previousCounter = counter;
        }


        downDetected = false;
        upDetected = false;


        // Detect down movement
        while (!downDetected) {
          int repDistance = ultrasonic.dist();
          if (repDistance <= downThreshold) {
            downDetected = true;
            Serial.println("DOWN");
          }
          delay(50); // Adjust the delay as needed
        }


        // Detect up movement
        while (!upDetected) {
          int repDistance = ultrasonic.dist();
          if (repDistance >= upThreshold) {
            upDetected = true;
            Serial.println("UP");
          }
          delay(50); // Adjust the delay as needed
        }


        if (downDetected && upDetected) {
          repsDone++;
          if (repsDone % 5 == 0) {
            tone(buzzerPin, 1000, 1000); // Sound buzzer at 1000Hz for 1 second
            delay(1000); // Wait for buzzer to finish
          }


          if (type == 2) {
            counter--;
          } else {
            counter++;
          }
        }


                // Check if target reps reached in Challenge mode
        if (type == 2 && counter <= 0) {
          u8x8.clearDisplay();
          u8x8.setCursor(0, 0);
          u8x8.print("YOU DID IT!");
          tone(buzzerPin, 2000, 2000); // Sound buzzer at 2000Hz for 2 seconds
          delay(2000); // Wait for buzzer to finish
          break;
        }
        delay(50);
      }
      break;
    }
  }
  while (1); // Stop the loop
}






