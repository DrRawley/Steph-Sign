#include <Arduino.h>
#include <FastLED.h>
#include <ezButton.h>
#include <EEPROM.h>
#include <math.h>

// Digital Pins
#define DATA_PIN 2
#define SELECT_BUTTON_PIN 10

// Analog Pins
#define POT_PIN 0
#define MIC_PIN 1

// Mic Sensitivities
#define EEPROM_MIC_BASE_LEVEL_LOCATION 1
float micBaseLevel = 3.0;
float micScalingFactor = 10.0;
int micOffset = 0;

#define NUM_LEDS 16
#define MAX_BRIGHTNESS 0xA0
CRGB leds[NUM_LEDS];

// Setup buttons
ezButton button1(SELECT_BUTTON_PIN);

byte selection = 0;

// Define LEDs per Group
const int groupIcon[6] = {0, 1, 2, 13, 14, 15};
const int groupTaco[10] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
const int sizeIcon = 6;
const int sizeTaco = 10;

// Define LEDs per row
const int numRows = 2;
const int rows[numRows][8] = {
    {8, 9, 10, 11, 12, 13, 14, 15}, // 8
    {0, 1, 2, 3, 4, 5, 6, 7},       // 8
};
const int rowSizes[numRows] = {8, 8};

// Define Leds per column
const int numColumns = 8;
const int columns[numColumns][2] = {
    {0, 15},
    {1, 14},
    {2, 13},
    {3, 12},
    {4, 11},
    {5, 10},
    {6, 9},
    {7, 8},
};
const int colSizes[numColumns] = {2, 2, 2, 2, 2, 2, 2, 2};

// Define LEDs per Diagonal
const int numDiags = 9;
const int diags[numDiags][2] = {
    {15},    // 0
    {0, 14}, // 1
    {1, 13}, // 2
    {2, 12}, // 3
    {3, 11}, // 4
    {4, 10}, // 5
    {5, 9},  // 6
    {6, 8},  // 7
    {7},     // 8
};
const int diagsSizes[numDiags] = {1, 2, 2, 2, 2, 2, 2, 2, 1};

// Define LEDs for opposite diagonal
const int diagsBackwards[numDiags][2] = {
    {0},     // 0
    {1, 15}, // 1
    {2, 14}, // 2
    {3, 13}, // 3
    {4, 12}, // 4
    {5, 11}, // 5
    {6, 10}, // 6
    {7, 9},  // 7
    {8},     // 8
};
const int diagsBackwardsSizes[numDiags] = {1, 2, 2, 2, 2, 2, 2, 2, 1};

// Declare function definitions
const int numberSelections = 11;
void solid(int hue);
void colorLettersStatic(int hue);
void randomLights(void);
void chase(int hue);
void verticalChase(int hue);
void verticalRainbow(void);
void horizontalChase(int hue);
void diagChase(int hue, int diagsDirection);

// Function definitions for audio input
int getMicValue(void);
void serialCheckAndSet(void);
float setMicBaseLevel(float);
float setMicScalingFactor(float);
int setMicOffset(int);
float getSerialFloat(void);
void basicVUMeter(int);
void intensityVUMeter(int);

void setup()
{
  Serial.begin(9600);
  randomSeed(analogRead(2));
  FastLED.addLeds<NEOPIXEL, DATA_PIN>(leds, NUM_LEDS);
  button1.setDebounceTime(100);
  selection = EEPROM.read(0);
  if (!(selection < numberSelections))
  {
    selection = 0;
  }
  float readValue = 0;
  EEPROM.get(EEPROM_MIC_BASE_LEVEL_LOCATION, readValue);
  setMicBaseLevel(readValue);
  Serial.print("Loaded mic base level: ");
  Serial.print(micBaseLevel);
  EEPROM.get(EEPROM_MIC_BASE_LEVEL_LOCATION + sizeof(float), readValue);
  setMicScalingFactor(readValue);
  Serial.print("  Loaded mic scaling factor: ");
  Serial.println(micScalingFactor);
  int readIntValue = 0;
  EEPROM.get(EEPROM_MIC_BASE_LEVEL_LOCATION + sizeof(float) * 2, readIntValue);
  setMicOffset(readIntValue);
  Serial.print("  Loaded mic offset: ");
  Serial.println(micOffset);
  Serial.println("Enter 'b' to set Mic Base Level, 'f' to set Mic Scaling Factor, or 'o' to set Mic Offset.");
}

void loop()
{
  static int potValue = 0;
  button1.loop();

  serialCheckAndSet();

  if (button1.isPressed())
  {
    selection++;
    if (!(selection < numberSelections))
    {
      selection = 0;
    }
    EEPROM.update(0, selection);
  }
  potValue = (int)map(analogRead(POT_PIN), 0, 1024, 0, 0xff);

  switch (selection)
  {
  case 0:
    // colorLettersStatic(potValue);
    colorLettersStatic(0); // Make zero so that it stays on green-blue-green
    break;
  case 1:
    solid(potValue);
    break;
  case 2:
    randomLights();
    break;
  case 3:
    chase(potValue);
    break;
  case 4:
    verticalChase(potValue);
    break;
  case 5:
    verticalRainbow();
    break;
  case 6:
    horizontalChase(potValue);
    break;
  case 7:
    diagChase(potValue, 0);
    break;
  case 8:
    diagChase(potValue, 1); // 1 for backwards diagonals
    break;
  case 9:
    basicVUMeter(potValue);
    break;
  case 10:
    intensityVUMeter(potValue);
    break;
  default:
    break;
  }
}

void randomLights(void)
{
  static bool firstTime = true;
  static unsigned long timer = millis();
  static int lastRandom = -1;
  if ((millis() - timer > 2000) || firstTime)
  {
    firstTime = false;
    for (int dot = 0; dot < NUM_LEDS; dot++)
    {
      int hue = 0;
      int randNumber = 0;
      bool isNew = false;
      while (!isNew)
      {
        randNumber = (int)random(3);
        if (randNumber != lastRandom)
        {
          isNew = true;
          lastRandom = randNumber;
        }
      }
      switch (randNumber)
      {
      case 0:
        hue = 0;
        break;
      case 1:
        hue = 42;
        break;
      case 2:
        hue = 85;
        break;
      default:
        break;
      }

      leds[dot] = CHSV(hue, 0xff, MAX_BRIGHTNESS);
      FastLED.show();
    }
    timer = millis();
    lastRandom = -1;
  }
}

void solid(int hue)
{
  for (int dot = 0; dot < NUM_LEDS; dot++)
  {
    leds[dot].setHSV(hue, 0xff, MAX_BRIGHTNESS);
  }
  FastLED.show();
}

void chase(int hue)
{
  static int offset = 0;
  static int iLimit = NUM_LEDS / 5 + 1;
  static unsigned long timer = millis();
  const int dither[] = {0x80, 0x60, 0x40, 0x20, 0x10};

  if (millis() - timer > 200)
  {
    for (int i = 0; i < iLimit; i++)
    {
      for (int j = 0; j < 5; j++)
      {
        int index = i * 5 + j;
        if (index < NUM_LEDS) // Make sure not writing outside of length of leds[]
        {
          leds[i * 5 + j].setHSV(hue, 0xff, dither[(5 - j + offset) % 5]); // this index was annoying
        }
      }
    }
    FastLED.show();
    offset++;
    timer = millis();
  }
}

void verticalChase(int hue)
{
  static int offset = 0;
  static unsigned long timer = millis();
  const int dither[] = {0x80, 0x60, 0x40, 0x20, 0x10};

  if (millis() - timer > 100)
  {
    for (int i = 0; i < numColumns; i++)
    {
      for (int j = 0; j < colSizes[i]; j++)
      {
        leds[columns[i][j]].setHSV(hue, 0xff, dither[(5 - i % 5 + offset) % 5]);
      }
    }
    FastLED.show();
    offset++;
    timer = millis();
  }
}

void verticalRainbow(void)
{
  static int offset = 0;
  static unsigned long timer = millis();

  if (millis() - timer > 100)
  {
    for (int i = 0; i < numColumns; i++)
    {
      for (int j = 0; j < colSizes[i]; j++)
      {
        leds[columns[i][j]].setHSV((i + offset + 5) % 255, 0xff, MAX_BRIGHTNESS);
      }
    }
    FastLED.show();
    offset++;
    timer = millis();
  }
}

void horizontalChase(int hue)
{
  static int offset = 0;
  static unsigned long timer = millis();
  const int dither[] = {0x80, 0x60, 0x40, 0x20, 0x10};
  // int ditherInx = 0;

  if (millis() - timer > 100)
  {
    for (int i = 0; i < numRows; i++)
    {
      for (int j = 0; j < rowSizes[i]; j++)
      {
        leds[rows[i][j]].setHSV(hue, 0xff, dither[(5 - i % 5 + offset) % 5]);
      }
    }
    FastLED.show();
    offset++;
    timer = millis();
  }
}

void colorLettersStatic(int hue)
{
  static int offset = 0;
  static unsigned long timer = millis();
  static unsigned long timerLong = millis();
  static bool firstTime = true;
  static int brightness = MAX_BRIGHTNESS;

  if (millis() - timer > 200)
  {
    if (millis() - timerLong > 5000 || firstTime)
    {
      for (int i = 0; i < sizeIcon; i++)
      {
        leds[groupIcon[i]].setHSV((42 + hue) % 0xff, 0xff, brightness);
      }
      for (int i = 0; i < sizeTaco; i++)
      {
        leds[groupTaco[i]].setHSV((213 + hue) % 0xff, 0xff, brightness);
      }
      firstTime = false;
    }

    FastLED.show();
    offset++;
  }
}

void diagChase(int hue, int diagsDirection)
{
  static int offset = 0;
  static unsigned long timer = millis();
  const int dither[] = {0x80, 0x60, 0x40, 0x20, 0x10};
  int size = 0;

  if (millis() - timer > 100)
  {
    for (int i = 0; i < numDiags; i++)
    {
      if (diagsDirection == 0)
      {
        size = diagsSizes[i];
      }
      else
      {
        size = diagsBackwardsSizes[i];
      }
      for (int j = 0; j < size; j++)
      {
        if (diagsDirection == 0)
        {
          leds[diags[i][j]].setHSV(hue, 0xff, dither[(5 - i % 5 + offset) % 5]);
        }
        else
        {
          leds[diagsBackwards[i][j]].setHSV(hue, 0xff, dither[(5 - i % 5 + offset) % 5]);
        }
      }
    }
    FastLED.show();
    offset++;
    timer = millis();
  }
}

int getMicValue(void)
{
  int val = 0;
  const int sampleSize = 32;

  int max = 0;
  int min = 1024;
  for (int i = 0; i < sampleSize; i++)
  {
    val = analogRead(MIC_PIN);
    max = max(max, val);
    min = min(min, val);
  }
  int delta = max - min - micOffset;
  if (delta > 0)
  {
    return delta;
  } else {
    return 0;
  }
}

float setMicBaseLevel(float newMicBaseLevel)
{
  if (newMicBaseLevel > 0)
  {
    micBaseLevel = newMicBaseLevel;
  }

  return micBaseLevel;
}

float setMicScalingFactor(float newMicScalingFactor)
{
  if (newMicScalingFactor > 0)
  {
    micScalingFactor = newMicScalingFactor;
  }

  return micScalingFactor;
}

int setMicOffset(int newMicOffset)
{
  if (newMicOffset >= 0 && newMicOffset < 1024)
  {
    micOffset = newMicOffset;
  }

  return micScalingFactor;
}

float getSerialFloat(void)
{
  byte index = 0;
  char endMarker = '\n';
  char rc;
  bool receivedEndMarker = false;
  const byte numChars = 6;
  char receivedChars[numChars];
  while (receivedEndMarker == false)
  {
    while (!Serial.available())
      ;

    rc = Serial.read();
    if (rc != endMarker)
    {
      if (isDigit(rc) || rc == '.')
      {
        receivedChars[index] = rc;
        index++;
        Serial.print(rc);
      }

      if (index >= numChars)
      {
        index = numChars - 1;
      }
    }
    else
    {
      receivedChars[index] = '\0';
      index = 0;
      receivedEndMarker = true;
      Serial.println("");
    }
  }

  return atof(receivedChars);
}

void serialCheckAndSet()
{
  if (Serial.available())
  {
    char option = Serial.read();
    Serial.println(option);

    if (option == '\n')
    {
      Serial.print("Current mic base level: ");
      Serial.print(micBaseLevel);
      Serial.print("  Current mic scaling factor: ");
      Serial.println(micScalingFactor);
      Serial.print("  Current mic offset: ");
      Serial.println(micOffset);
      Serial.println("Enter 'b' to set Mic Base Level, 'f' to set Mic Scaling Factor, or 'o' to set Mic Offset.");
    }
    if (option == 'b' || option == 'B')
    {
      Serial.print("Current mic base level: ");
      Serial.println(micBaseLevel);
      Serial.print("Enter new mic base level: ");

      float result = getSerialFloat();
      result = setMicBaseLevel(result);
      EEPROM.put(EEPROM_MIC_BASE_LEVEL_LOCATION, micBaseLevel);

      Serial.print("New Mic Base Level: ");
      Serial.println(result);
    }
    if (option == 'f' || option == 'F')
    {
      Serial.print("Current mic scaling factor: ");
      Serial.println(micScalingFactor);
      Serial.print("Enter new mic scaling factor: ");

      float result = getSerialFloat();
      result = setMicScalingFactor(result);
      EEPROM.put(EEPROM_MIC_BASE_LEVEL_LOCATION + sizeof(float), micScalingFactor);

      Serial.print("New Mic Scaling Factor: ");
      Serial.println(result);
    }
    if (option == 'o' || option == 'O')
    {
      Serial.print("Current mic offset: ");
      Serial.println(micOffset);
      Serial.print("Enter new mic offset factor: ");

      int result = (int)getSerialFloat();
      result = setMicOffset(result);
      EEPROM.put(EEPROM_MIC_BASE_LEVEL_LOCATION + sizeof(float) * 2, micOffset);

      Serial.print("New Mic Offset: ");
      Serial.println(result);
    }
  }
}

void basicVUMeter(int hue)
{
  int numIntensities = numColumns * 2; // 2 intensities per column
  int value = getMicValue();
  // Serial.println(value);

  int intensity = (int)(micScalingFactor * log10((float)value / micBaseLevel));

  if (intensity > numIntensities - 1)
  {
    intensity = numIntensities - 1;
  }
  else if (intensity < 0)
  {
    intensity = 0;
  }

  const byte brightnessGradient[2] = {MAX_BRIGHTNESS / 2, MAX_BRIGHTNESS};
  const byte colorGradient[8] = {96, 96, 96, 96, 96, 64, 0, 0}; // grn, ..., yel, red, red
  // Loop to set row color and brightness based off of intensity; only necessary to loop up to the intensity
  for (int i = 0; i < intensity; i++)
  {
    int columnNumberIndex = (int)(i / 2); // Calc current column based on index --> 2 intensities per column
    int brightness = brightnessGradient[i % 2];

    for (int j = 0; j < colSizes[columnNumberIndex]; j++) // Fill leds for current column
    {
      leds[columns[columnNumberIndex][j]].setHSV(colorGradient[columnNumberIndex], 0xff, brightness);
    }
  }

  FastLED.show();

  for (int dot = 0; dot < NUM_LEDS; dot++)
  {
    leds[dot].setHSV(hue, 0xff, 0x10);
  }
}

void intensityVUMeter(int hue)
{
  int numIntensities = 20;
  int value = getMicValue();

  int intensity = (int)(micScalingFactor * log10((float)value / micBaseLevel));

  if (intensity > numIntensities) // Don't need a "- 1" here because it's not being indexed
  {
    intensity = numIntensities;
  }
  else if (intensity < 0)
  {
    intensity = 0;
  }

  // int intensity = (int)map(value, 0, 1024, 0, numIntensities - 1);

  int brightness = 0;
  brightness = (MAX_BRIGHTNESS - 0x10) * intensity / numIntensities + 0x10;
  // int hue = 0;
  // hue = (85 - 160) * intensity / numIntensities + 160;

  for (int i = 0; i < NUM_LEDS; i++)
  {
    leds[i].setHSV(hue % 0xff, 0xff, brightness);
  }

  FastLED.show();
}