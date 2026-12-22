#ifndef __searob_ina219_h__
#define __searob_ina219_h__

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_INA219.h>
#include "SeaRobObject.h"


/*
	Main callback routine.
*/
class SeaRob_INA219;
class SeaRob_INA219_Sample;
typedef void (*onSampleAction) (const SeaRob_INA219& sensor, long updateTime, const SeaRob_INA219_Sample& sample);


/*
	Snapshot sample of one moment in time.
*/
class SeaRob_INA219_Sample {
  public:
		SeaRob_INA219_Sample();

  public:
	float shuntvoltage;
	float busvoltage;
	float current_mA;
	float power_mW;
	float loadvoltage;

	unsigned long sampleTime;
};


/* 
*/
class SeaRob_INA219 : public SeaRobObject {

  public:
          			SeaRob_INA219(const String &name, int i2cAddress, int sampleInterval, onSampleAction sampleHandler = NULL);
	virtual bool 	Init(unsigned long startTime);
    virtual void 	ProcessLoop(unsigned long updateTime);

    void  			getSample(SeaRob_INA219_Sample * outbuf, unsigned long lastUpdateTime);	
    
  private:
  	const int				_addr;
  	const onSampleAction   	_sampleHandler;
  	const int				_sampleInterval;
  	
  	unsigned long           _lastSampleTime;
  	SeaRob_INA219_Sample	_sampleBuffer;
	Adafruit_INA219 		_sensor;
};

#endif // __searob_ina219_h__

