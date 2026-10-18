#include "FS.h"
#include <Arduino.h>
#include <cstdint>

//////////////////////////////////////////////
//        RemoteXY include library          //
//////////////////////////////////////////////

// можете включить вывод отладочной информации в Serial на 115200
//#define REMOTEXY__DEBUGLOG    

// определение режима соединения и подключение библиотеки RemoteXY 
#define REMOTEXY_MODE__WIFI_POINT

#include <ESP8266WiFi.h>

// настройки соединения 
#define REMOTEXY_WIFI_SSID "RemoteXY"
#define REMOTEXY_WIFI_PASSWORD "12345678"
#define REMOTEXY_SERVER_PORT 6377


#include <RemoteXY.h>

// конфигурация интерфейса RemoteXY  
#pragma pack(push, 1)  
uint8_t const PROGMEM RemoteXY_CONF_PROGMEM[] =   // 42 bytes V19 
  { 255,2,0,0,0,35,0,19,0,0,0,69,83,80,56,50,54,54,0,82,
  2,106,200,200,84,1,1,1,0,5,44,125,59,59,154,38,43,43,32,65,
  26,31 };
  
// структура определяет все переменные и события вашего интерфейса управления 
struct {
    // input variables
  int8_t joystick_01_x; // oт -100 до 100
  int8_t joystick_01_y; // oт -100 до 100

    // other variable
  uint8_t connect_flag;  // =1 if wire connected, else =0

} RemoteXY;   
#pragma pack(pop)
 
/////////////////////////////////////////////
//           END RemoteXY include          //
/////////////////////////////////////////////


enum class Direction { Forward, Backward, Stop };

class Motor{
private:
  uint8_t in1;
  uint8_t in2;

public:
  Motor(uint8_t pin1, uint8_t pin2) : in1(pin1), in2(pin2){}

  void init(){
    pinMode(in1, OUTPUT);
    pinMode(in2, OUTPUT);
  }

  void set(Direction dir, uint8_t speed = 0){
    switch (dir) {
      case Direction::Forward:
        analogWrite(in1, speed);
        analogWrite(in2, 0);
        break;
      case Direction::Backward:
        analogWrite(in1, 0);
        analogWrite(in2, speed);
        break;
      default:
        analogWrite(in1, 0);
        analogWrite(in2, 0);
        break;
    }
  }
};

class MotorsControl {
private:
  Motor leftFront  {D6, D5};
  Motor rightFront {D7, D8};
  Motor leftBack   {D2, D1};
  Motor rightBack  {D3, D4};

  void all_motors(Direction dir, uint8_t speed = 0){
    leftFront.set(dir, speed);
    rightFront.set(dir, speed);

    leftBack.set(dir, speed);
    rightBack.set(dir, speed);
  }

public:
  void init(){
    leftFront.init();
    rightFront.init();
    leftBack.init();
    rightBack.init();

    analogWriteRange(255); 
    stop();
  }

  void stop() { all_motors(Direction::Stop); }

  void forward(uint8_t speed) { all_motors(Direction::Forward, speed); }

  void backward(uint8_t speed) { all_motors(Direction::Backward, speed); }

  void right(uint8_t speed) {
    leftFront.set(Direction::Forward, speed);
    rightFront.set(Direction::Stop);

    leftBack.set(Direction::Forward, speed);
    rightBack.set(Direction::Stop);
  }

  void left(uint8_t speed) {
    leftFront.set(Direction::Stop);
    rightFront.set(Direction::Forward, speed);

    leftBack.set(Direction::Stop);
    rightBack.set(Direction::Forward, speed);
  }
};

MotorsControl Motors;

constexpr uint8_t JOYSTICK_DEADZONE = 40;
constexpr uint8_t MIN_PWM = 170;

uint32_t lastPrint = 0;

void setup() 
{
  RemoteXY_Init ();  // initialization by macros 
   
  // TODO you setup code
  Serial.begin(115200);
  Serial.setTimeout(50);
  
  Motors.init();
}

void loop() 
{ 
  RemoteXYEngine.handler ();   
    
  // TODO you loop code
  // используйте структуру RemoteXY для передачи данных
  // не используйте функцию delay(), вместо нее используйте RemoteXYEngine.delay() 

  if(millis() - lastPrint >= 10){
    lastPrint = millis();
/*
    Serial.print("X: ");
    Serial.print(RemoteXY.joystick_01_x);
    Serial.print(" Y: ");
    Serial.println(RemoteXY.joystick_01_y);
*/

    int8_t x = RemoteXY.joystick_01_x;
    int8_t y = RemoteXY.joystick_01_y;

    if(!RemoteXY.connect_flag || (abs(y) < JOYSTICK_DEADZONE && abs(x) < JOYSTICK_DEADZONE)){
      Motors.stop();
      return;
    }

    int8_t dir = max(abs(x), abs(y));
    uint8_t speed = map(dir, JOYSTICK_DEADZONE, 100, MIN_PWM, 255);

    if(abs(y) >= abs(x)){
      if(y > 0) Motors.forward(speed);
      else Motors.backward(speed);
    }
    else{
      if(x > 0) Motors.right(speed);
      else Motors.left(speed);     
    }
  }
}

