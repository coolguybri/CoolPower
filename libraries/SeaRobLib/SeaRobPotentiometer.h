#ifndef __searob_potentiometer_h__
#define __searob_potentiometer_h__

#include "SeaRobObject.h"

/*
	Callback prototype for events triggered by the detected button press.
*/
class SeaRobPotentiometer;
typedef void (*onPotentiometerAction) (SeaRobPotentiometer *pot, long updateTime, float newValue);


/*
	Represents one potentiometer, where two of its leads are hooked up to the 5v and CG
	lines, and the center lead is hooked up to one of the arduino's analog input pins. 
*/
class SeaRobPotentiometer : public SeaRobObject {
  public:
  				SeaRobPotentiometer(const String &name, int inputPin,
  							onPotentiometerAction changeHandler = NULL, void *opaque = NULL);
  						
  		virtual bool 	Init(unsigned long startTime);
  		virtual void 	ProcessLoop(unsigned long updateTime);
  		
  		const void * 	GetOpaque() { return _opaque; }
  		float 			getValue(); // 0.0 -> 1.0
  		
  private:
		const int             			_pin;
		const onPotentiometerAction   	_changeHandler;
		const void *          			_opaque;
		
		int								_lastRead;
		unsigned long					_lastReadTime;
};


#endif // __searob_potentiometer_h__
