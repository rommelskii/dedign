#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

#define MAX_ITEMS 8


#define REGISTER_CLK 6
#define READOUT_PIN 5
#define CONFIRM_PIN 7
#define LOAD_PIN 8

LiquidCrystal_I2C lcd(0x20, 16, 2);


const char* items[MAX_ITEMS] = {
    "Espresso",   "Americano", "Latte", 
    "Cappuccino", "Macchiato", "Mocha", 
    "Flat White", "Cortado"
};


const char* getItem(unsigned char* id);
const char* getSize(unsigned char* size);
const char* getAmount(unsigned char* amount);
void        loadRegister();
void        readReadout(unsigned char* bitstring);
void        decomposeBitstring(unsigned char* bitstring, unsigned char* id, unsigned char* size, unsigned char* amount);
void        pulseClk();

void setup() {
  Serial.begin(9600);
  
  pinMode(REGISTER_CLK, OUTPUT);
  pinMode(READOUT_PIN, INPUT);
  pinMode(CONFIRM_PIN, INPUT);
  pinMode(LOAD_PIN, OUTPUT);
  
  digitalWrite(REGISTER_CLK, LOW);
  digitalWrite(LOAD_PIN, HIGH);
  
  lcd.init();
  lcd.clear();
  lcd.backlight();

}

void loop(){
  unsigned int confirmState = digitalRead(CONFIRM_PIN);
  static unsigned int confirmStatePrevious = HIGH;

  if(confirmState == HIGH || confirmStatePrevious == LOW);      //prevent repeats when user is holding button
  else{
    unsigned char bitstring = 0x0;
    unsigned char id;
    unsigned char size;
    unsigned char amount;

    loadRegister();
    readReadout(&bitstring);
    decomposeBitstring(&bitstring, &id, &size, &amount);

    char toWrite[256] = {};
    sprintf(toWrite, "%s %s, %d orders", getItem(&id), getSize(&size), amount);
    
    lcd.clear();
    lcd.setCursor(2,0);
    lcd.print(toWrite);
    
    Serial.println(toWrite);
  }
  confirmStatePrevious = confirmState;
}

const char* getItem(unsigned char* id){
    return items[*id];
}

const char* getSize(unsigned char* size){
    return (*size) ? "Large" : "Medium";
}

void loadRegister(){
  digitalWrite(LOAD_PIN, LOW);
  digitalWrite(LOAD_PIN, HIGH);
}

void readReadout(unsigned char* bitstring){
  unsigned int i= 0;
  *bitstring = 0x0;

  while(i != 8){
    *bitstring = ~((*bitstring) ^ (digitalRead(READOUT_PIN) << i));
    pulseClk();
    i++;
  }
}  

void decomposeBitstring(unsigned char* bitstring, unsigned char* id, unsigned char* size, unsigned char* amount){
  Serial.println();
  *id     = ((*bitstring) & 0xE0) >> 0x5;
  *size   = ((*bitstring) & 0x10) >> 0x4;
  *amount = ((*bitstring) & 0x0F);  
}

void pulseClk(){
  digitalWrite(REGISTER_CLK, LOW);
  digitalWrite(REGISTER_CLK, HIGH);
}