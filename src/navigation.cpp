#include <navigation.h>
#include <navPrefs.h>
#include <GPS_NMEA2K.h>
#include <debug.h>

#define NUM_SOG_READS	10	
navigation*		ourNavigator = NULL;



navigation::navigation(netObj* inNMEA2K) {
	
	markMS = 0;													// Zero means no mark.
	ourNMEA2K = inNMEA2K;									// Our net object we will use.
	ourGPS = new GPSReader;									// We own the GPS reader, set it up.
	ourGPS->begin();											// Give it a kick to start it.
	ourGPS->setSpew(false);									// Shut up spew!
	GPSSpeedSmooth = new runningAvg(NUM_SOG_READS);	// To see if were sitting we'll need to average this.
	avgGPSSpeed = 0;											// We'll start at zero..
	Serial1.begin(9600);										// Fire up the GPS's serial port for it.
	while(Serial1.available()) Serial1.read();		// Flush out the GPS Serial data before letting it read nonsense.
	barometer		= NULL;									// You know the rule about pointers starting off with NULL..
	knotMeter 		= NULL;									//
	depthSounder	= NULL;									//
	haveNMEA2K = setupHandlers();							// Where else will we get speed, depth and barometer?
	anchorMode = false;										// We start NOT anchored.
	ourChart = NULL;
}


navigation::~navigation(void) {

	if (barometer) delete(barometer);
	if (knotMeter) delete(knotMeter);
	if (depthSounder) delete(depthSounder);
	if (GPSSpeedSmooth) delete(GPSSpeedSmooth);
	if (ourChart) delete(ourChart);
}


double navigation::trueToMag(double bearingVal) {
	
	bearingVal = bearingVal - magCorrect;		// We'll subtract the correction.
	if (bearingVal>=360) {							// If it's bigger n 360 now..
		bearingVal = bearingVal - 360;			// Calculate the real magnetic bearing.
	} else if (bearingVal<0) {						// If it's less n zero now..
		bearingVal = bearingVal + 360;			// Calculate the real magnetic bearing.
	}														//
	return bearingVal;								// Here you go.
}																				

				
double navigation::magToTrue(double bearingVal) {
	
	bearingVal = bearingVal + magCorrect;		// We'll add the correction.
	if (bearingVal>=360) {							// If it's bigger n 360 now..
		bearingVal = bearingVal - 360;			// Calculate the real true bearing.
	} else if (bearingVal<0) {						// If it's less n zero now..
		bearingVal = bearingVal + 360;			// Calculate the real true bearing.
	}														//
	return bearingVal;								// Here you go.
}	

				
bool navigation::setupHandlers(void) {

	if (addGPSHandlers(ourNMEA2K)) {
		barometer = new barometerObj(ourNMEA2K);
		if (barometer) {
			ourNMEA2K->addMsgHandler(barometer);
			knotMeter = new waterSpeedObj(ourNMEA2K);
			if (knotMeter) {
				ourNMEA2K->addMsgHandler(knotMeter);
				depthSounder = new waterDepthObj(ourNMEA2K);
				if (depthSounder) {
					ourNMEA2K->addMsgHandler(depthSounder);
					return true;
				}
			}
		}
	}
	return false;
}


// DateTime is weird in that you can't just fill it after it's been created. So I create
// one here and pass it back. Either with the GPS date, OR year 2000. So the end user
// needs to check the year to see if what she got was a valid date.
DateTime navigation::getDateTime(bool local) {

	DateTime noStamp;
	
	if (haveFix()) {
		DateTime	timeStamp(ourGPS->year,ourGPS->month,ourGPS->day,ourGPS->hours,ourGPS->min,ourGPS->sec);
		if (local) {
			TimeSpan	deltaTime(0,timeOffset,0,0);
			timeStamp = timeStamp + deltaTime;
		}
		return timeStamp;
	}
	return noStamp;
}


bool navigation::haveFix(void) {

	if (ourGPS) {
		return ourGPS->valid;
	}
	return false;
}


globalPos navigation::getFix(void) {

	globalPos	aFix;
	
	if (haveFix()) {
		aFix.copyPos(&(ourGPS->latLon));
	}
	return aFix;
}


// This returns the speed through the water. From the speed/depth sounder.
float navigation::getBoatSpeed(void) {

	if (haveNMEA2K) {
		return knotMeter->knots;
	}
	return NAN;
}


// This returns the speed over ground. From the GPS.
float navigation::getSOG(void) {

	if (haveFix()) {
		avgGPSSpeed = GPSSpeedSmooth->addData(ourGPS->groudSpeedKnots);
		return ourGPS->groudSpeedKnots;
	}
	avgGPSSpeed = GPSSpeedSmooth->addData(0);
	return NAN;
}

	
float navigation::getDepth(bool fathoms) {

if (haveNMEA2K) {
		if (fathoms) {
			return depthSounder->feet/6.0;
		}
		return depthSounder->feet;
	}
	return NAN;
}


float navigation::getCOG(bool magnetic) {

	if (haveFix()) {
		if (magnetic) {
			return trueToMag(ourGPS->trueCourse);
		}
		return ourGPS->trueCourse;
	}
	return NAN;
}


// Are we actually moving? Can we sense any movement? If either the speed/depth sounder or
// the GPS says were moving faster than the passed in limit? We'll say yes. Otherwise it's
// no.
bool navigation::moving(float minSpeed) {

	float	SensorSpeed;
	float	GPSSpeed;
	
	SensorSpeed = 0;													// Default to no sensor speed.
	GPSSpeed = getSOG();												// This refreshes the average value.
	if (haveNMEA2K) {													// We got network?
		SensorSpeed = getBoatSpeed();								// Grab the boat speed if possible.
	}																		//
	if (avgGPSSpeed>minSpeed || SensorSpeed>minSpeed) {	// If the average GPS or the boat speed are greater..
		return true;													// We'll call that moving.
	}																		//
	return false;														// Else we're just bobbing around.
}


bool navigation::getSpew(void) { return ourGPS->getSpew(); }


void navigation::setSpew(bool onOff) { ourGPS->setSpew(onOff); }


void navigation::setMark(globalPos* inPos) {

	markMS = 0;							// Just in case..
	if (inPos) {						// They gave us a non NULL address?
		destMark.copyPos(inPos);	// Copy the current mark.
		markMS = millis();			// Toss in our current millis value as local ID.
		if (!markMS) {					// What's the odds it was actually a zero? million to one.
			markMS = millis();		// No sweat, if it was we just read it again. Done.
		}									//
	}										//
}


// Want a copy of where we're headed? Give us a position and we'll fill it out for you.
bool navigation::getMark(globalPos* aPos) {

	if (aPos && haveMark()) {
		aPos->copyPos(&destMark);
		return true;
	}
	return false;	
}


void navigation::clearMark(void) { markMS = 0; }


bool navigation::haveMark(void) {

	if (markMS) {
		return destMark.valid();
	}
	return false;
}

	
unsigned long navigation::getMarkMS(void) { return markMS; }


float navigation::getDistance(void) {

	globalPos	aFix;
	
	if (haveFix()&&haveMark()) {
		aFix = getFix();
		return aFix.distanceTo(&destMark);
	}
	return NAN;
}


float navigation::getBearing(bool magnetic) {

	globalPos	aFix;
	double		bearing;
	
	if (haveFix()&&haveMark()) {
		aFix = getFix();
		bearing = aFix.trueBearingTo(&destMark);
		if (magnetic) {
			return trueToMag(bearing);
		}
		return bearing;
	}
	return NAN;
}


// Drop the hook, we're stopping here! Go into anchor mode.		
void navigation::setAnchorWatch(globalPos* inMark,double radiusFt) {

	point chartCenter;
	
	if (inMark && radiusFt>0) {
		anchorLoc.copyPos(inMark);
		anchorRadius	= radiusFt;
		chartCenter.x = 160;
		chartCenter.y = 180;
		if (ourChart) delete(ourChart);
		ourChart = new chart(&chartCenter,150,inMark,feetToKn(radiusFt));		// Set up the chart thing..
		anchorMode		= true;
	}
}


// Weigh anchor, we're leaving now. Go into sailing mode.
void navigation::clearAnchorWatch(void) { anchorMode = false; }


globalPos navigation::getAnchorPos(void) { return anchorLoc; }


// Are we in anchor mode?
bool navigation::anchored(void) { return anchorMode; }


// Returns the status of our current anchor situation.
anchorStat navigation::getAnchorStatus(void) {
		
	if (anchored()) {
		if (haveFix()) {
			if (distFromAnchor()>anchorRadius) {
				return dragging;
			} else {
				return noAlarms;
			}
		} else {
			return noGPSFix;
		}
	}
	return invalid;
}
	
	
// How far is the swing, in feet.		
double navigation::getRadiusFt(void) { return anchorRadius; }


// Calc. the distance to the anchor in feet.	returns -1 on error.	
double navigation::distFromAnchor(void) {

	globalPos	currentPos;
	
	if (anchored() && haveFix()) {
		currentPos = getFix();
		return knToFeet(anchorLoc.distanceTo(&currentPos));
	}
	return -1;
}
		
		
// Calc. the course of our position FROM the anchor. True bearing. -1 on error.	
double navigation::courseFromAnchor(void) {
	
	globalPos	currentPos;
	
	if (anchored() && haveFix()) {
		currentPos = getFix();
		return anchorLoc.trueBearingTo(&currentPos);
	}
	return -1;
}




