#include <RTClib.h>
#include <Adafruit_NeoPixel.h>
#include <AccelStepper.h>

#define FULLSTEP 4
#define STEP_PER_REVOLUTION 2048
#define NUM_LEDS 60
AccelStepper stepper(FULLSTEP, 13, 12, 11, 10);

// Motor pause variables
bool motorPaused = false;
unsigned long pauseStartTime = 0;
const unsigned long pauseDuration = 5000;

unsigned long previousTime = 0;
const unsigned long interval = 1000;
RTC_DS1307 rtc;

Adafruit_NeoPixel strip(60, 9, NEO_GRB + NEO_KHZ800);

const int buzzerPin = 8;

struct Event {
  uint8_t day;
  uint16_t startTime;
  uint16_t endTime;
};
#define SUNDAY 0
#define MONDAY 1
#define TUESDAY 2
#define WEDNESDAY 3
#define THURSDAY 4
#define FRIDAY 5
#define SATURDAY 6
// Convert hours and minutes into total minutes
// Example: 10:50 = 650 minutes

Event schedule[] = {
  { MONDAY, 600, 650 },
  { MONDAY, 660, 710 },
  { MONDAY, 780, 830 },

  { TUESDAY, 480, 555 },
  { TUESDAY, 960, 1070 },

  { WEDNESDAY, 600, 650 },
  { WEDNESDAY, 660, 710 },
  { WEDNESDAY, 780, 830 },

  { THURSDAY, 480, 555 },
  { THURSDAY, 960, 1070 },
  {THURSDAY,155,156},

  { FRIDAY, 600, 650 },
  { FRIDAY, 660, 710 },
  { FRIDAY, 780, 830 }
};

const int numEvents = sizeof(schedule) / sizeof(schedule[0]);

char daysOfTheWeek[7][12] = {
  "Sunday",
  "Monday",
  "Tuesday",
  "Wednesday",
  "Thursday",
  "Friday",
  "Saturday"
};

void setup() {
  Serial.begin(9600);

  strip.begin();
  strip.clear();
  strip.show();
  pinMode(buzzerPin, OUTPUT);
noTone(buzzerPin);
  stepper.setMaxSpeed(1500);
  stepper.setSpeed(300);



  // Initialize RTC
  if (!rtc.begin()) {
    Serial.println("Couldn't find RTC");
    Serial.flush();
    while (1)
      ;
  }

  // Set time only once (optional)//
//rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
}
void loop() {
  if (millis() - previousTime >= interval) {
    previousTime = millis();

    DateTime now = rtc.now();

    displayClock(now);

    checkEventAlarm(now);

    if (checkSchedule(now)) {
      Serial.println("It is on scheduled time");
    } else {
      Serial.println("It is NOT on scheduled time");
    }

    printTime(now);
  }
  if (motorPaused==false) {
    // if (millis() - pauseStartTime >= pauseDuration) {
    //   motorPaused = false;
    //   Serial.println("motor restarting");
    // }
      stepper.runSpeed();

  } else {
     if (millis() - pauseStartTime >= pauseDuration) {
      motorPaused = false;
      Serial.println("motor restarting");
    
  }
}
}
bool checkSchedule(DateTime now) {



  int currentDay = now.dayOfTheWeek();

  int currentTime = now.hour() * 60 + now.minute();

  for (int i = 0; i < numEvents; i++) {

    if (currentDay == schedule[i].day && currentTime >= schedule[i].startTime && currentTime < schedule[i].endTime) {

      return true;
    }
  }

  return false;
}


void printTime(DateTime time) {
  Serial.print("Date & Time: ");
  Serial.print(time.year(), DEC);
  Serial.print("/");
  Serial.print(time.month(), DEC);
  Serial.print("/");
  Serial.print(time.day(), DEC);
  Serial.print(" (");
  Serial.print(daysOfTheWeek[time.dayOfTheWeek()]);
  Serial.print(") ");
  Serial.print(time.hour(), DEC);
  Serial.print(":");
  Serial.print(time.minute(), DEC);
  Serial.print(":");
  Serial.println(time.second(), DEC);
}

void displayClock(DateTime now) {

  strip.clear();
  for (int i = 0; i < 60; i += 5) {
  strip.setPixelColor(i, strip.Color(40, 40, 40));
}

  int minutePosition = now.minute();

  int hourPosition = ((now.hour() %12)*5) +(now.minute() /12);

  hourPosition %= strip.numPixels();
  strip.setPixelColor(hourPosition, strip.Color(0, 0, 255));

  strip.setPixelColor(minutePosition, strip.Color(255, 0, 0));

  displayEvents(now);

  strip.show();
}
void displayEvents(DateTime now) {

  int currentDay = now.dayOfTheWeek();
  int currentHour = now.hour();

  for (int i = 0; i < numEvents; i++) {

int eventStartHour = schedule[i].startTime/60;
int eventEndHour= (schedule[i].endTime-1)/60;
    if (currentDay == schedule[i].day &&
        currentHour >=eventStartHour && 
        currentHour <= eventEndHour) {
int eventPosition = schedule[i].startTime%60;
      
      strip.setPixelColor(eventPosition, strip.Color(0,255,0));
    }
  }
}
void checkEventAlarm(DateTime now) {

  int currentDay = now.dayOfTheWeek();
  int currentTime = now.hour() * 60 + now.minute();

  int today = now.year() * 10000 + now.month() * 100 + now.day();

  static int lastAlarmDate[20];

  for (int i = 0; i < numEvents; i++) {

    if (currentDay == schedule[i].day && currentTime == schedule[i].startTime && lastAlarmDate[i] != today) {

      motorPaused = true;

      lastAlarmDate[i] = today;

      Serial.println("Event Started!");
      Serial.println("Motor stopping.");

      // Buzzer
      for (int j = 0; j < 3; j++) {

Serial.println("BUZZER ACTIVATED");
        tone(buzzerPin, 2000);
        delay(200);

        noTone(buzzerPin);
        delay(200);
      }

      // NeoPixel animation
      eventAnimation();

      // Start the 5-second timer AFTER the animation
      pauseStartTime = millis();

      Serial.println("5 second motor pause started.");
    }
  }
}
void eventAnimation() {

  for (int repeat = 0; repeat < 3; repeat++) {

    for (int i = 0; i < strip.numPixels(); i++) {

      strip.clear();

      strip.setPixelColor(i, strip.Color(255, 255, 0));

      strip.show();

      delay(100);
    }
  }

  strip.clear();
  strip.show();
}