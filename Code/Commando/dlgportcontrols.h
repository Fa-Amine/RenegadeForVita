/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** The port's pages in the Controls menu: "Pad buttons" (an action for each
** button) and "Aiming" (aim assist, look speed, gyro, touch look). They
** edit the settings in ww_controls.h. Written for this port.
** Licensed under the GPL v3, like the rest of the source.
*/
#ifndef DLGPORTCONTROLS_H
#define DLGPORTCONTROLS_H

#include "childdialog.h"

class PortPadButtonsTabClass : public ChildDialogClass
{
public:
	PortPadButtonsTabClass (void);
	void On_Init_Dialog (void);
	bool On_Apply (void);
	void On_Reload (void);
private:
	void Load (void);
};

class PortAimingTabClass : public ChildDialogClass
{
public:
	PortAimingTabClass (void);
	void On_Init_Dialog (void);
	bool On_Apply (void);
	void On_Reload (void);
private:
	void Load (void);
};

#endif
