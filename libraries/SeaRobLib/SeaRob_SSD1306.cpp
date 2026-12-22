#include <Arduino.h>
#include <Wire.h>
#include "SeaRob_SSD1306.h"
#include "SeaRobLogger.h"


/*
	Constants
*/
#define OLED_RESET 					-1
#define OLED_DRAW_INTERVAL          40    // 25 frames per second maximum; slower if system clock runs slower

const int circleRadius = 4;
const int moveDuration = 3000;


/*
*/ 
SeaRob_SSD1306::SeaRob_SSD1306(const char *timestamp, int i2cAddress, onDrawAction drawHandler) : 
	SeaRobObject("oled"),
  	_timestamp(timestamp),
  	_addr(i2cAddress),
  	_drawHandler(drawHandler),
  	_lastDrawTime(0),
  	_display(OLED_SCREEN_WIDTH, OLED_SCREEN_HEIGHT, &Wire, OLED_RESET) {
  	bclogger("SeaRob_SSD1306 ctor");
}
  

/*
*/  
bool SeaRob_SSD1306::Init(unsigned long startTime) {
	bclogger("SeaRob_SSD1306 Init");
	
	// This is called at app setup time, and through tinkering have discovered that a slight delay
  	// prevents flakiness.
  	delay(1000);
  
    // SSD1306_SWITCHCAPVCC enables internal charge pump to illuminate display
	if (!_display.begin(SSD1306_SWITCHCAPVCC, _addr)) {
		bclogger("SeaRob_SSD1306 Init 3");
		
      Serial.println(F("SSD1306 allocation failed: need more available memory!"));
      for (;;); // Loop forever if allocation fails
    }
     
   	bclogger("SeaRob_SSD1306 started on i2c %x", _addr);
}
  
  
/*
 */
void SeaRob_SSD1306::ProcessLoop(unsigned long updateTime) {
	// throttle draw attempts to a maximum rate.
	if ((_lastDrawTime + OLED_DRAW_INTERVAL) >= updateTime) {
		return;
	}
	 
	_lastDrawTime = updateTime;
	if (_drawHandler) {
		_drawHandler(*this, updateTime);
	}
}


/*
	Reset the internal pixel-buffer, lets draw the entire screen.
*/
void SeaRob_SSD1306::clear() {
  	_display.clearDisplay();
  	_display.setTextColor(SSD1306_WHITE);
}
  
  
/*
	Fun little animation to prove that we are not locked up; horizontal bouncing ball.
	nonInverse= false puts the animation in reverse (by offsetting of half the duration)
	Scroll position is based on a modulo from system clock, so will be same animation no matter when you start it.
*/
void SeaRob_SSD1306::drawCircleAnimation(unsigned long lastUpdateTime, int maxRight, int maxLeft, int topY, bool nonInverse) {
	int numFrames = maxRight - maxLeft;
	int numFramesDouble = numFrames * 2;
	int timePerFrame = moveDuration / numFramesDouble;
	
	int currentFrame = (lastUpdateTime / timePerFrame);
	if (!nonInverse)
		currentFrame += numFrames;
	currentFrame %= numFramesDouble;
	
	int circleCenterY = topY + circleRadius;
	int circleCenterX = (currentFrame < numFrames) ? (maxRight - currentFrame) : (maxLeft + (currentFrame - numFrames));
	_display.drawCircle(circleCenterX, circleCenterY, circleRadius, WHITE);
}


/*
	Draws the standard title at top of frame.
*/
void SeaRob_SSD1306::drawTitle(const char * title, int x, int y) {
	_display.setTextSize(1);
	_display.setCursor(x, y);
	_display.println(title);
}
