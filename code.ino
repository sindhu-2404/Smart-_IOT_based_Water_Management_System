#include "BluetoothSerial.h"
BluetoothSerial SerialBT;
String data=" ";
String bt_data=" ";

#define trig 12
#define echo 14
long distance,duration;
String dist_status="NORMAL";

#define buzzer 13

#define TdsSensorPin 35
float tdsValue;

//TURBIDITY SENSOR
#define turbidity 32
int turbidity_sense;


#define pump1 19
#define pump2 18
int p1=0;
int p2=0;
String p1_status="OFF";
String p2_status="OFF";

#include<LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27,16,2);

#define LED_BUILTIN 2
#define SENSOR  27   //IN SENSOR

long currentMillis = 0;
long previousMillis = 0;
int interval = 1000;
boolean ledState = LOW;
float calibrationFactor = 4.5;
volatile byte pulseCount = 0;
byte pulse1Sec = 0;
float flowRate = 0.0;
unsigned int flowMilliLitres = 0;
unsigned long totalMilliLitres = 0;

#define SENSOR1  26  //OUT SENSOR

long currentMillis1 = 0;
long previousMillis1 = 0;
int interval1 = 1000;
boolean ledState1 = LOW;
float calibrationFactor1 = 4.5;
volatile byte pulseCount1 = 0;
byte pulse1Sec1 = 0;
float flowRate1 = 0.0;
unsigned int flowMilliLitres1 = 0;
unsigned long totalMilliLitres1 = 0;

#define SENSOR2  25  //MED SENSOR

long currentMillis2 = 0;
long previousMillis2 = 0;
int interval2 = 1000;
boolean ledState2 = LOW;
float calibrationFactor2 = 4.5;
volatile byte pulseCount2 = 0;
byte pulse1Sec2 = 0;
float flowRate2 = 0.0;
unsigned int flowMilliLitres2 = 0;
unsigned long totalMilliLitres2 = 0;

void IRAM_ATTR pulseCounter()
{
  pulseCount++;
}
void IRAM_ATTR pulseCounter1()
{
  pulseCount1++;
}
void IRAM_ATTR pulseCounter2()
{
  pulseCount2++;
}
void setup()
{
  Serial.begin(115200);

  SerialBT.begin("ESP32_WATER");
  
  pinMode(TdsSensorPin,INPUT);

  pinMode(turbidity, INPUT);

  pinMode(trig,OUTPUT);
  pinMode(echo,INPUT);

  pinMode(buzzer,OUTPUT);
  digitalWrite(buzzer,LOW);

  pinMode(pump1, OUTPUT);
  digitalWrite(pump1,LOW);
  pinMode(pump2, OUTPUT);
  digitalWrite(pump2,LOW);

  lcd.init();
  lcd.backlight();

  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(SENSOR, INPUT_PULLUP);
  pinMode(SENSOR1, INPUT_PULLUP);
  pinMode(SENSOR2, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(SENSOR), pulseCounter, FALLING);
  attachInterrupt(digitalPinToInterrupt(SENSOR1), pulseCounter1, FALLING);
  attachInterrupt(digitalPinToInterrupt(SENSOR2), pulseCounter2, FALLING);
}
void distance_loop()
{
  digitalWrite(trig,LOW);
  delayMicroseconds(2);
  digitalWrite(trig,HIGH);
  delayMicroseconds(10);
  digitalWrite(trig,LOW);
  duration=pulseIn(echo,HIGH);
  distance=duration*0.034/2;

  Serial.print("Distance : ");Serial.println(distance);

  if(distance <= 5)
  {
    dist_status="FULL";
    digitalWrite(buzzer,HIGH);
  }
  else
  {
    dist_status="NORMAL";
    digitalWrite(buzzer,LOW);
  }
}
void loop()
{
  flow_loop();
  flow_loop1();
  flow_loop2();
  
  tds_loop();
  distance_loop();

  if(SerialBT.available() > 0)
  {
    data=" ";
    data=SerialBT.readString();
    Serial.print("DATA : ");Serial.println(data);
  } 

  if(data=="pump1" || data=="Pump1" || data=="PUMP1")
  {
    data=" ";
    p1=p1+1;
    if(p1==1)
    {
      p1_status="ON";
      digitalWrite(pump1,HIGH);
    }
    else
    {
      p1_status="OFF";
      p1=0;
      digitalWrite(pump1,LOW);
    }
  }
  else if(data=="pump2" || data=="Pump2" || data=="PUMP2")
  {
    data=" ";
    p2=p2+1;
    if(p2==1)
    {
      p2_status="ON";
      digitalWrite(pump2,HIGH);
    }
    else
    {
      p2_status="OFF";
      p2=0;
      digitalWrite(pump2,LOW);
    }
  }

  turbidity_sense=analogRead(turbidity);
  turbidity_sense=map(turbidity_sense,0,4096,0,10);

  if(turbidity_sense>=8)
  {
    turbidity_sense=0;
  }

  lcd.clear();
  lcd.print("IN Q: ");lcd.print(totalMilliLitres);
  lcd.setCursor(0,1);
  lcd.print("IN FR: ");lcd.print(flowRate);
  delay (1000);
  lcd.clear();
  lcd.print("OUT Q: ");lcd.print(totalMilliLitres1);
  lcd.setCursor(0,1);
  lcd.print("OUT FR: ");lcd.print(flowRate1);
  delay (1000);
  lcd.clear();
  lcd.print("MED Q: ");lcd.print(totalMilliLitres2);
  lcd.setCursor(0,1);
  lcd.print("MED FR: ");lcd.print(flowRate2);
  delay (1000);
  lcd.clear();
  lcd.print("TDS: ");lcd.print(tdsValue);
  lcd.setCursor(0,1);
  lcd.print("TURBIDITY : ");lcd.print(turbidity_sense);
  delay (1000);
  lcd.clear();
  lcd.print("DIST : ");lcd.print(distance);
  lcd.setCursor(0,1);
  lcd.print("LEVEL: ");lcd.print(dist_status);
  delay (1000);

  bt_data=String("TURBIDITY : ")+String(turbidity_sense)+String(" NTU")+"\n";
  bt_data+=String("TTD : ")+String(tdsValue)+String("ppm")+"\n";
  bt_data+=String("IN QUANTITY : ")+String(totalMilliLitres)+String("mL")+"\n";
  bt_data+=String("OUT QUANTITY : ")+String(totalMilliLitres1)+String("mL")+"\n";
  bt_data+=String("MED QUANTITY : ")+String(totalMilliLitres2)+String("mL")+"\n";
  bt_data+=String("IN PUMP : ")+String(p1_status)+"\n";
  bt_data+=String("TANK WATER DISTANCE : ")+String(distance)+String("cm")+"\n";
  bt_data+=String("TANK STATUS : ")+String(dist_status)+"\n";
  bt_data+=String("   ")+"\n";

  SerialBT.print(bt_data);
  delay (100);
}
void tds_loop()
{
  tdsValue=analogRead(TdsSensorPin);
  Serial.print("TDS VALUE : ");Serial.println(tdsValue);
}
void flow_loop()
{
  currentMillis = millis();
  if (currentMillis - previousMillis > interval) 
  {  
    pulse1Sec = pulseCount;
    pulseCount = 0;
    flowRate = ((1000.0 / (millis() - previousMillis)) * pulse1Sec) / calibrationFactor;
    previousMillis = millis();

    flowMilliLitres = (flowRate / 60) * 1000;

    totalMilliLitres += flowMilliLitres;
    Serial.print("Flow rate: ");
    Serial.print(int(flowRate));  // Print the integer part of the variable
    Serial.print("L/min");
    Serial.print("\t");       // Print tab space

    Serial.print("Output Liquid Quantity: ");
    Serial.print(totalMilliLitres);
    Serial.print("mL / ");
    Serial.print(totalMilliLitres / 1000);
    Serial.println("L");
  }
}
void flow_loop1()
{
  currentMillis1 = millis();
  if (currentMillis1 - previousMillis1 > interval1) 
  {  
    pulse1Sec1 = pulseCount1;
    pulseCount1 = 0;
    flowRate1 = ((1000.0 / (millis() - previousMillis1)) * pulse1Sec1) / calibrationFactor1;
    previousMillis1 = millis();

    flowMilliLitres1 = (flowRate1 / 60) * 1000;

    totalMilliLitres1 += flowMilliLitres1;
    Serial.print("Flow rate 1 : ");
    Serial.print(int(flowRate1));  // Print the integer part of the variable
    Serial.print("L/min");
    Serial.print("\t");       // Print tab space

    Serial.print("Output Liquid Quantity 1 : ");
    Serial.print(totalMilliLitres1);
    Serial.print("mL / ");
    Serial.print(totalMilliLitres1 / 1000);
    Serial.println("L");
  }
}
void flow_loop2()
{
  currentMillis2 = millis();
  if (currentMillis2 - previousMillis2 > interval2) 
  {  
    pulse1Sec2 = pulseCount2;
    pulseCount2 = 0;
    flowRate2 = ((1000.0 / (millis() - previousMillis2)) * pulse1Sec2) / calibrationFactor2;
    previousMillis2 = millis();

    flowMilliLitres2 = (flowRate2 / 60) * 1000;

    totalMilliLitres2 += flowMilliLitres2;
    Serial.print("Flow rate 2 : ");
    Serial.print(int(flowRate2));  // Print the integer part of the variable
    Serial.print("L/min");
    Serial.print("\t");       // Print tab space

    Serial.print("Output Liquid Quantity 2 : ");
    Serial.print(totalMilliLitres2);
    Serial.print("mL / ");
    Serial.print(totalMilliLitres2 / 1000);
    Serial.println("L");
  }
}
