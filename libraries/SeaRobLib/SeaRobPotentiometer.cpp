#include <Arduino.h>
#include "SeaRobLogger.h"
#include "SeaRobPotentiometer.h"
	
/*
	This constant was developed through trial and error and is not perfect.  
*/
#define FUDGE_FACTOR 20
	  

/*
 */
SeaRobPotentiometer::SeaRobPotentiometer(const String &name, int inputPin,
  							onPotentiometerAction changeHandler, void *opaque) : 
	SeaRobObject(name),
	_pin(inputPin), 
	_changeHandler(changeHandler),
	_opaque(opaque),
	_lastRead(0), 
	_lastReadTime(0) {
} 


/*
 */
bool SeaRobPotentiometer::Init(unsigned long startTime) {
	pinMode(_pin, INPUT);
	bclogger("Potentiometer [%d:%s] p=%d", _objId, _name.c_str(), _pin);
	return true;
}


/*
 */
void SeaRobPotentiometer::ProcessLoop(unsigned long updateTime) {
	// TODO: potentially add a barrier to reads, with a maximum read rate, if it is ever 
	// proven that this synchronous read is the bottleneck and blocking other async 
	// routines; prliminary research indicates this takes ~100 microseconds per read.
	int rawRead = analogRead(_pin);
	
	// Pin towards the edges.
	if (rawRead >= 1020) 
		rawRead = 1024;
	if (rawRead <= 10) 
		rawRead = 0;
	
	// Only respond to significant changes; filter out jitter.
	if ((abs(rawRead - _lastRead) > FUDGE_FACTOR) ||
		((rawRead == 0) && (_lastRead != 0)) || 
		((rawRead == 1024) && (_lastRead != 1024))) {
		
		// Record the new value.
		bclogger("Potentiometer [%d:%s] read: %d->%d", _objId, _name.c_str(), _lastRead, rawRead);
		_lastRead = rawRead;
		_lastReadTime = updateTime;
		
		// Issue callback to higher level code.
		if (_changeHandler)
			_changeHandler(this, updateTime, getValue());
	}
}

/*
	Returns 0.0 -> 1.0
 */
float SeaRobPotentiometer::getValue() {
	float floatRead = (float) _lastRead;
	float standardized = floatRead / 1024.0f;
	return standardized;
} 
