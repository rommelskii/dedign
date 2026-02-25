#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <queue.h>
#include <buffer.h>
#include <rom.h>
#include <EEPROM.h>
#include <RtcDS3231.h>
#define REGISTER_CLK 6
#define READOUT_PIN 4 
#define READOUT_PIN2 5
#define CONFIRM_PIN 7
#define LOAD_PIN 8
#define WARN_PIN 2
#define RST_PIN 3

#define REVOKE_PIN 9
#define RESOLVE_PIN 10
#define PAGE_PIN 11

#define TEA 0
#define FRUC 1
#define CREAM 2

#define pulseClk() pulsePin(REGISTER_CLK)

LiquidCrystal_I2C lcd1(0x27, 20, 4);
LiquidCrystal_I2C lcd2(0x26, 20, 4);
RtcDS3231<TwoWire> Rtc(Wire);

const char* getItem(Order* order);
const char* getAddon(Order* order);
const char* getSize(Order* order);


void        pulsePin(int x);
void        readReadouts(unsigned short* bitstring);
void        decomposeBitstring(unsigned short* bitstring, Order *order);
void        loadOrderRegister();
void        printLCD(LiquidCrystal_I2C *lcd, char (*toWrite)[4][20]);
void        populateWriteBuffer(Buffer* buf, char (*toWrite)[4][20]);

void        updateAvailability(LiquidCrystal_I2C *lcd, int *page);
void        deductFromOrder(int common_stock[COMMON_STOCK_ITEMS], int powders[MAX_ITEMS], Order *order);
void        availabilityStockUpdate(int availability_stock[MAX_ITEMS], unsigned char size);
void printDateTime(const RtcDateTime &dt);

Buffer *orders;
int availabilityPage = 0;

RtcDateTime future;


void setup() {
  uint8_t *ptr = (uint8_t*)0x00;
  MCUSR &= GPIOR2;
  Serial.begin(9600);
  pinMode(REGISTER_CLK, OUTPUT);
  pinMode(READOUT_PIN, INPUT);
  pinMode(READOUT_PIN2, INPUT);
  pinMode(CONFIRM_PIN, INPUT);
  pinMode(LOAD_PIN, OUTPUT);
  pinMode(WARN_PIN, OUTPUT);
  pinMode(REVOKE_PIN, INPUT);
  pinMode(RESOLVE_PIN, INPUT);
  pinMode(PAGE_PIN, INPUT);

  digitalWrite(REGISTER_CLK, LOW);
  digitalWrite(LOAD_PIN, HIGH);
  digitalWrite(WARN_PIN, LOW);

  lcd1.init();
  lcd1.backlight();
  lcd2.init();
  lcd2.backlight();

  Serial.println("INITIALIZE");

  
  EEPROM.get(ROM_OFFSET_RTCDAT, future);

  /*
  do {
    Serial.println(*ptr, BIN);
    ptr++;
  } while (ptr != (uint8_t*)0x20);
   */

  Serial.println(MCUSR);
  Rtc.Begin();
  
  Serial.println(Rtc.GetDateTime().TotalSeconds());
  Serial.println(future.TotalSeconds());
  Serial.println(future.TotalSeconds() - Rtc.GetDateTime().TotalSeconds());

  //RtcDateTime prev; 
  //EEPROM.get(ROM_OFFSET_RTCDATA, prev);

  //Rtc.SetDateTime(now);
  // if(Rtc.GetDateTime() - future){
  //    resetValues();
  // } 
  for(unsigned char i = 0; i != COMMON_STOCK_ITEMS; i++){
    common_stock[i]       = (EEPROM.read(ROM_OFFSET_CURCOM + i * 2 + 1) << 8) ^ (EEPROM.read(ROM_OFFSET_CURCOM + i * 2));
  }
  for(unsigned char i = 0; i != MAX_ITEMS; i++){
    powder_stock[i] = (EEPROM.read(ROM_OFFSET_CURPOW + i * 2 + 1) << 8) ^ (EEPROM.read(ROM_OFFSET_CURPOW + i * 2));
  }
  for(unsigned char i = 0; i != SIZES; i++){
    
    tea_consumption[i] = (EEPROM.read(ROM_OFFSET_CONCOM + i * 8  + 1) << 8) ^ (EEPROM.read(ROM_OFFSET_CONCOM + i * 8));
    fruc_consumption[i] = (EEPROM.read(ROM_OFFSET_CONCOM + i * 8 + 3) << 8) ^ (EEPROM.read(ROM_OFFSET_CONCOM + i * 8 + 2));
    cream_consumption[i] = (EEPROM.read(ROM_OFFSET_CONCOM + i * 8 + 5) << 8) ^ (EEPROM.read(ROM_OFFSET_CONCOM + i * 8 + 4));
    powder_consumption[i] = (EEPROM.read(ROM_OFFSET_CONPOW + i * 2 + 1) << 8) ^ (EEPROM.read(ROM_OFFSET_CONPOW + i * 2));
    
  }
  orders = new Buffer;
  char toWrite[4][20] = {};
  availabilityStockUpdate(availability_stock, 0);
  updateAvailability(&lcd2, &availabilityPage);
  populateWriteBuffer(orders, &toWrite);
  printLCD(&lcd1, &toWrite);

}

void loop(){
  unsigned char confirmState = digitalRead(CONFIRM_PIN);
  static unsigned char confirmStatePrevious = HIGH;
  unsigned char resolveState = digitalRead(RESOLVE_PIN);
  static unsigned char resolveStatePrevious = HIGH;
  unsigned char pageState = digitalRead(PAGE_PIN);
  static unsigned char pageStatePrevious = HIGH;


  if ( !(Rtc.GetDateTime().TotalSeconds() - future.TotalSeconds()) > 0) {
    Serial.println("RESET");
    for(unsigned char i = 0; i != COMMON_STOCK_ITEMS; i++){
      common_stock[i]       = (EEPROM.read(ROM_OFFSET_DEFCOM + i * 2 + 1) << 8) ^ (EEPROM.read(ROM_OFFSET_DEFCOM + i * 2));
    }
    for(unsigned char i = 0; i != MAX_ITEMS; i++){
      powder_stock[i] = (EEPROM.read(ROM_OFFSET_DEFPOW + i * 2 + 1) << 8) ^ (EEPROM.read(ROM_OFFSET_DEFPOW + i * 2));
    }
    future = Rtc.GetDateTime() + 60;
    EEPROM.put(ROM_OFFSET_RTCDAT, future);
  }


  if (orders->getSize() == MAX_BUFFER_SIZE) {
    digitalWrite(WARN_PIN, HIGH);
  } else {
    digitalWrite(WARN_PIN, LOW);
  }

  char toWrite[4][20] = {};


  //this entire block load to queue
  if(confirmState == HIGH || confirmStatePrevious == LOW);
  else {
    unsigned short bitstring;
    Order order;

    loadOrderRegister();
    readReadouts(&bitstring);
    decomposeBitstring(&bitstring, &order);
    orders->addItem(order);

    lcd1.clear();
    populateWriteBuffer(orders, &toWrite);
    printLCD(&lcd1, &toWrite);
  }

  if (resolveState == HIGH || resolveStatePrevious == LOW);
  else {
    lcd1.clear();
    if (orders->getSize() == 0); // resolve head of buffer
    else {
      Order deductee = orders->getItem(0);
      orders->deleteItem(0);
      deductFromOrder(common_stock, powder_stock, &deductee);
    }
    populateWriteBuffer(orders, &toWrite);
    printLCD(&lcd1, &toWrite);
    updateAvailability(&lcd2, &availabilityPage);
  }

  if (pageState == HIGH || pageStatePrevious == LOW); 
  else {
    if (availabilityPage == 2) {
      availabilityPage = 0;
    } else {
      availabilityPage++;
    }
    //Serial.println(availabilityPage);
    updateAvailability(&lcd2, &availabilityPage);
  }

  confirmStatePrevious = confirmState;
  resolveStatePrevious = resolveState;
  pageStatePrevious = pageState;
}

const char* getItem(Order* order){
    return items[order->id];
//  return EEPROM.read(order->page + STRING_OFFSET);
}
const char* getAddon(Order* order){
    return addons[order->addon];
}
const char* getSize(Order* order){
    return (order->size) ? "L" : "M";
}

void readReadouts(unsigned short* bitstring){
  //Serial.println("START");
  *bitstring = 0;
  for(unsigned char i = 0; i != 8; i++){
    *bitstring ^= digitalRead(READOUT_PIN) << i;
    *bitstring ^= digitalRead(READOUT_PIN2) << (i + 8);
    pulseClk();
  }
  *bitstring ^= 0;
}  
void decomposeBitstring(unsigned short* bitstring, Order* order){
  // 0000 0000 0000 0000
  // 0000 0000 0100 0000
  order->id     = ((*bitstring >> 0x000C) & 0x000F);
  order->page   = ((*bitstring & 0x0C00) >> 0x000A);
  order->size   = ((*bitstring & 0x0080) >> 0x0007);
  order->addon  = ((*bitstring & 0x0030) >> 0x0004);
  order->amount = ((*bitstring & 0x000F));

  // Invert the fields
  order->id     = ((order->id & 0x01) << 3) | ((order->id & 0x02) << 1) | ((order->id & 0x04) >> 1) | ((order->id & 0x08) >> 3);
  order->page   = ((order->page & 0x01) << 1) | ((order->page & 0x02) >> 1);
  order->size   = order->size; // Single bit, no inversion needed
  order->addon  = ((order->addon & 0x01) << 1) | ((order->addon & 0x02) >> 1);
  order->amount = ((order->amount & 0x01) << 3) | ((order->amount & 0x02) << 1) | ((order->amount & 0x04) >> 1) | ((order->amount & 0x08) >> 3);
}
void printLCD(LiquidCrystal_I2C *lcd, char (*toWrite)[4][20]){
  lcd->clear();
  for (int i = 0; i < 4; i++) {
    for (int j = 0; j < strlen((*toWrite)[i]); j++) {
      lcd->setCursor(j, i);
      lcd->write((*toWrite)[i][j]);
    }
  } 
}
void populateWriteBuffer(Buffer* buf, char (*toWrite)[4][20]) {
  unsigned char i = 0;
  Serial.println(MCUSR);

  if (orders->getSize() != MAX_BUFFER_SIZE) {
    sprintf((*toWrite)[0], "Orders: %01d, %01d, %01d, %01d", (MCUSR & 0x08) >> 3, (MCUSR & 0x04) >> 2, (MCUSR & 0x02) >> 1, MCUSR & 0x01);
  } else {
    sprintf((*toWrite)[0], "Orders: %01d (FULL)", orders->getSize());
  }

  if (orders->getSize() < 3) {
    while (i < orders->getSize()) {
      Order order = orders->getItem(i);
      sprintf((*toWrite)[i+1], "%s %s %s %01d %01d", getItem(&order), getSize(&order), getAddon(&order), order.amount, availability_stock[order.id]);
      i++;
    }
  } else {
    while (i < 3) {
      Order order = orders->getItem(i);
      sprintf((*toWrite)[i+1], "%s %s %s %01d %01d", getItem(&order), getSize(&order), getAddon(&order), order.amount, availability_stock[order.id]);
      i++;
    }
  }
}

void pulsePin(int x) {
  digitalWrite(x, LOW);
  digitalWrite(x, HIGH);
}

void updateAvailability(LiquidCrystal_I2C *lcd, int *page) {
  char toWrite[4][20] = {};
  lcd->clear();
  if (*page == 0) {
    sprintf((toWrite)[0], "TEA  FRU  CRM      ");
    sprintf((toWrite)[1], "%01d %01d %01d     ", common_stock[0], common_stock[1], common_stock[2]);
    sprintf((toWrite)[2], "                   ");
    sprintf((toWrite)[3], "                   ");
  }
  else if (*page == 1) {
    sprintf((toWrite)[0], "WNTR OKNW DCHO     ");
    sprintf((toWrite)[1], "%01d %01d %01d     ", powder_stock[0], powder_stock[1], powder_stock[2]);
    sprintf((toWrite)[2], "BCHO MCHA TARO     ");
    sprintf((toWrite)[3], "%01d %01d %01d     ", powder_stock[3], powder_stock[4], powder_stock[5]);
  } else if (*page == 2) {
    sprintf((toWrite)[0], "CRML COCR HOKK     ");
    sprintf((toWrite)[1], "%01d %01d %01d", powder_stock[6], powder_stock[7], powder_stock[8]);
    sprintf((toWrite)[2], "STBR BLBR          ");
    sprintf((toWrite)[3], "%01d %01d", powder_stock[9], powder_stock[10]);
  }
  printLCD(lcd, &toWrite);
}
/*
void updateAvailability(LiquidCrystal_I2C *lcd, bool *page) {
  char toWrite[4][16] = {};
  lcd->clear();
  lcd->setCursor(0,0);
  if (*page == 0) {
    sprintf((toWrite)[0], "WNTR OKNW DCHO");
    sprintf((toWrite)[1], "%01d %01d %01d", availability_stock[0], availability_stock[1], availability_stock[2]);
    sprintf((toWrite)[2], "BCHO MCHA TARO");
    sprintf((toWrite)[3], "%01d %01d %01d", availability_stock[3], availability_stock[4], availability_stock[5]);
  } else if (*page == 1) {
    sprintf((toWrite)[0], "SLTC COCR HOKK");
    sprintf((toWrite)[1], "%01d %01d %01d", availability_stock[6], availability_stock[7], availability_stock[8]);
    sprintf((toWrite)[2], "STBR BLBR");
    sprintf((toWrite)[3], "%01d %01d", availability_stock[9], availability_stock[10]);
  }
  printLCD(lcd, &toWrite);
}
*/

void deductFromOrder(int common_stock[COMMON_STOCK_ITEMS], int powders[MAX_ITEMS], Order *order) {
  unsigned int order_id = order->id;
  int size = order->size;
  common_stock[TEA] = common_stock[TEA] - order->amount * tea_consumption[size];
  common_stock[FRUC] = common_stock[FRUC] - order->amount * fruc_consumption[size];
  common_stock[CREAM] = common_stock[CREAM] - order->amount * cream_consumption[size];
  powder_stock[order_id] = powder_stock[order_id] - order->amount * powder_consumption[size];
  availabilityStockUpdate(availability_stock, size);
}

/*
stock update algo
1. determine number of sellable orders depending on 
    a. Tea (index 0)
    b. Fructose (index 1)
    c. Cream (index 2)
    d. Flavor (index 3)
2. store those values in an array
3. return index of least element and use that value to find stock 
*/
int findIndexOfSmallest(int arr[], int size) {

  int minIndex = 0; 
  int minValue = arr[0]; 

  for (int i = 1; i < size; ++i) {
    if (arr[i] < minValue) { 
      minValue = arr[i];
      minIndex = i;
    }
  }

  return minIndex;
}

void availabilityStockUpdate(int availability_stock[MAX_ITEMS], unsigned char size) {
  int buf[COMMON_STOCK_ITEMS + 1] = {0, 0, 0, 0}; // +1 for flavor
  /*
  Serial.print(common_stock[0]); Serial.print(" ");
  Serial.print(common_stock[1]); Serial.print(" ");
  Serial.print(common_stock[2]); Serial.print(" ");
  Serial.println();
  */
  for (int i = 0; i < MAX_ITEMS; i++) {
    
    buf[0] = (int)(common_stock[TEA]/tea_consumption[size]);
    buf[1] = (int)(common_stock[FRUC]/fruc_consumption[size]);
    buf[2] = (int)(common_stock[CREAM]/cream_consumption[size]);
    buf[3] = (int)(powder_stock[i]/powder_consumption[size]);
    int min_index = findIndexOfSmallest(buf, COMMON_STOCK_ITEMS + 1);
    availability_stock[i] = buf[min_index];
    /*
    Serial.print(buf[0]); Serial.print(" ");
    Serial.print(buf[1]); Serial.print(" ");
    Serial.print(buf[2]); Serial.print(" ");
    Serial.print(buf[3]); Serial.print(" ");
    Serial.println();
    */
  }

  for(unsigned int i = 0; i != COMMON_STOCK_ITEMS; i++){
    EEPROM.write(ROM_OFFSET_CURCOM + 1 + i * 2, (common_stock[i] & 0xFF00) >> 8);
    EEPROM.write(ROM_OFFSET_CURCOM + i * 2, (common_stock[i] & 0x00FF));
  
  } 
  for(unsigned int i = 0; i != MAX_ITEMS; i++){
    EEPROM.write(ROM_OFFSET_CURPOW + 1 + i * 2, (powder_stock[i] & 0xFF00) >> 8);
    EEPROM.write(ROM_OFFSET_CURPOW + i * 2, (powder_stock[i] & 0x00FF));
  }

}
void loadOrderRegister(){
  digitalWrite(LOAD_PIN, LOW);
  pulseClk();
  digitalWrite(LOAD_PIN, HIGH);
}

void printDateTime(const RtcDateTime &dt)
{
  char datestring[26];

  snprintf_P(datestring,
             countof(datestring),
             PSTR("%02u/%02u/%04u %02u:%02u:%02u"),
             dt.Month(),
             dt.Day(),
             dt.Year(),
             dt.Hour(),
             dt.Minute(),
             dt.Second());
  Serial.print(datestring);
}



