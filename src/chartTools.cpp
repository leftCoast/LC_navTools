#include <chartTools.h>
#include <debug.h>

double degPrNmLat(double distNm) { return distNm / 60.0; }

double nmPrDegLat(double degrees) { return degrees * 60.0; }	

// k value is the multiplier for longitude spanning of a east west distance. ON the
// equator it's 1, At the poles it's grows to undefined. This is the Mercator map thing.
double k(double degreesLat) {

	double radLat;
	
	radLat = deg2rad(degreesLat);
	return abs(1/cos(radLat));
}


double chartToMathDeg(double degrees) {

	degrees = degrees + 90;		// We start at north being 0 math sees it as 90 deg.
	degrees = degrees * -1;		// Charts go clockwise, math goes counter clockwise.
	return deg2rad(degrees);	// And lastly, math wants it in radians.
}


double mathToChartDeg(double radians) {

	double degrees;
	
	degrees = rad2deg(radians);	// Charts use degrees. Lets do that first.
	degrees = degrees * -1;			// And charts do the clockwise.
	degrees = degrees - 90;			// Starting at North being 0 degrees.
	return degrees;					// There ya' go.
}


	
// ***************************************************************************************
// chart - The mapping between a navigational chart and a rect on the screen.
// ***************************************************************************************


// Seeing that this is meant for relatively small chars we're going to set the K value to
// the width of the middle longitude for now.
chart::chart(point* centerPix,int radiusPix,globalPos* centerLoc,double radiusNm) {

	rect		dispChart;
	navRect	realChart;
	double	centerLat;
	double	centerLon;
	double	topLat;
	double	botLat;
	double	rightLon;
	double	leftLon;
	
	dispChart.width = radiusPix * 2;
	dispChart.height = radiusPix * 2;
	dispChart.centerRect(centerPix);
	
	centerLat	= centerLoc->getLatAsDbl();
	centerLon	= centerLoc->getLonAsDbl();
	topLat		= centerLat + degPrNmLat(radiusNm);
	botLat		= centerLat - degPrNmLat(radiusNm);
	rightLon		= centerLon + degPrNmLat(radiusNm) * k(centerLat);
	leftLon		= centerLon - degPrNmLat(radiusNm) * k(centerLat);
	
	realChart.topLeft.setPos(topLat,leftLon);
	realChart.botRight.setPos(botLat,rightLon);
	
	setScale(&dispChart,&realChart);
}


chart::chart(rect* inPix,navRect* inRect) { setScale(inPix,inRect); }
	
	
chart::~chart(void) {  }

	
void chart::setScale(rect* inPix,navRect* inRect) {

	if (inPix && inRect) {
		xPt2Pos.setValues(inPix->x,inPix->x+inPix->width,inRect->topLeft.getLonAsDbl(),inRect->botRight.getLonAsDbl());
		yPt2Pos.setValues(inPix->y,inPix->y+inPix->height,inRect->topLeft.getLatAsDbl(),inRect->botRight.getLatAsDbl());
		xPos2Pt.setValues(inRect->topLeft.getLonAsDbl(),inRect->botRight.getLonAsDbl(),inPix->x,inPix->x+inPix->width);
		yPos2Pt.setValues(inRect->topLeft.getLatAsDbl(),inRect->botRight.getLatAsDbl(),inPix->y,inPix->y+inPix->height);
	}
}


point chart::getPixel(globalPos* latLon) {

	point	result;
	
	result.x = 0;
	result.y = 0;
	if (latLon) {
		result.x = round(xPos2Pt.map(latLon->getLonAsDbl()));
		result.y = round(yPos2Pt.map(latLon->getLatAsDbl()));
	}
	return result;
}


globalPos chart::getLatLon(point* chartPt) {
				
	double		lat;
	double		lon;
	globalPos	latLon;
		
	if (chartPt) {
		lat = yPt2Pos.map(chartPt->y);
		lon = xPt2Pos.map(chartPt->x);
		latLon.setPos(lat,lon);
	}
	return latLon;
}


double chart::getAngle(point* from, point* to) { return angle(*from,*to); }


double chart::getDistance(point* from, point* to) {

	globalPos locA;
	globalPos locB;
	
	locA = getLatLon(from);
	locB = getLatLon(to);
	return locA.distanceTo(&locB);
}

//setPtPolar(double inMag,double inRad);
point chart::getPixel(globalPos* from, double angleDeg,double Nm) {

	double		deltaLat;
	double		deltaLon;
	double		angleRad;
	globalPos	newPos;
	twoDPt		converter;
	double		newLat;
	double		newLon;
	
	if (from) {												// Sanity..
		angleRad		= chartToMathDeg(angleDeg);	// Switch to math.
		converter.setPtPolar(Nm,angleRad);			// Load up the converter.
		deltaLat		= converter.getY();				// Grab the deltas.
		deltaLon		= converter.getX();				//	These should be  Nm distances.			
		newLat = from->getLatAsDbl() + deltaLat;	// Add these to the original values.
		newLon = from->getLonAsDbl() + deltaLon;	//
		newPos.setPos(newLat,newLon);					// Gives us our new location.
	}															//
	return getPixel(&newPos);							// In any case, we return the new pixel position.
}








	
	

		
		
		
		
		
				