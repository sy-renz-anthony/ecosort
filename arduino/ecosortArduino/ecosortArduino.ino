#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

Servo mainServo, containerServo;

const int PIN_IR = 4;
const int PIN_BIO_PROXIMITY = 9;
const int PIN_EWASTE_PROXIMITY = 11;
const int PIN_NONBIO_PROXIMITY = 10;
const int PIN_TRIG = 8;
const int PIN_BUZZER = 12;
const int PIN_LED=13;
const int PIN_LED2=5;

char STATE_IDLE = 'a',
     STATE_IDENTIFYING = 'b',
     STATE_DUMPING = 'c',
     STATE_ERROR = 'e';

char currentState = STATE_IDLE;

char TYPE_BIODEGRADABLE = 'b',
     TYPE_NONBIODEGRADABLE = 'n',
     TYPE_EWASTE = 'h',
     TYPE_NULL='0',
     TYPE_ERROR='`';

bool isInitializing;
char inputString[100];
byte index;

LiquidCrystal_I2C lcd(0x27, 16, 2);

int counter;

int handDetected;

bool bioIsFull, nonBioIsFull, eWasteIsFull;

long duration;
float distanceCm;

String outputLine1, outputLine2;

unsigned long currentTime, previousSerialUpdate;
char garbageType;


void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);
  pinMode(PIN_IR, INPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_BIO_PROXIMITY, INPUT);
  pinMode(PIN_NONBIO_PROXIMITY, INPUT);
  pinMode(PIN_EWASTE_PROXIMITY, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_LED2, OUTPUT);

  mainServo.attach(3);
  containerServo.attach(2);

  moveToIdle();
  containerServo.write(180);

  lcd.init();
  lcd.backlight();

  counter=0;
  handDetected = 0;
  bioIsFull=false;
  nonBioIsFull=false;
  eWasteIsFull=false;

  outputLine1="";
  outputLine2="";

  isInitializing=true;
  garbageType=TYPE_NULL;

  lcd.setCursor(0, 0);
  lcd.print("Initializing...");
  lcd.setCursor(0, 1);
  lcd.print("                ");
}



void loop() {
  currentTime=millis();
  processMessage();
  if(isInitializing){
    return;
  }

//---------------------------------------------------------- sensor readings  ----------------------------------------------------------------------
  handDetected = digitalRead(PIN_IR);
  readBioLevel();
  readNonBioLevel();
  readEwasteLevel();
//----------------------------------------------------------------------------------------------------------------------------------------------------  

  /*
  if(counter==0){
    moveToBio();
  }else if(counter==1){
    moveToEwaste();
  }else if(counter==2){
    moveToNonBio();
  }else if(counter==3){
    moveToDispose();
  }
  
  counter++;
  if(counter>3){
    counter=0;
  }
  //*/
//----------------------------------------------------------- Sensor Data interpretation -----------------------------------------------------------------
  if(currentState == STATE_IDLE){
    outputLine1="Ready           ";
    if(handDetected == LOW){
      currentState = STATE_IDENTIFYING;
      Serial.println("hand detected...");
      tone(PIN_BUZZER, 1000);
      delay(500);
      noTone(PIN_BUZZER);
      moveToCamera();
      digitalWrite(PIN_LED, HIGH);
      digitalWrite(PIN_LED2, HIGH);
      garbageType = TYPE_NULL;
      Serial.println("tR");
    }
  }else if(currentState == STATE_IDENTIFYING){
    if(garbageType==TYPE_ERROR){
      outputLine1="Network Error...";
      currentState=STATE_DUMPING;
    }else if(garbageType==TYPE_NULL){
      outputLine1="Identifying...  ";
    }else{
      if(garbageType==TYPE_BIODEGRADABLE){
        outputLine1="Biodegradable   ";
      }else if(garbageType==TYPE_NONBIODEGRADABLE){
        outputLine1="NonBiodegradable";
      }else{
        outputLine1="E-Waste         ";
      }
      currentState=STATE_DUMPING;
    }

  }else if(currentState == STATE_DUMPING){
    digitalWrite(PIN_LED, LOW);
    digitalWrite(PIN_LED2, LOW);
    if(garbageType==TYPE_BIODEGRADABLE){
      if(bioIsFull){
        tone(PIN_BUZZER, 1000);
        delay(500);
        noTone(PIN_BUZZER);
        delay(200);
        tone(PIN_BUZZER, 1000);
        delay(500);
        noTone(PIN_BUZZER);
        delay(200);
        tone(PIN_BUZZER, 1000);
        delay(500);
        noTone(PIN_BUZZER);
        delay(200);
        tone(PIN_BUZZER, 1000);
        delay(500);
        noTone(PIN_BUZZER);
        moveToDispose();
        
      }else{
        tone(PIN_BUZZER, 1000);
        delay(200);
        noTone(PIN_BUZZER);
        delay(200);
        tone(PIN_BUZZER, 1000);
        delay(200);
        noTone(PIN_BUZZER);
        moveToBio();
        Serial.print("tS");
          Serial.println(garbageType);
      }
      
    }else if(garbageType==TYPE_NONBIODEGRADABLE){
      if(nonBioIsFull){
        tone(PIN_BUZZER, 1000);
        delay(500);
        noTone(PIN_BUZZER);
        delay(200);
        tone(PIN_BUZZER, 1000);
        delay(500);
        noTone(PIN_BUZZER);
        delay(200);
        tone(PIN_BUZZER, 1000);
        delay(500);
        noTone(PIN_BUZZER);
        delay(200);
        tone(PIN_BUZZER, 1000);
        delay(500);
        noTone(PIN_BUZZER);
        moveToDispose();
      }else{
        tone(PIN_BUZZER, 1000);
        delay(200);
        noTone(PIN_BUZZER);
        delay(200);
        tone(PIN_BUZZER, 1000);
        delay(200);
        noTone(PIN_BUZZER);
        moveToNonBio();
        Serial.print("tS");
          Serial.println(garbageType);
      }
      
    }else if(garbageType==TYPE_EWASTE){
      if(eWasteIsFull){
        tone(PIN_BUZZER, 1000);
        delay(500);
        noTone(PIN_BUZZER);
        delay(200);
        tone(PIN_BUZZER, 1000);
        delay(500);
        noTone(PIN_BUZZER);
        delay(200);
        tone(PIN_BUZZER, 1000);
        delay(500);
        noTone(PIN_BUZZER);
        delay(200);
        tone(PIN_BUZZER, 1000);
        delay(500);
        noTone(PIN_BUZZER);
        moveToDispose();
      }else{
        tone(PIN_BUZZER, 1000);
        delay(200);
        noTone(PIN_BUZZER);
        delay(200);
        tone(PIN_BUZZER, 1000);
        delay(200);
        noTone(PIN_BUZZER);
        moveToEwaste();
        Serial.print("tS");
          Serial.println(garbageType);
      }
      
    }else{
      tone(PIN_BUZZER, 1000);
      delay(500);
      noTone(PIN_BUZZER);
      delay(200);
      tone(PIN_BUZZER, 1000);
      delay(500);
      noTone(PIN_BUZZER);
      delay(200);
      tone(PIN_BUZZER, 1000);
      delay(500);
      noTone(PIN_BUZZER);
      delay(200);
      tone(PIN_BUZZER, 1000);
      delay(500);
      noTone(PIN_BUZZER);
      moveToDispose();
    }
    moveToIdle();
    currentState=STATE_IDLE;
  }else if(currentState == STATE_ERROR){

  }

  /*
  Serial.print("bioIsFull: ");
  Serial.print(bioIsFull);
  Serial.print("     nonBioFull: ");
  Serial.print(nonBioIsFull);
  Serial.print("     eWasteIsFull: ");
  Serial.println(eWasteIsFull);
  */
//--------------------------------------------------------------------------------------------------------------------------------------------------------


//-------------------------------------------------------- data processing for lcd display ---------------------------------------------------------------

  if(!bioIsFull && !nonBioIsFull && !eWasteIsFull){
    outputLine2="All bins are ok!";
  }else{
    outputLine2="!: ";
    if(bioIsFull){
      outputLine2 = outputLine2+"Bio ";
    }
    if(nonBioIsFull){
      outputLine2 = outputLine2+"NonB ";
    }
    if(eWasteIsFull){
      outputLine2 = outputLine2+"eWst ";
    }
    outputLine2=outputLine2+"          ";
  }
  lcd.setCursor(0, 0);
  lcd.print(outputLine1);
  lcd.setCursor(0, 1);
  lcd.print(outputLine2);
//--------------------------------------------------------------------------------------------------------------------------------------------------------
}

void moveToBio(){
  delay(1000);
  mainServo.write(0);
  delay(1000);
  containerServo.write(90);
  delay(1000);
  containerServo.write(180);
}

void moveToNonBio(){
  delay(1000);
  mainServo.write(180);
  delay(1000);
  containerServo.write(90);
  delay(1000);
  containerServo.write(180);
}

void moveToEwaste(){
  delay(1000);
  mainServo.write(40);
  delay(1000);
  containerServo.write(90);
  delay(1000);
  containerServo.write(180);
}

void moveToDispose(){
  delay(1000);
  mainServo.write(130);
  delay(1000);
  containerServo.write(90);
  delay(1000);
  containerServo.write(180);
}

void moveToIdle(){
  delay(1000);
  mainServo.write(60);
}

void moveToCamera(){
  delay(1000);
  mainServo.write(170);
}

void readBioLevel(){
  delay(100);
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  duration = pulseIn(PIN_BIO_PROXIMITY, HIGH);

  distanceCm = (duration * 0.0343) / 2.0;

  if(distanceCm < 4){
    bioIsFull=true;
  }else{
    bioIsFull=false;
  }

  /*
  Serial.print("bio Distance: ");
  Serial.print(distanceCm);
  Serial.print(" cm");
  Serial.print("     isBiofull: ");
  Serial.println(bioIsFull);
  //*/
}

void readNonBioLevel(){
  delay(100);
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  duration = pulseIn(PIN_NONBIO_PROXIMITY, HIGH);

  distanceCm = (duration * 0.0343) / 2.0;

  if(distanceCm < 5){
    nonBioIsFull=true;
  }else{
    nonBioIsFull=false;
  }

  /*
  Serial.print("nonBio Distance: ");
  Serial.print(distanceCm);
  Serial.print(" cm");
  Serial.print("     isNonBiofull: ");
  Serial.println(nonBioIsFull);
  */
}

void readEwasteLevel(){
  delay(100);
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  duration = pulseIn(PIN_EWASTE_PROXIMITY, HIGH);

  distanceCm = (duration * 0.0343) / 2.0;

  if(distanceCm < 4){
    eWasteIsFull=true;
  }else{
    eWasteIsFull=false;
  }

  /*
  Serial.print("eWaste Distance: ");
  Serial.print(distanceCm);
  Serial.print(" cm");
  Serial.print("     isEwastefull: ");
  Serial.println(eWasteIsFull);
  //*/
}

void processMessage(){
  while(Serial.available() > 0){
    char letter = Serial.read();

    if(letter == '\n'){
      inputString[index] = '\0';
      if(inputString[0] == 'g' && inputString[1] == 'o' && isInitializing){
        isInitializing=false;
        Serial.println("GO");
        tone(PIN_BUZZER, 1000);
        delay(300);
        noTone(PIN_BUZZER);
        delay(300);
        tone(PIN_BUZZER, 1000);
        delay(300);
        noTone(PIN_BUZZER);
      }else{
        if(currentState == STATE_IDENTIFYING){
          if(inputString[0] == 'o'){
            if(inputString[1] == TYPE_BIODEGRADABLE){
              garbageType = TYPE_BIODEGRADABLE;
            }else if(inputString[1] == TYPE_NONBIODEGRADABLE){
              garbageType = TYPE_NONBIODEGRADABLE;
            }else if(inputString[1] == TYPE_EWASTE){
              garbageType = TYPE_EWASTE;
            }else{
              garbageType=TYPE_ERROR;
            }
          }
        }else{
          Serial.println(inputString);
        }
      }
      index=0;
    }else{
      if(index < sizeof(inputString) -1){
        inputString[index++] = letter;
      }
    }
  }
}