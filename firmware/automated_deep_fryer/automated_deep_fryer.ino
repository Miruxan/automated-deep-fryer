#include <Wire.h>

int counter1 = 0; //counter for display 1
int counter2 = 0; //counter for display 2
int Counter = 0; //counter for selecting displays

//-------------LCD----------------//
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27, 20, 4);

//--------------RTC---------------------//
#include "RTClib.h"
RTC_DS1307 rtc;

int seconds;
int times;
int oldTimes = 0;
int nextSecond;

//--------------Rotary----------------//
#define ENCODER1_CLK 2
#define ENCODER1_DT  3
#define ENCODER2_CLK A1
#define ENCODER2_DT  A2

int newClk1;
int dtValue1;
int newClk2;
int dtValue2;

int lastClk1 = HIGH;
int lastClk2 = HIGH;

int setTemp;
int setTimes;
int oldsetTemp = 0;
int oldsetTimes = 0;

//-------------Button---------------//
#define greenBt 6
#define redBt 7

int greenBtState;
int redBtState;
int fryState = 0;

//----------------Thermocouple------------//
#include "max6675.h"

int soPin = 12;// SO=Serial Out
int csPin = 10;// CS = chip select CS pin
int sckPin = 13;// SCK = Serial Clock pin
MAX6675 Module(sckPin, csPin, soPin);// create instance object of MAX6675
int newTemp;
int oldTemp = 0;

//---------------led-----------------//
#define redLed 5
#define greenLed 4

//----------------Motor-------------------//
#define strainerBtPin A6
int strainerBtVal = 0;

const int stepPin = 9;
const int dirPin = 8;
const int enPin = 11;

#define tossing 300

int x;

void setup()
{
  Serial.begin(9600);
  Serial.println("a");
  pinMode(ENCODER1_CLK, INPUT);
  pinMode(ENCODER1_DT, INPUT);
  pinMode(ENCODER2_CLK, INPUT);
  pinMode(ENCODER2_DT, INPUT);
  pinMode(greenBt, INPUT);
  pinMode(redBt, INPUT);
  pinMode(redLed, OUTPUT);
  pinMode(greenLed, OUTPUT);
  pinMode(strainerBtPin, INPUT);

  //Inititialize LCD
  Wire.beginTransmission(0x70);
  Wire.write(1 << 2);//[SD2,SC2]
  Wire.endTransmission();
  lcd.init();
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Temp : 000 C / 000 C");
  lcd.setCursor(10, 0);
  lcd.print((char)223);
  lcd.setCursor(18, 0);
  lcd.print((char)223);
  lcd.setCursor(0, 1);
  lcd.print("Time : 000s / 000s");
  lcd.setCursor(0, 2);
  lcd.print("Batch: 1");
  lcd.setCursor(0, 3);
  lcd.print("Mode : Reboot");

  digitalWrite(greenLed, HIGH);
  digitalWrite(redLed, HIGH);

  //Initialize RTC
  Wire.beginTransmission(0x70); //connect to the MUX
  Wire.write(1 << 0); //write the pins [SD0,SC0]
  Wire.endTransmission();
  Wire.begin();
  rtc.begin();
  rtc.adjust(DateTime(0, 0, 0));

  pinMode(strainerBtVal, INPUT);

  pinMode(stepPin, OUTPUT);
  pinMode(dirPin, OUTPUT);
  pinMode(enPin, OUTPUT);
  digitalWrite(enPin, LOW);

  //strainerBtVal = analogRead(strainerBtPin);
  strainerBtVal = 100;

  while(strainerBtVal < 950)
  {
    Serial.println("b");
    Serial.println(strainerBtVal);
    digitalWrite(dirPin, HIGH);
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(500);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(500);
  }

//  for (x = 1000; x > strainerBtVal; x = 1000) {
//    Serial.println("b");
//    Serial.println(strainerBtVal);
//    digitalWrite(dirPin, HIGH);
//    digitalWrite(stepPin, HIGH);
//    delayMicroseconds(500);
//    digitalWrite(stepPin, LOW);
//    delayMicroseconds(500);
//    strainerBtVal = analogRead(strainerBtPin);
//    
//  }
  strainerBack();
  printLcd();
  lcd.setCursor(0, 3);
  lcd.print("Mode :        ");
  lcd.setCursor(0, 3);
  lcd.print("Mode : Ready");
}

void loop()
{
  Serial.println("b");
  //Read rotary encoder
  rotary();
  greenBtState = digitalRead(greenBt);
  redBtState = digitalRead(redBt);

  if (oldsetTemp != setTemp || oldsetTimes != setTimes) {
    Serial.print("  setTemp: ");
    Serial.print(setTemp);
    Serial.print("  setTimes: ");
    Serial.println(setTimes);
    oldsetTemp = setTemp;
    oldsetTimes = setTimes;
    printLcd();
    //Print set temp
    lcd.setCursor(15, 0);
    lcd.print("   ");
    lcd.setCursor(15, 0);
    lcd.print(setTemp);
    //  lcd.setCursor(10, 0);
    //  lcd.print((char)223);
    //  lcd.setCursor(18, 0);
    //  lcd.print((char)223);

    //Print set time
    lcd.setCursor(14, 1);
    lcd.print("   ");
    lcd.setCursor(14, 1);
    lcd.print(setTimes);
    lcd.setCursor(7, 1);
    lcd.print("   ");
    lcd.setCursor(7, 1);
    lcd.print(times);
  }

  //Read I2C
  rtcRead();

  if (greenBtState == 1 && redBtState == 0) {

    fryState = 1;
    printLcd();
    lcd.setCursor(7, 1);
    lcd.print("   ");

    //    printLcd();
    //    lcd.setCursor(7, 0);
    //    lcd.print("   ");
    //    lcd.setCursor(7, 0);
    //    lcd.print(Module.readCelsius());
    //    Serial.print("  Temp: ");
    //    Serial.println(Module.readCelsius());
  }

  if (fryState == 1 && setTimes > times) {



    if (seconds != 0) {
      if (seconds != oldTimes) {

        times += 1;
        Serial.print("    ");
        Serial.print(times);
        Serial.print(" / ");
        Serial.println(setTimes);

        printLcd();
        lcd.setCursor(7, 1);
        lcd.print(times);
        lcd.setCursor(0, 3);
        lcd.print("Mode :        ");
        lcd.setCursor(0, 3);
        lcd.print("Mode : Frying");
        digitalWrite(greenLed, LOW);
        digitalWrite(redLed, HIGH);

        if (redBtState == 1 && greenBtState == 0) {
          fryState = 0;
          Serial.println("Frying stop, reset counting process");
          Serial.println("Press green button to restart the process");
          printLcd();
          lcd.setCursor(0, 3);
          lcd.print("Mode :        ");
          lcd.setCursor(0, 3);
          lcd.print("Mode : Restart");
          digitalWrite(greenLed, HIGH);
          digitalWrite(redLed, LOW);
          times = 0;
        }
        if (setTimes == times) {
          Serial.println("Strainer lift, transfer and return to initial position.");
          Serial.println("Press green button to restart the process");
          printLcd();
          lcd.setCursor(0, 3);
          lcd.print("Mode :        ");
          lcd.setCursor(0, 3);
          lcd.print("Mode : Tossing");
          digitalWrite(greenLed, LOW);
          digitalWrite(redLed, HIGH);
          fryState = 2;
          strainerLift();
          delay(3000);
          strainerBack();
          lcd.setCursor(0, 3);
          lcd.print("Mode :        ");
          lcd.setCursor(0, 3);
          lcd.print("Mode : Ready");
          digitalWrite(greenLed, HIGH);
          digitalWrite(redLed, LOW);
        }
        Serial.print("FryState : ");
        Serial.print(fryState);
      }
      oldTimes = seconds;
    } else {}
  } else {
    fryState = 0;
    times = 0;
  }


  newTemp = Module.readCelsius();

  if (oldTemp != newTemp) {
    printLcd();
    lcd.setCursor(7, 0);
    lcd.print("   ");
    lcd.setCursor(7, 0);
    lcd.print(newTemp);
    oldTemp = newTemp;
    Serial.print("  Temp: ");
    Serial.println(newTemp);
  }
}

void printLcd()
{
  Wire.beginTransmission(0x70);
  Wire.write(1 << 2);//[SD2,SC2]
  Wire.endTransmission();
}
void rtcRead()
{
  Wire.beginTransmission(0x70); //connect to the MUX
  Wire.write(1 << 0); //write the pins [SD0,SC0]
  Wire.endTransmission();
  DateTime now = rtc.now();
  seconds = now.second();

}

void rotary() {
  newClk1 = digitalRead(ENCODER1_CLK);
  dtValue1 = digitalRead(ENCODER1_DT);
  newClk2 = digitalRead(ENCODER2_CLK);
  dtValue2 = digitalRead(ENCODER2_DT);

  if (newClk1 != lastClk1) {
    // There was a change on the CLK pin

    //For Temp
    lastClk1 = newClk1;
    if (setTemp <= 300 && newClk1 == LOW && dtValue1 == HIGH) {
      setTemp += 10;
      Serial.println("Rotated clockwise ⏩");
    }

    if (setTemp > 0 && newClk1 == LOW && dtValue1 == LOW) {
      setTemp -= 10;
      Serial.println("Rotated counterclockwise ⏪");
    }
  }

  //For Time
  if (newClk2 != lastClk2) {
    // There was a change on the CLK pin

    lastClk2 = newClk2;
    if (setTimes <= 999 && newClk2 == LOW && dtValue2 == HIGH) {
      setTimes += 10;
      Serial.println("Rotated clockwise ⏩");
    }

    if (setTimes > 0 && newClk2 == LOW && dtValue2 == LOW) {
      setTimes -= 10;
      Serial.println("Rotated counterclockwise ⏪");
    }
  }
}

void strainerLift() {
  Serial.println("Lifting");
  digitalWrite(dirPin, HIGH); //Changes the direction of rotation
  for (int x = 0; x < 2000; x++) {
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(1000);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(1000);
  }
  delay(1000);
  digitalWrite(dirPin, LOW); //Tossing
  for (int x = 0; x < tossing; x++) {
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(500);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(500);
  }
  digitalWrite(dirPin, HIGH); //Tossing
  for (int x = 0; x < tossing; x++) {
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(500);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(500);
  }
  delay(1000);
  digitalWrite(dirPin, LOW); //Tossing
  for (int x = 0; x < tossing; x++) {
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(500);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(500);
  }
  digitalWrite(dirPin, HIGH); //Tossing
  for (int x = 0; x < tossing; x++) {
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(500);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(500);
  }
  delay(1000);
  digitalWrite(dirPin, LOW); //Tossing
  for (int x = 0; x < tossing; x++) {
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(500);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(500);
  }
  digitalWrite(dirPin, HIGH); //Tossing
  for (int x = 0; x < tossing; x++) {
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(500);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(500);
  }
  delay(1000);
  digitalWrite(dirPin, LOW); //Tossing
  for (int x = 0; x < tossing; x++) {
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(500);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(500);
  }
  digitalWrite(dirPin, HIGH); //Tossing
  for (int x = 0; x < tossing; x++) {
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(500);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(500);
  }

  digitalWrite(dirPin, HIGH); //Changes the direction of rotation
  for (int x = 0; x < 2500; x++) {
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(1000);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(1000);
  }
}

void strainerBack() {
  Serial.println("Back");
  digitalWrite(dirPin, LOW); // Enables the motor to move in a particular direction
  for (int x = 0; x < 4500; x++) {
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(1000);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(1000);
  }
}
