/*
 * Arduino interface for the use of WS2812 strip LEDs
 * Uses Adalight protocol and is compatible with Boblight, Prismatik etc...
 * "Magic Word" for synchronisation is 'Ada' followed by LED High, Low and Checksum
 * @author: Wifsimster <wifsimster@gmail.com> 
 * @library: FastLED v3.001
 * @date: 11/22/2015
 */

#define ESP8266

#ifdef ESP8266
// #define FASTLED_ESP8266_D1_PIN_ORDER
#endif

#include <FastLED.h>
#include "FastLED_RGBW.h"


#define RGBW


#ifdef ESP8266
// #define FASTLED_ESP8266_D1_PIN_ORDER
#ifndef D6
#define D6 12
#define D7 13
#endif
#define DATA_PIN_1 D6
#define DATA_PIN_2 D7
#define ANALOG_PIN A0
#define serialRate 1000000
#else
#define DATA_PIN_1 6
#define DATA_PIN_2 7
#define ANALOG_PIN A7
// Baudrate, higher rate allows faster refresh rate and more LEDs (defined in /etc/boblight.conf)
#define serialRate 250000
#endif
// #define NUM_LEDS 145
#ifdef RGBW
#define NUM_LEDS_OUTPUT_1 0
#define NUM_LEDS_OUTPUT_2 (37+20+20+14+14)
#else
#define NUM_LEDS_OUTPUT_1 90
#define NUM_LEDS_OUTPUT_2 0
#endif

#define EXTRA_LEDS 4
// CFastLED FastLED;
// CFastLED FastLED;
// CFastLED 
#undef LEDS

// Adalight sends a "Magic Word" (defined in /etc/boblight.conf) before sending the pixel data
uint8_t prefix[] = {'A', 'd', 'a'}, hi, lo, chk, i;

// Initialise LED-array
#ifdef RGBW
CRGBW leds[NUM_LEDS_OUTPUT_1 + NUM_LEDS_OUTPUT_2];
CRGB *ledsRGB = (CRGB *) &leds[NUM_LEDS_OUTPUT_1];
#else
CRGB leds[NUM_LEDS_OUTPUT_1+NUM_LEDS_OUTPUT_2];
#endif

#ifdef EXTRA_LEDS
CRGB extraLeds[EXTRA_LEDS];
#endif
// #define UPDATE_BRIGHTNESS_MANUALLY


void fillColors(uint8_t r,uint8_t g,uint8_t b)
{
  for (uint8_t i = 0; i < (NUM_LEDS_OUTPUT_1+NUM_LEDS_OUTPUT_2); i++) {
    leds[i].w = 0;
    leds[i].r = r;
    leds[i].g = g;
    leds[i].b = b;
  }
  #ifdef EXTRA_LEDS
  for (uint8_t i = 0; i < (EXTRA_LEDS); i++) 
  {
    extraLeds[i].r = r;
    extraLeds[i].g = g;
    extraLeds[i].b = b;
  }
  #endif
}

void setup() {
#ifdef RGBW
  FastLED.addLeds<SK6812, DATA_PIN_2>(ledsRGB,getRGBWsize(NUM_LEDS_OUTPUT_2));
#else
  // Use NEOPIXEL to keep true colors
  FastLED.addLeds<NEOPIXEL, DATA_PIN_1>(leds, NUM_LEDS_OUTPUT_1);
  // FastLED.addLeds<NEOPIXEL, DATA_PIN_2>(leds, NUM_LEDS_OUTPUT_1, NUM_LEDS_OUTPUT_2);
#endif


#if EXTRA_LEDS // using the WRGB in main strip and extra RGB in secondary lighting
FastLED.addLeds<NEOPIXEL, DATA_PIN_1>(extraLeds, EXTRA_LEDS);
#endif 

  // Initial RGB flash  
  #ifdef RGBW
  fillColors(255,0,0);
  FastLED.show();
  delay(500);

  fillColors(0,255,0);
  FastLED.show();
  delay(500);

  fillColors(0,0,255);
  FastLED.show();
  delay(500);

  fillColors(0,0,0);
  FastLED.show();
  #else
  FastLED.showColor(CRGB(255, 0, 0));
  delay(500);

  FastLED.showColor(CRGB(0, 255, 0));
  delay(500);

  FastLED.showColor(CRGB(0, 0, 255));
  delay(500);

  FastLED.showColor(CRGB(0, 0, 0));
  #endif
  
  Serial.begin(serialRate);
  // Send "Magic Word" string to host
  Serial.print("Ada\n");

  pinMode(ANALOG_PIN,INPUT);

  #ifdef ESP8266
  pinMode(BUILTIN_LED,OUTPUT);
  digitalWrite(BUILTIN_LED,LOW);
  #endif
}

#ifdef UPDATE_BRIGHTNESS_MANUALLY
unsigned long prevUpdate = 0;
#define UPDATE_DELAY 100

void UpdateBrightness(bool force = false)
{
    #define N_SAMPLES 10
    static bool firstSample = true;
    static unsigned char samples[N_SAMPLES];
    static char sampleIndex = 0;
    static unsigned char prevMean = 0;

    unsigned long now = millis();
    if (force || prevUpdate == 0 || (now - prevUpdate)>=UPDATE_DELAY)
    {
        prevUpdate = now;
        int value = analogRead(ANALOG_PIN);

        #ifdef UPDATE_BRIGHTNESS_MANUALLY
        // convert from 900-100 scale to 20%-100% scale to 50-255 scale
        value = constrain(value,100,900);
        float ratio = (value - 100) * ((20.0 - 100.0) / (900.0-100.0)) + 100.0;
        ratio = constrain(ratio,20.0,100.0);
        ratio /=100.0;
        unsigned int scale = 255*ratio;
        scale = constrain(scale,50,255);

        // fill sample vector if it's the first sample        
        if (firstSample)
        {
            firstSample = false;
            for (int i = 0;i<N_SAMPLES;i++)
                samples[i] = scale;
        }

        // set current scale in sample vector
        // sampleIndex is a rotating index for samles vector
        // (a fast/lazy way to implement a queue)
        samples[sampleIndex] = scale;
        sampleIndex = (sampleIndex+1)%N_SAMPLES;

        // calculate mean of samples
        unsigned int sum = 0;
        for (int i = 0 ;i<N_SAMPLES;i++)
            sum+=samples[i];
        
        char mean = sum/N_SAMPLES;

        Serial.print((unsigned int)mean);
        Serial.println();
        // if mean changes by 5 update brigtness
        if (abs(prevMean-mean)>5)
        {
            prevMean = mean;
            FastLED.setBrightness(mean);
        }

        // display
        FastLED.show();
        #else
        Serial.println(value);
        #endif
    }
}
#endif

void CopyColors(CRGB *dst, CRGBW *src)
{
  dst->r = (src->r * 2) > 255 ? 255 : (src->r * 2);
  dst->g = (src->g * 2) > 255 ? 255 : (src->g * 2);
  dst->b = (src->b * 2) > 255 ? 255 : (src->b * 2);
}

void loop() { 
  // Wait for first byte of Magic Word
  for(i = 0; i < sizeof prefix; ++i) {
    waitLoop: 
    do{
        #ifdef UPDATE_BRIGHTNESS_MANUALLY
        UpdateBrightness();
        #endif
        } while (!Serial.available());
    // Check next byte in Magic Word
    if(prefix[i] == Serial.read()) continue;
    // otherwise, start over
    i = 0;
    goto waitLoop;
  }
  
  // Hi, Lo, Checksum  
  while (!Serial.available()) ;;
  hi=Serial.read();
  while (!Serial.available()) ;;
  lo=Serial.read();
  while (!Serial.available()) ;;
  chk=Serial.read();
  
  // If checksum does not match go back to wait
  if (chk != (hi ^ lo ^ 0x55)) {
    i=0;
    goto waitLoop;
  }
  memset(leds, 0, (NUM_LEDS_OUTPUT_1+NUM_LEDS_OUTPUT_2) * sizeof(struct CRGB));
  // Read the transmission data and set LED values

  for (uint8_t i = 0; i < (NUM_LEDS_OUTPUT_1+NUM_LEDS_OUTPUT_2); i++) {
    byte r, g, b;    
    while(!Serial.available());
    r = Serial.read();
    while(!Serial.available());
    g = Serial.read();
    while(!Serial.available());
    b = Serial.read();
    #ifdef RGBW
    // leds[i].w = MIN(MIN(r,g),b);
    // leds[i].r = r - leds[i].w;
    // leds[i].g = g - leds[i].w;
    // leds[i].b = b - leds[i].w;

    if (r == g &&  r == b && r > 50) // trying to diagnose why white led's are blinking (maybe because of low values)
    {
      leds[i].w = r;
      r = g = b = 0;
    }
    else
    {
      leds[i].w = 0;
    }
    leds[i].r = r;
    leds[i].g = g;
    leds[i].b = b;
    #else
    leds[i].r = r;
    leds[i].g = g;
    leds[i].b = b;
    #endif
  }
  CopyColors(&extraLeds[0], &leds[7]);
  CopyColors(&extraLeds[1], &leds[0]);
  CopyColors(&extraLeds[2], &leds[104]);
  CopyColors(&extraLeds[3], &leds[97]);
  #ifdef UPDATE_BRIGHTNESS_MANUALLY
  UpdateBrightness(true);
  #else
  // Shows new values  
  FastLED.show();
  #endif
}

