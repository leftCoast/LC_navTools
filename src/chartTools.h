#ifndef chartTools_h
#define chartTools_h

#include <mapper.h>
#include <twoDMath.h>
#include <globalPos.h>
#include <baseGraphics.h>


// ***************************************************************************************
// navRect - Basically the limits of a navigational chart.
// ***************************************************************************************


struct navRect {
	globalPos	topLeft;
	globalPos	botRight;
};


	
// ***************************************************************************************
// chart - The mapping between a navigational chart and a rect on the screen.
// ***************************************************************************************


class chart {

	public:
				chart(point* centerPix,int radiusPix,globalPos* centerLoc,double radiusNm);
				
				chart(rect* inPix,navRect* inRect);
	virtual	~chart(void);
	
				void			setScale(rect* inPix,navRect* inRect);
				point			getPixel(globalPos* latLon);
				point			getPixel(globalPos* from, double angle,double Nm);
				double		getAngle(point* from, point* to);
				double		getDistance(point* from, point* to);
				globalPos	getLatLon(point* chartPt);
				
				mapper	xPos2Pt;
				mapper	yPos2Pt;
				mapper	xPt2Pos;
				mapper	yPt2Pos;
};

#endif