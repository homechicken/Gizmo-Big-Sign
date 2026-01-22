#include <FastLED.h>

#define BASE_SECONDS_FOR_ANIMATION 3
#define MAX_SHOW_MODES 12
#define SECONDS_BEFORE_CHANGING_MODES 15

#define G_PIN 9
#define G_NUMLEDS 59
#define I_PIN 10
#define I_NUMLEDS 22
#define Z_PIN 17
#define Z_NUMLEDS 56
#define M_PIN 18
#define M_NUMLEDS 66
#define O_PIN 21
#define O_NUMLEDS 64

#define O_OUTSIDE 48
#define O_INSIDE 16

// set to 0 for no debugging mode
#define DEBUG 1

// colors to use
unsigned int gNumColors = 12;
CRGB gColorList[12] = {CRGB::Blue, CRGB::Gold, CRGB::Green, CRGB::FairyLight, CRGB::Magenta, CRGB::Orange, CRGB::DarkGreen, CRGB::Purple, CRGB::Red, CRGB::Teal, CRGB::White, CRGB::Yellow};

// main system timer
unsigned long gCurrentTime = 0;

// class to help make working with each letter easier
class GizmoLetter {
public:
  typedef enum {
    Off = 0,
    Solid,
    SolidChanging,
    Chase,
    FillingColor,
    Blink,
    Rings, // only works on 'O'
    Gears, // only works on 'O'
    OChase, // only works on 'O'
    Lightning // only works on 'Z'
  } ShowMode;

  GizmoLetter(const unsigned int pin, const unsigned int numleds);
  ~GizmoLetter();

  CRGB * getLedArray() { return &mLeds[0]; }

  void SetAll(const CRGB &);
  void SetAllOn();
  void SetAllOff();

  void reorderLEDs(int *newOrder);

  void doWork();

  unsigned int getCurrentMode() {return mShowModeList[mCurrentShowMode];}
  void setCurrentMode(unsigned int modeindex);
  unsigned int getCurrentModeIndex() { return mCurrentShowMode; }
  void allowShowMode(unsigned int mode);

  unsigned long getTiming() { return mTiming; }
  void setTiming(const unsigned long t) { mTiming = t; }
  void setTimingInSeconds(const unsigned int t) { mTiming = t * 1000; }
  void setModeTimer(const unsigned long t) { mModeTimer = t; }
  void setModeTimerInSeconds(const unsigned int t) { mModeTimer = t * 1000;}

  unsigned int getCurrentColor() { return mCurrentColor; }
  void setColor(unsigned int);
  void advanceColor();
  
  void resetDefaults();

  void debugLEDorder();

  void initOffMode();
  void initSolidChangingMode();
  void initChaseMode();
  void initRingMode();
  void initGearMode();
  void initOChaseMode();
  void initLightningMode();

  void SolidChangingMode();
  void ChaseMode();
  void FillingColorMode();
  void BlinkMode();
  
  void RingMode();
  void setInnerRing(const CRGB &);
  void setOuterRing(const CRGB &);

  void GearMode();
  void setGear(unsigned int, const CRGB &);
  void OChaseMode();

  void LightningMode();

private:
  unsigned int getNumColors();

  unsigned int mNumShowModesAllowed;
  unsigned int mCurrentShowMode;
  unsigned int mShowModeList[MAX_SHOW_MODES];

  unsigned int mCurrentColor;
  CRGB mColor;

  const unsigned int mDataPin;
  const unsigned int mNumLeds;
  CRGB *mLeds;
  int *mLEDorder;
  unsigned long mTiming;
  unsigned long mModeTimer;
  unsigned long mLastOpTime;
  unsigned long mLastModeChange;

  unsigned int mCurrentPosition;
  unsigned int mCurrentPosition2;

};

GizmoLetter::GizmoLetter(const unsigned int pin, const unsigned int numleds) : mDataPin(pin), mNumLeds(numleds) {
  mShowModeList[0] = Off; // always allow the 'Off' show
  mNumShowModesAllowed = 1;

  mLeds = new CRGB[numleds];

  mLEDorder = new int[numleds];
  for(int i=0; i<numleds; ++i) {
    mLEDorder[i] = i;
  }
  
  mTiming = (BASE_SECONDS_FOR_ANIMATION * 1000) / mNumLeds;
  mLastOpTime = millis();
  mLastModeChange = millis();
  setModeTimerInSeconds(SECONDS_BEFORE_CHANGING_MODES);

  mCurrentPosition = 0;
  mCurrentPosition2 = 0;

  mCurrentColor = 0;
  setColor(mCurrentColor);
  initOffMode();
}

GizmoLetter::~GizmoLetter() {
  delete[] mLeds;
  delete[] mLEDorder;
}

void GizmoLetter::resetDefaults() {
#ifdef DEBUG
  Serial.print("Resetting letter defaults\n");
#endif

  mTiming = (BASE_SECONDS_FOR_ANIMATION * 1000) / mNumLeds;
  setModeTimerInSeconds(SECONDS_BEFORE_CHANGING_MODES);
  mCurrentPosition = 0;
  mCurrentPosition2 = 0;

  mCurrentColor = 0;
  setColor(mCurrentColor);
}

void GizmoLetter::debugLEDorder() {
#ifdef DEBUG
  Serial.print("Current LED order is: ");

  for(int i=0; i<mNumLeds; ++i) {
    Serial.print(mLEDorder[i]);
    if(i<mNumLeds -1) {
      Serial.print(", ");
    }
  }
  
  Serial.print("\n");
#endif
}

void GizmoLetter::reorderLEDs(int ar[]) {
  if(sizeof(ar) / sizeof(ar[0]) != mNumLeds) {
#ifdef DEBUG
    Serial.print("New array has the wrong number of elements!");
#endif
  return;
  }

  for(int i=0; i<mNumLeds; ++i) {
    mLEDorder[i] = ar[i];
  }
}

void GizmoLetter::setCurrentMode(unsigned int modeindex) {
  if(modeindex >= mNumShowModesAllowed) {
    // trying to use an index that's out of bounds!
#ifdef DEBUG
    Serial.print("No such mode index");
#endif
    return;
  }

  resetDefaults();

  mCurrentShowMode = modeindex;
  mLastModeChange = gCurrentTime;
  
  switch(mShowModeList[mCurrentShowMode]) {
    case Off:
      initOffMode();
      break;
    case Solid:
      SetAllOn();
      break;
    case SolidChanging:
      initSolidChangingMode();
      break;
    case Chase:
    case FillingColor:
      initChaseMode();
      break;
    case Blink:
      setTiming(300);
      BlinkMode();
      break;
    case Rings:
      initRingMode();
      break;
    case Gears:
      initGearMode();
      break;
    case OChase:
      initOChaseMode();
      break;
    case Lightning:
      initLightningMode();
      break;
    default:
      // do nothing
      ;
  }

  FastLED.show();
}

void GizmoLetter::setColor(unsigned int c) {
  if(c >= gNumColors) {
#ifdef DEBUG
  Serial.print("Color out of range, resetting index\n");
#endif
    c = 0;
  }

  mCurrentColor = c;
  mColor = gColorList[mCurrentColor];
}

void GizmoLetter::advanceColor() {
  unsigned int c = getCurrentColor() + 1;
  if(c >= gNumColors) {
    c = 0;
  }
  setColor(c);
#ifdef DEBUG
  Serial.print("Setting color to index ");
  Serial.print(c);
  Serial.print("\n");
#endif
}

void GizmoLetter::SetAll(const CRGB &color) {
  CRGB *led = getLedArray();

  for(int i=0; i<mNumLeds; ++i) {
    led[i] = color;
  }
}

void GizmoLetter::SetAllOn() {
  SetAll(gColorList[getCurrentColor()]);
}

void GizmoLetter::SetAllOff() {
  SetAll(CRGB::Black);
}

void GizmoLetter::allowShowMode(unsigned int mode) {
  if(mNumShowModesAllowed >= MAX_SHOW_MODES) {
#ifdef DEBUG
    Serial.print("Maximum number of show modes cannot be exceeded\n");
#endif
    return;
  }
  mShowModeList[mNumShowModesAllowed] = mode;
  ++mNumShowModesAllowed;
}

void GizmoLetter::initOffMode() {
  SetAllOff();
}

void GizmoLetter::doWork() {
  if(gCurrentTime > (mLastModeChange + mModeTimer)) {
#ifdef DEBUG
    Serial.print("Time to change mode!\n");
#endif
    SetAllOff();

    mLastModeChange = gCurrentTime;

    unsigned int nextMode = getCurrentModeIndex() + 1;

    if(nextMode >= mNumShowModesAllowed) {
      //we're at the end of the mode list
      setCurrentMode(1); // skip 'off' mode
    } else {
      setCurrentMode(nextMode);
    }
  }

  if(gCurrentTime > (mLastOpTime + mTiming)) {
#ifdef DEBUG
    Serial.print("Time to do work\n");
#endif    
    switch(mShowModeList[mCurrentShowMode]) {
      case Off:
      case Solid:
        // nothing needs doing
        break;
      case SolidChanging:
        SolidChangingMode();
        break;
      case Chase:
        ChaseMode();
        break;
      case FillingColor:
        FillingColorMode();
        break;
      case Blink:
        BlinkMode();
        break;
      case Rings:
        RingMode();
        break;
      case Gears:
        GearMode();
        break;
      case OChase:
        OChaseMode();
        break;
      case Lightning:
        LightningMode();
        break;
      default:
        // also do nothing
        ;
    }

    // update our last time
    mLastOpTime = gCurrentTime;
  }
}

void GizmoLetter::initSolidChangingMode() {
  long r = random(0, 12);
  setColor((unsigned int) r);
  setTimingInSeconds(5);
  SetAllOn();
}

void GizmoLetter::SolidChangingMode() {
  advanceColor();
}

void GizmoLetter::initChaseMode() {
  mLeds[0] = gColorList[getCurrentColor()];
}

void GizmoLetter::ChaseMode() {
  // turn off the previous light, advance the position, then turn the next one on
  mLeds[mCurrentPosition] = CRGB::Black;

  if(++mCurrentPosition >= mNumLeds) {
    mCurrentPosition = 0;
    advanceColor();
  }

  mLeds[mCurrentPosition] = gColorList[getCurrentColor()];
}

void GizmoLetter::FillingColorMode() {
  if(++mCurrentPosition >= mNumLeds) {
    mCurrentPosition = 0;
    advanceColor();
  }

  mLeds[mCurrentPosition] = gColorList[getCurrentColor()];
}

void GizmoLetter::BlinkMode() {
  if(mCurrentPosition == 0) {
    SetAllOff();
    advanceColor();
    mCurrentPosition = 1;
    setTiming(150);
  } else {
    SetAllOn();
    mCurrentPosition = 0;
    setTiming(300);
  }
}

void GizmoLetter::initRingMode() {
  setTiming(300);
  // use positions for inner/outer ring on/off state
  mCurrentPosition = 1;
  mCurrentPosition2 = 0;
  setInnerRing(gColorList[getCurrentColor()]);
}

void GizmoLetter::setInnerRing(const CRGB &color) {
  for(int i=O_OUTSIDE; i<O_NUMLEDS; ++i) {
    mLeds[i] = color;
  }
}

void GizmoLetter::setOuterRing(const CRGB &color) {
  for(int i=0; i<O_OUTSIDE; ++i) {
    mLeds[i] = color;
  }
}

void GizmoLetter::RingMode() {
  if(mCurrentPosition == 0) {
    if(mCurrentPosition2 == 0) {
      mCurrentPosition = 1;
      setInnerRing(gColorList[getCurrentColor()]);
    } else {
      mCurrentPosition2 = 0;
      setOuterRing(CRGB::Black);
    }
  } else {
    if(mCurrentPosition2 == 0) {
      mCurrentPosition2 = 1;
      setOuterRing(gColorList[getCurrentColor()]);
    } else {
      mCurrentPosition = 0;
      setInnerRing(CRGB::Black);
    }
  }
}

void GizmoLetter::initGearMode() {
  setTiming(300);
  setInnerRing(gColorList[getCurrentColor()]);
  setGear(0, gColorList[getCurrentColor()]);
  mCurrentPosition = 0;
}

void GizmoLetter::setGear(unsigned int gearNumber, const CRGB & color) {
  if(gearNumber > 7) {
#ifdef DEBUG
    Serial.print("There are only 6 gears, numbered 0-5\n");
#endif
    return;
  }

  int gStart = gearNumber * 6;

  for(int i=gStart; i<gStart + 6; ++i) {
    mLeds[i] = color;
  }
}

void GizmoLetter::GearMode() {
  if(++mCurrentPosition > 7) {
    mCurrentPosition = 0;
    advanceColor();
    setInnerRing(gColorList[getCurrentColor()]);
  }
  setGear(mCurrentPosition, gColorList[getCurrentColor()]);
}

void GizmoLetter::initOChaseMode() {
  setInnerRing(gColorList[getCurrentColor()]);
  setTiming(50);
  mLeds[0] = gColorList[getCurrentColor()];
  mCurrentPosition = 1;
}

void GizmoLetter::OChaseMode() {
  if(mCurrentPosition >= O_OUTSIDE) {
    mCurrentPosition = 0;
    setOuterRing(CRGB::Black);
    advanceColor();
  }

  mLeds[mCurrentPosition] = gColorList[getCurrentColor()];

  if(mCurrentPosition > 0) {
    mLeds[mCurrentPosition - 1] = CRGB::Black;
  }
}

void GizmoLetter::initLightningMode() {
  setTiming(600);
  setColor(1);

  mLeds[0] = gColorList[getCurrentColor()];
  mLeds[1] = gColorList[getCurrentColor()];

  mCurrentPosition = 2;
  mCurrentPosition2 = 0; // use this as a flag to see if we are flashing
}

void GizmoLetter::LightningMode() {
  if(!mCurrentPosition2) {
    if(mCurrentPosition >= Z_NUMLEDS) {
      mCurrentPosition2 = 1; // start flashing
      setTiming(100);
    } else {
      setTiming(getTiming() - 20); // slowly speed update
      mLeds[mCurrentPosition] = gColorList[getCurrentColor()];
      mLeds[mCurrentPosition+1] = gColorList[getCurrentColor()];
      mCurrentPosition = mCurrentPosition + 2;
    }
  } else {
    // we have lit all LEDs and should start flashing now
    if(!mCurrentPosition) {
      SetAllOn();
      mCurrentPosition = 1; // flip the flash bit
    } else {
      SetAllOff();
      mCurrentPosition = 0;
    }
  }
}

// MAIN PROGRAM DATA STARTS HERE

GizmoLetter Gletter(G_PIN, G_NUMLEDS);
GizmoLetter Iletter(I_PIN, I_NUMLEDS);
GizmoLetter Zletter(Z_PIN, Z_NUMLEDS);
GizmoLetter Mletter(M_PIN, M_NUMLEDS);
GizmoLetter Oletter(O_PIN, O_NUMLEDS);

void setup() {
#ifdef DEBUG
  Serial.begin(9600);
#endif

  int i_array[I_NUMLEDS] = {11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
  Iletter.reorderLEDs(i_array);

  int z_array[Z_NUMLEDS] = {0, 55, 1, 54, 2, 53, 3, 52, 4, 51, 5, 50, 48, 49, 6, 47, 7, 46, 8, 45, 9, 44, 10, 43, 11, 42, 12, 41, 13, 40, 14, 39, 15, 16, 17, 38, 18, 37, 19, 36, 35, 34, 33, 32, 20, 31, 21, 30, 22, 29, 23, 28, 24, 27, 25, 26};
  Zletter.reorderLEDs(z_array);

  gCurrentTime = millis();
  
  FastLED.addLeds<WS2811, G_PIN>(Gletter.getLedArray(), G_NUMLEDS);
  FastLED.addLeds<WS2811, I_PIN>(Iletter.getLedArray(), I_NUMLEDS);
  FastLED.addLeds<WS2811, Z_PIN>(Zletter.getLedArray(), Z_NUMLEDS);
  FastLED.addLeds<WS2811, M_PIN>(Mletter.getLedArray(), M_NUMLEDS);
  FastLED.addLeds<WS2811, O_PIN>(Oletter.getLedArray(), O_NUMLEDS);

  Gletter.allowShowMode(GizmoLetter::Solid);
  Gletter.allowShowMode(GizmoLetter::SolidChanging);
  Gletter.allowShowMode(GizmoLetter::Chase);
  Gletter.allowShowMode(GizmoLetter::FillingColor);
  Gletter.allowShowMode(GizmoLetter::Blink);
  Gletter.setCurrentMode(1);
  
  Iletter.allowShowMode(GizmoLetter::Solid);
  Iletter.allowShowMode(GizmoLetter::SolidChanging);
  Iletter.allowShowMode(GizmoLetter::Chase);
  Iletter.allowShowMode(GizmoLetter::FillingColor);
  Iletter.allowShowMode(GizmoLetter::Blink);
  Iletter.setCurrentMode(1);

  Zletter.allowShowMode(GizmoLetter::Solid);
  Zletter.allowShowMode(GizmoLetter::SolidChanging);
  Zletter.allowShowMode(GizmoLetter::Chase);
  Zletter.allowShowMode(GizmoLetter::FillingColor);
  Zletter.allowShowMode(GizmoLetter::Blink);
  Zletter.allowShowMode(GizmoLetter::Lightning);
  Zletter.setCurrentMode(1);

  Mletter.allowShowMode(GizmoLetter::Solid);
  Mletter.allowShowMode(GizmoLetter::SolidChanging);
  Mletter.allowShowMode(GizmoLetter::Chase);
  Mletter.allowShowMode(GizmoLetter::FillingColor);
  Mletter.allowShowMode(GizmoLetter::Blink);
  Mletter.setCurrentMode(1);

  Oletter.allowShowMode(GizmoLetter::Solid);
  Oletter.allowShowMode(GizmoLetter::SolidChanging);
  Oletter.allowShowMode(GizmoLetter::Chase);
  Oletter.allowShowMode(GizmoLetter::FillingColor);
  Oletter.allowShowMode(GizmoLetter::Blink);
  Oletter.allowShowMode(GizmoLetter::Gears);
 // Oletter.allowShowMode(GizmoLetter::OChase);
  Oletter.setCurrentMode(1);
}

void loop() {
  gCurrentTime = millis();

  Gletter.doWork();
  Iletter.doWork();
  Zletter.doWork();
  Mletter.doWork();
  Oletter.doWork();

  FastLED.show();
}
