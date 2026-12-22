#include <Arduino.h>
#include "SeaRobLogger.h"
#include "SeaRobObject.h"


/* static class object (global) */
int SeaRobObject::s_nextId = 0;


/*
 */
SeaRobObject::SeaRobObject(const String &name): _objId(++s_nextId), _name(name), _creationTime(millis()) {
  //bclogger("SeaRobObject [%d:%s]: ctor: creation=%lu", _objId, _name.c_str(), _creationTime);
}


/*
 */
SeaRobObject::~SeaRobObject() {
	unsigned long now = millis();
	unsigned long duration = (now - _creationTime);
	bclogger(("SeaRobObject [%d:%s]: dtor: creation=%lu, deletion=%lu, lifetime=%lu"), 
		_objId, _name.c_str(), _creationTime, now, duration);
}
