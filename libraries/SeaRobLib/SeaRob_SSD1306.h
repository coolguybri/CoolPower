#ifndef __searob_ssd1306_h__
#define __searob_ssd1306_h__

#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include "SeaRobObject.h"


// Constants
#define OLED_SCREEN_WIDTH 128 // OLED display width, in pixels
#define OLED_SCREEN_HEIGHT 64 // OLED display height, in pixels
    
/*
	Callback prototype for draw event.
*/
class SeaRob_SSD1306;
typedef void (*onDrawAction) (SeaRob_SSD1306& display, long updateTime);


/* 
*/
class SeaRob_SSD1306 : public SeaRobObject {
  public:
        				SeaRob_SSD1306(const char *timestamp, int i2cAddress, onDrawAction drawHandler = NULL);
        virtual bool 	Init(unsigned long startTime);
     	virtual void 	ProcessLoop(unsigned long updateTime);
          
        // Common drawing routines.
        void			clear();
        void 			drawTitle(const char * title, int x, int y);	
    	void 			drawCircleAnimation(unsigned long lastUpdateTime, int maxRight, 
    						int maxLeft, int topY, bool nonInverse);
    
     Adafruit_SSD1306 &	getDisplayRef() { return _display; }
    
  private:
	const char *			_timestamp;
	const int				_addr;
	const onDrawAction   	_drawHandler;
	
	unsigned long           _lastDrawTime;
	Adafruit_SSD1306 		_display;
};


#endif // __searob_ssd1306_h__
