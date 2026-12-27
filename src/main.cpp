#include <Arduino.h>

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
uint8_t const PROGMEM RemoteXY_CONF_PROGMEM[] =   // 44 bytes V19 
  { 255,3,0,0,0,37,0,19,0,0,0,69,83,80,56,50,54,54,0,82,
  1,200,70,1,1,2,0,5,153,28,40,40,32,2,26,31,3,18,3,16,
  29,2,2,26 };
  
// структура определяет все переменные и события вашего интерфейса управления 
struct {
    // input variables
  int8_t joystick_01_x; // oт -100 до 100
  int8_t joystick_01_y; // oт -100 до 100
  uint8_t selectorSwitch_01; // oт 0 до 1

    // other variable
  uint8_t connect_flag;  // =1 if wire connected, else =0

} RemoteXY;   
#pragma pack(pop)
 
/////////////////////////////////////////////
//           END RemoteXY include          //
/////////////////////////////////////////////


enum class Direction : uint8_t { Forward, Backward, Stop };

class Motor{
private:
  const uint8_t in1;
  const uint8_t in2;

  Direction lastDir;
  uint8_t lastSpeed;
 
public:
  Motor(uint8_t pin1, uint8_t pin2) : in1(pin1), in2(pin2){}

  void init(){
    pinMode(in1, OUTPUT);
    pinMode(in2, OUTPUT);

    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);

    lastDir = Direction::Stop;
    lastSpeed = 0;
  }

  void set(Direction dir, uint8_t speed = 0){
    if(lastDir == dir && lastSpeed == speed)
      return;

    switch (dir) {
      case Direction::Forward:
        analogWrite(in2, 0);
        analogWrite(in1, speed);    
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

    lastDir = dir;
    lastSpeed = speed;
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
constexpr uint8_t CONTROL_INTERVAL = 10;

uint32_t lastControl = 0;

void setup() 
{
  Motors.init();

  RemoteXY_Init ();  // initialization by macros 
   
  // TODO you setup code
  Serial.begin(115200);
  Serial.setTimeout(50);
}

void loop() 
{ 
  RemoteXYEngine.handler ();   
    
  // TODO you loop code
  // используйте структуру RemoteXY для передачи данных
  // не используйте функцию delay(), вместо нее используйте RemoteXYEngine.delay() 

  if(millis() - lastControl < CONTROL_INTERVAL)
    return;
    
  lastControl = millis();

/*
  Serial.print("X: ");
  Serial.print(RemoteXY.joystick_01_x);
  Serial.print(" Y: ");
  Serial.println(RemoteXY.joystick_01_y);
*/

  int8_t& joy_x = RemoteXY.joystick_01_x;
  int8_t& joy_y = RemoteXY.joystick_01_y;

  // Проверяем потерю соединения
  if(!RemoteXY.connect_flag || WiFi.softAPgetStationNum() == 0){  
    Motors.stop();

    if(joy_x) joy_x = 0;
    if(joy_y) joy_y = 0;

    return;
  }
  
  // Проверяем мертвую зону джойстика
  if(abs(joy_y) < JOYSTICK_DEADZONE && abs(joy_x) < JOYSTICK_DEADZONE){
    Motors.stop();
    return;
  }

  // Проверяем переключатель на 2 режима (плавный и резкий)
  int8_t magnitude = max(abs(joy_x), abs(joy_y));
  uint8_t speed;
  if (RemoteXY.selectorSwitch_01)
    speed = 255;
  else
    speed = map(magnitude, JOYSTICK_DEADZONE, 100, MIN_PWM, 255);

  // Основная логика движения
  if(abs(joy_y) >= abs(joy_x)){
    if(joy_y > 0) Motors.forward(speed);
    else Motors.backward(speed);
  }
  else{
    if(joy_x > 0) Motors.right(speed);
    else Motors.left(speed);     
  }
}