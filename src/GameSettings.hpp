/******************************************************************************/
// Utility routines.
/******************************************************************************/
/** @file GameSettings.hpp
 *     Header file for GameSettings.cpp.
 * @par Purpose:
 *     A frame which allows changing game settings file.
 * @par Comment:
 *     None.
 * @author   KeeperFX Team
 * @date     10 Jun 2011 - 12 Jun 2011
 * @par  Copying and copyrights:
 *     This program is free software; you can redistribute it and/or modify
 *     it under the terms of the GNU General Public License as published by
 *     the Free Software Foundation; either version 2 of the License, or
 *     (at your option) any later version.
 */
/******************************************************************************/
#ifndef GAMESETTINGS_HPP_
#define GAMESETTINGS_HPP_
#include <wx/wx.h>
#include <wx/fileconf.h>

#include <string>
#include <vector>

class GameSettings : public wxDialog
{
    enum {
        eventID_DisplayModeChange = wxID_HIGHEST+20,
        eventID_ResAdd,
        eventID_ResUp,
        eventID_ResDown,
        eventID_ResRemove,
        eventID_Save,
        eventID_Cancel,
    };

    wxBoxSizer * topsizer;
    wxRadioBox * langRadio;
    wxRadioBox * scrshotRadio;
    wxRadioBox * displayModeRadio;
    wxRadioBox * atmosFrequencyRadio;
    wxRadioBox * atmosVolumeRadio;
    wxTextCtrl * mouseSensitvTxtCtrl;
    wxCheckBox * censorChkBx;
    wxCheckBox * resmovChkBx;
    wxCheckBox * atmosChkBx;
    // Resolutions list, and the panel which is disabled when the list is not used
    wxPanel * resPanel;
    wxListBox * resListBox;
    wxComboBox * resCombo;
    // String parameters
    wxString installPath;
    wxString installType;
    wxString keybLayout;

    wxFileConfig * conf;
public:
    GameSettings(wxFrame *parent);
    virtual ~GameSettings();

    // event handlers
    void OnClose(wxCloseEvent& event);
    void OnShow(wxShowEvent& event);
    void OnDisplayModeChange(wxCommandEvent& event);
    void OnResolutionAdd(wxCommandEvent& event);
    void OnResolutionMove(wxCommandEvent& event);
    void OnResolutionRemove(wxCommandEvent& event);
    void OnSave(wxCommandEvent& event);
    void OnCancel(wxCommandEvent& event);

    void UpdateResolutionsEnabled();

    void readConfiguration();
    void readDisplaySettings();
    void writeConfiguration();
    int verifyConfiguration();
private:
    // any class wishing to process wxWidgets events must use this macro
    DECLARE_EVENT_TABLE()
};


/******************************************************************************/
#endif /* GAMESETTINGS_HPP_ */
