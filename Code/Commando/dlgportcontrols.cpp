/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** The port's pages in the Controls menu, see dlgportcontrols.h.
** Written for this port. Licensed under the GPL v3, like the rest of the source.
*/
#include "dlgportcontrols.h"
#include "port_resource.h"
#include "comboboxctrl.h"
#include "sliderctrl.h"
#include "widestring.h"
#include "ww_controls.h"

static void Fill_Combo (ComboBoxCtrlClass *combo, const char *const *names, int count, int selected)
{
	if (combo == NULL) return;
	combo->Reset_Content ();
	for (int i = 0; i < count; i++) {
		WideStringClass text;
		text.Convert_From (names[i]);
		combo->Add_String (text);
	}
	combo->Set_Curr_Sel (selected);
}

static int Combo_Value (ChildDialogClass *dlg, int id, int fallback)
{
	ComboBoxCtrlClass *combo = (ComboBoxCtrlClass *)dlg->Get_Dlg_Item (id);
	if (combo == NULL || combo->Get_Curr_Sel () < 0) return fallback;
	return combo->Get_Curr_Sel ();
}

////////////////////////////////////////////////////////////////
//	Pad buttons
////////////////////////////////////////////////////////////////

PortPadButtonsTabClass::PortPadButtonsTabClass (void) :
	ChildDialogClass (IDD_PORT_PAD_BUTTONS)
{
}

void PortPadButtonsTabClass::On_Init_Dialog (void)
{
	ChildDialogClass::On_Init_Dialog ();
	Load ();
}

void PortPadButtonsTabClass::Load (void)
{
	const char *actions[WW_ACTION_COUNT];
	for (int a = 0; a < WW_ACTION_COUNT; a++) actions[a] = ww_controls_action_name (a);
	const WWControlSettings *cfg = ww_controls ();
	for (int slot = 0; slot < WW_SLOT_COUNT; slot++) {
		Fill_Combo ((ComboBoxCtrlClass *)Get_Dlg_Item (IDC_PORT_SLOT_FIRST + slot), actions, WW_ACTION_COUNT, cfg->button[slot]);
	}
}

bool PortPadButtonsTabClass::On_Apply (void)
{
	WWControlSettings *cfg = ww_controls ();
	for (int slot = 0; slot < WW_SLOT_COUNT; slot++) {
		cfg->button[slot] = Combo_Value (this, IDC_PORT_SLOT_FIRST + slot, cfg->button[slot]);
	}
	ww_controls_save ();
	return true;
}

void PortPadButtonsTabClass::On_Reload (void)
{
	Load ();
}

////////////////////////////////////////////////////////////////
//	Aiming
////////////////////////////////////////////////////////////////

PortAimingTabClass::PortAimingTabClass (void) :
	ChildDialogClass (IDD_PORT_AIMING)
{
}

void PortAimingTabClass::On_Init_Dialog (void)
{
	ChildDialogClass::On_Init_Dialog ();
	Load ();
}

void PortAimingTabClass::Load (void)
{
	static const char *const ASSIST[] = { "Off", "Light", "Standard", "Strong" };
	static const char *const GYRO[] = { "Off", "Always on", "Only while aiming (aim, zoom or alt fire held)" };
	static const char *const TOUCH[] = { "Off", "Front touch screen", "Rear touch pad" };
	const WWControlSettings *cfg = ww_controls ();

	Fill_Combo ((ComboBoxCtrlClass *)Get_Dlg_Item (IDC_PORT_AIM_ASSIST), ASSIST, 4, cfg->aim_assist);
	Fill_Combo ((ComboBoxCtrlClass *)Get_Dlg_Item (IDC_PORT_GYRO), GYRO, 3, cfg->gyro);
	Fill_Combo ((ComboBoxCtrlClass *)Get_Dlg_Item (IDC_PORT_TOUCH_LOOK), TOUCH, 3, cfg->touch_look);

	SliderCtrlClass *look = (SliderCtrlClass *)Get_Dlg_Item (IDC_PORT_LOOK_SPEED);
	if (look != NULL) {
		look->Set_Range (1, 10);
		look->Set_Pos (cfg->look_speed, false);
	}
	SliderCtrlClass *gyro = (SliderCtrlClass *)Get_Dlg_Item (IDC_PORT_GYRO_SPEED);
	if (gyro != NULL) {
		gyro->Set_Range (1, 10);
		gyro->Set_Pos (cfg->gyro_speed, false);
	}
	Check_Dlg_Button (IDC_PORT_INVERT_Y, cfg->invert_y);
	Check_Dlg_Button (IDC_PORT_GYRO_INVERT, cfg->gyro_invert_y);
}

bool PortAimingTabClass::On_Apply (void)
{
	WWControlSettings *cfg = ww_controls ();
	cfg->aim_assist = Combo_Value (this, IDC_PORT_AIM_ASSIST, cfg->aim_assist);
	cfg->gyro = Combo_Value (this, IDC_PORT_GYRO, cfg->gyro);
	cfg->touch_look = Combo_Value (this, IDC_PORT_TOUCH_LOOK, cfg->touch_look);
	SliderCtrlClass *look = (SliderCtrlClass *)Get_Dlg_Item (IDC_PORT_LOOK_SPEED);
	if (look != NULL) cfg->look_speed = look->Get_Pos ();
	SliderCtrlClass *gyro = (SliderCtrlClass *)Get_Dlg_Item (IDC_PORT_GYRO_SPEED);
	if (gyro != NULL) cfg->gyro_speed = gyro->Get_Pos ();
	cfg->invert_y = Is_Dlg_Button_Checked (IDC_PORT_INVERT_Y);
	cfg->gyro_invert_y = Is_Dlg_Button_Checked (IDC_PORT_GYRO_INVERT);
	ww_controls_save ();
	return true;
}

void PortAimingTabClass::On_Reload (void)
{
	Load ();
}
