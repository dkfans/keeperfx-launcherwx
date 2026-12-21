/******************************************************************************/
// Utility routines.
/******************************************************************************/
/** @file GameSettings.cpp
 *     A frame which allows changing game settings file.
 * @par Purpose:
 *     Loads config file, allows changing it via GUI and then saves.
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
#include "GameSettings.hpp"

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <vector>
#include <sys/stat.h>
#include <stdexcept>
#include <wx/wx.h>
#include <wx/log.h>
#include <wx/filefn.h>
#include <wx/confbase.h>
#include <wx/fileconf.h>
#include <wx/tokenzr.h>
#include <wx/valnum.h>
#include <wx/display.h>

#define MIN_RESOLUTION_WIDTH 320
#define MIN_RESOLUTION_HEIGHT 200

wxString supported_boolean_code[] = {
    _T("OFF"),
    _T("ON"),
};

wxString supported_scrshotfmt_code[] = {
    _T("BMP"),
    _T("PNG"),
};

wxString display_mode_code[] = {
    _T("WINDOWED"),
    _T("BORDERLESS"),
    _T("FULLSCREEN"),
    _T("SPAN_ALL"),
};

wxString display_mode_text[] = {
    _T("Windowed"),
    _T("Borderless"),
    _T("Full screen"),
    _T("Span all monitors"),
};

// Indexes in display_mode_code
enum {
    displayMode_Windowed = 0,
    displayMode_Borderless,
    displayMode_Fullscreen,
    displayMode_SpanAll,
};

wxString supported_scrshotfmt_text[] = {
    _T("Windows bitmap (BMP)"),
    _T("Portable Network Graphics (PNG)"),
};

wxString lowmedhigh_code[] = {
    _T("LOW"),
    _T("MEDIUM"),
    _T("HIGH"),
};
wxString lowmedhigh_text[] = {
    _T("Low"),
    _T("Medium"),
    _T("High"),
};
wxString supported_languages_code[] = {
    _T("ENG"),
    _T("FRE"),
    _T("GER"),
    _T("ITA"),
    _T("SPA"),
    _T("SWE"),
    _T("POL"),
    _T("DUT"),
    //_T("HUN"),
    _T("KOR"),
    //_T("DAN"),
    //_T("NOR"),
    _T("CZE"),
    //_T("ARA"),
    _T("RUS"),
    _T("JPN"),
    _T("CHI"),
    _T("CHT"),
    //_T("POR"),
    //_T("HIN"),
    //_T("BEN"),
    //_T("JAV"),
    _T("LAT"),
};

wxString supported_languages_text[] = {
    _T("English"),
    _T("Français"),
    _T("Deutsch"),
    _T("Italiano"),
    _T("Español"),
    _T("Svenska"),
    _T("Polski"),
    _T("Nederlands"),
    //_T("Hungarian"),
    _T("한국어"),
    //_T("Dansk"),
    //_T("Norsk"),
    _T("Česky"),
    //_T("Arabic"),
    _T("Русский"),
    _T("日本語"),
    _T("中文（简体）"),
    _T("中文（繁體）"),
    //_T("Portuguese"),
    //_T("Hindi"),
    //_T("Bengali"),
    //_T("Javanese"),
    _T("sermo Latinus"),
};

wxString tooltips_eng[] = {
    _T(""),
    _T("Sizes for the Windowed and Full screen modes. The first one is the startup size; press Alt+R during the game to step through the list, and the game remembers your choice. DESKTOP is the size of your desktop."),//1
    _T("Select a size, or type your own as WIDTHxHEIGHT. The minimum is 320x200."),//2
    _T("Add this size to the end of the list."),//3
    _T("Move the selected size up or down in the list."),//4
    _T("Remove the selected size from the list."),//5
    _T("Here you can select your language translation. This will affect the in-game messages, but also speeches during the game. Note that some campaigns may not support your language; in this case default one will be used."),
    _T("Enabling censorship will make only evil creatures to have blood, and will restrict death effect with exploding flesh. Originally, this was enabled in german language version."),
    _T("Increasing sensitivity will speed up the mouse in the game. This may also make the mouse less accurate, so be careful! Default value is 100; you can increase or decrease it at your will. Set it to 0 to disable the setting and use windows mouse speed instead."),
    _T("Captured screens can be saved in \"scrshots\" folder by pressing Shift+C during the game or inside menu."),
    _T("Windowed and Full screen use the resolutions below. Borderless is a full screen window which always has the size of your desktop. Span all monitors is one borderless window over every monitor. Menus, movies and levels all use the same window."),//10
    _T("Write changes to \"keeperfx.cfg\" file."),
    _T("Abandon changes and close the window."),
    _T("Resize the movies to fill the full screen. Edit keeperfx.cfg directly for different resize methods."),
    _T("Enabling Atmospheric sounds will have the game play random background sound effects, like drips of water and screams of horror, to set the mood."),
    _T("Change the volume of the Atmospheric sounds effects."),
    _T("Change how often an Atmospheric sound effect is played."),
};

wxString resolutions_init[] = {
    _T("DESKTOP"),
    _T("640x400"),
    _T("640x480"),
    _T("1024x768"),
    _T("1280x720"),
    _T("1280x800"),
    _T("1280x1024"),
    _T("1366x768"),
    _T("1440x900"),
    _T("1536x864"),
    _T("1600x900"),
    _T("1600x1200"),
    _T("1680x1050"),
    _T("1920x1080"),
    _T("1920x1200"),
    _T("2560x1440"),
    _T("3440x1440"),
    _T("3840x2160"),
};

int optionIndexInArray(const wxString * arr, size_t arr_len, const wxString &option)
{
    size_t i;
    for (i=0; i < arr_len; i++)
    {
        if (option.CmpNoCase(arr[i]) == 0)
        {
            return i;
        }
    }
    return -1;
}

/** Reads a RESOLUTION word: DESKTOP or WxH. DESKTOP gives 0x0. */
static bool parseResolution(const wxString &word, int &w, int &h)
{
    char tail;
    w = h = 0;
    if (word.CmpNoCase(wxT("DESKTOP")) == 0)
        return true;
    return (sscanf(word.mb_str(), " %d x %d%c", &w, &h, &tail) == 2) && (w > 0) && (h > 0);
}

/** Reads an INGAME_RES word the same way as the game does when it translates an old config. */
static bool parseLegacyVideoMode(const wxString &word, int &mode, int &w, int &h)
{
    int bpp;
    wxString upper = word.Upper();
    if (upper.StartsWith(wxT("ALL"))) {
        mode = displayMode_SpanAll;
        w = h = 0;
    } else if (upper.StartsWith(wxT("DESKTOP"))) {
        mode = displayMode_Borderless;
        w = h = 0;
    } else if (sscanf(word.mb_str(), " %d x %d x %d", &w, &h, &bpp) == 3) {
        mode = displayMode_Fullscreen;
    } else if (sscanf(word.mb_str(), " %d x %d w %d", &w, &h, &bpp) == 3) {
        mode = displayMode_Windowed;
    } else {
        return false;
    }
    return true;
}

static wxString resolutionText(int w, int h)
{
    if ((w == 0) && (h == 0))
        return wxT("DESKTOP");
    return wxString::Format(wxT("%dx%d"), w, h);
}

BEGIN_EVENT_TABLE(GameSettings, wxDialog)
    EVT_CLOSE(GameSettings::OnClose)
    EVT_SHOW(GameSettings::OnShow)
    EVT_RADIOBOX(eventID_DisplayModeChange, GameSettings::OnDisplayModeChange)
    EVT_BUTTON(eventID_ResAdd, GameSettings::OnResolutionAdd)
    EVT_BUTTON(eventID_ResUp, GameSettings::OnResolutionMove)
    EVT_BUTTON(eventID_ResDown, GameSettings::OnResolutionMove)
    EVT_BUTTON(eventID_ResRemove, GameSettings::OnResolutionRemove)
    EVT_BUTTON(eventID_Save, GameSettings::OnSave)
    EVT_BUTTON(eventID_Cancel, GameSettings::OnCancel)
END_EVENT_TABLE()

GameSettings::GameSettings(wxFrame *parent)
    : wxDialog (parent, -1, wxT("Settings editor"), wxDefaultPosition, wxSize(530, 580), (wxRESIZE_BORDER | wxCAPTION | wxBORDER_NONE))

{
    topsizer = new wxBoxSizer( wxVERTICAL );

    displayModeRadio = new wxRadioBox( this, eventID_DisplayModeChange, wxT("Display mode"), wxDefaultPosition, wxDefaultSize,
        WXSIZEOF(display_mode_text), display_mode_text, 4, wxRA_SPECIFY_COLS );
    displayModeRadio->SetToolTip(tooltips_eng[10]);
    topsizer->Add(displayModeRadio, 0, wxEXPAND);

    wxStaticBox *resBox = new wxStaticBox( this, wxID_ANY, wxT("Resolutions") );
    resBox->SetToolTip(tooltips_eng[1]);
    wxStaticBoxSizer *resBoxSizer = new wxStaticBoxSizer( resBox, wxHORIZONTAL );
    resPanel = new wxPanel(this, wxID_ANY);
    wxBoxSizer *resPanelSizer = new wxBoxSizer( wxHORIZONTAL );
    {
        resListBox = new wxListBox(resPanel, wxID_ANY, wxDefaultPosition, wxSize(-1, 96), 0, NULL, wxLB_SINGLE);
        resListBox->SetToolTip(tooltips_eng[1]);
        resPanelSizer->Add(resListBox, 1, wxEXPAND);
        resPanelSizer->AddSpacer(8);

        wxFlexGridSizer *resEditSizer = new wxFlexGridSizer(0, 2, 2, 2);
        resCombo = new wxComboBox(resPanel, wxID_ANY, resolutions_init[0], wxDefaultPosition, wxDefaultSize,
            WXSIZEOF(resolutions_init), resolutions_init, wxCB_DROPDOWN);
        resCombo->SetToolTip(tooltips_eng[2]);
        resEditSizer->Add(resCombo, 0, wxEXPAND);
        wxButton *addBtn = new wxButton(resPanel, eventID_ResAdd, _T("&Add") );
        addBtn->SetToolTip(tooltips_eng[3]);
        resEditSizer->Add(addBtn, 0, wxEXPAND);
        wxButton *upBtn = new wxButton(resPanel, eventID_ResUp, _T("Move &up") );
        upBtn->SetToolTip(tooltips_eng[4]);
        resEditSizer->Add(upBtn, 0, wxEXPAND);
        wxButton *downBtn = new wxButton(resPanel, eventID_ResDown, _T("Move &down") );
        downBtn->SetToolTip(tooltips_eng[4]);
        resEditSizer->Add(downBtn, 0, wxEXPAND);
        wxButton *removeBtn = new wxButton(resPanel, eventID_ResRemove, _T("&Remove") );
        removeBtn->SetToolTip(tooltips_eng[5]);
        resEditSizer->Add(removeBtn, 0, wxEXPAND);
        resPanelSizer->Add(resEditSizer, 0, wxALIGN_TOP);
    }
    resPanel->SetSizer(resPanelSizer);
    resBoxSizer->Add(resPanel, 1, wxEXPAND);
    topsizer->Add(resBoxSizer, 1, wxEXPAND); // for wxStaticBox, we're adding sizer instead of the actual wxStaticBox instance

    langRadio = new wxRadioBox( this, wxID_ANY, wxT("Language"), wxDefaultPosition, wxSize(-1, -1),
        WXSIZEOF(supported_languages_text), supported_languages_text, 5, wxRA_SPECIFY_COLS);
    langRadio->SetToolTip(tooltips_eng[6]);
    topsizer->Add(langRadio, 0, wxEXPAND);

    wxStaticBox *otherSettingsBox = new wxStaticBox( this, wxID_ANY, wxT("Other settings") );
    wxStaticBoxSizer* otherSettingsSizer = new wxStaticBoxSizer( otherSettingsBox, wxVERTICAL );
    {
        {
            censorChkBx = new wxCheckBox(this, wxID_ANY, wxT("Censorship (limit amount of blood and flesh)"));
            censorChkBx->SetToolTip(tooltips_eng[7]);
            censorChkBx->SetValue(false);
            otherSettingsSizer->Add(censorChkBx, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL);
        }
        {
        {
            resmovChkBx = new wxCheckBox(this, wxID_ANY, wxT("Resize Movies (fit to screen)"));
            resmovChkBx->SetToolTip(tooltips_eng[13]);
            resmovChkBx->SetValue(false);
            otherSettingsSizer->Add(resmovChkBx, 0, wxEXPAND | wxALL, 0);
        }
            wxPanel *mouseSensitivityPanel = new wxPanel(this, wxID_ANY);
            wxBoxSizer *mouseSensitivityPanelSizer = new wxBoxSizer( wxHORIZONTAL );
            {
                wxStaticText *statTxt = new wxStaticText(mouseSensitivityPanel, wxID_ANY, wxT("Mouse sensitivity"));
                statTxt->SetToolTip(tooltips_eng[8]);
                mouseSensitivityPanelSizer->Add(statTxt, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL);
                mouseSensitivityPanelSizer->AddSpacer(16);
                wxIntegerValidator<long> mouseSensitivityVal(NULL, wxNUM_VAL_THOUSANDS_SEPARATOR);
                mouseSensitivityVal.SetRange(-10000,10000);
                mouseSensitvTxtCtrl = new wxTextCtrl(mouseSensitivityPanel, wxID_ANY, wxT("100"), wxDefaultPosition, wxSize(64, -1), 0, mouseSensitivityVal);
                mouseSensitvTxtCtrl->SetToolTip(tooltips_eng[8]);
                mouseSensitivityPanelSizer->Add(mouseSensitvTxtCtrl, 0, wxALIGN_LEFT|wxALIGN_CENTER_VERTICAL);
            }
            mouseSensitivityPanel->SetSizer(mouseSensitivityPanelSizer);
            otherSettingsSizer->Add(mouseSensitivityPanel, 1, wxEXPAND);
        }
        otherSettingsSizer->SetMinSize(386, 64);
    }
    topsizer->Add(otherSettingsSizer, 0, wxEXPAND); // for wxStaticBox, we're adding sizer

wxStaticBox *atmosSettingsBox = new wxStaticBox( this, wxID_ANY, wxT("Atmospheric sounds") );
    wxStaticBoxSizer* atmosSettingsSizer = new wxStaticBoxSizer( atmosSettingsBox, wxHORIZONTAL );
    {
        
        {
            atmosChkBx = new wxCheckBox(this, wxID_ANY, wxT("Enable"));
            atmosChkBx->SetToolTip(tooltips_eng[14]);
            atmosChkBx->SetValue(false);
            atmosSettingsSizer->Add(atmosChkBx, 0, wxALIGN_LEFT|wxEXPAND);
        }
        {
            atmosFrequencyRadio = new wxRadioBox( this, wxID_ANY, wxT("Frequency"), wxDefaultPosition, wxDefaultSize,
            WXSIZEOF(lowmedhigh_text), lowmedhigh_text, 3, wxRA_SPECIFY_COLS );
            atmosFrequencyRadio->SetToolTip(tooltips_eng[16]);
            atmosSettingsSizer->Add(atmosFrequencyRadio, 0, wxEXPAND);
            atmosVolumeRadio = new wxRadioBox( this, wxID_ANY, wxT("Volume"), wxDefaultPosition, wxDefaultSize,
            WXSIZEOF(lowmedhigh_text), lowmedhigh_text, 3, wxRA_SPECIFY_COLS );
            atmosVolumeRadio->SetToolTip(tooltips_eng[15]);
            atmosSettingsSizer->Add(atmosVolumeRadio, 0, wxEXPAND);
        }
        atmosSettingsSizer->SetMinSize(386, 64);
    }
    topsizer->Add(atmosSettingsSizer, 0, wxEXPAND); // for wxStaticBox, we're adding sizer instead of the actual wxStaticBox instance

    scrshotRadio = new wxRadioBox( this, wxID_ANY, wxT("Screenshots"), wxDefaultPosition, wxDefaultSize,
        WXSIZEOF(supported_scrshotfmt_text), supported_scrshotfmt_text, 2, wxRA_SPECIFY_COLS );
    scrshotRadio->SetToolTip(tooltips_eng[9]);
    topsizer->Add(scrshotRadio, 0, wxEXPAND);

    wxPanel *dlgBottomPanel = new wxPanel(this, wxID_ANY);
    wxBoxSizer *dlgBottomPanelSizer = new wxBoxSizer( wxHORIZONTAL );
    {
        dlgBottomPanelSizer->AddStretchSpacer(1);
        wxButton *saveBtn = new wxButton(dlgBottomPanel, eventID_Save, _T("&Save") );
        saveBtn->SetToolTip(tooltips_eng[11]);
        dlgBottomPanelSizer->Add(saveBtn, 0, wxEXPAND);
        dlgBottomPanelSizer->AddStretchSpacer(1);
        wxButton *exitBtn = new wxButton(dlgBottomPanel, eventID_Cancel, _T("&Cancel") );
        exitBtn->SetToolTip(tooltips_eng[12]);
        dlgBottomPanelSizer->Add(exitBtn, 0, wxEXPAND);
        dlgBottomPanelSizer->AddStretchSpacer(1);
    }
    dlgBottomPanel->SetSizer(dlgBottomPanelSizer);
    topsizer->Add(dlgBottomPanel, 0, wxEXPAND);

    SetSizer(topsizer);
	if (wxDisplay().GetGeometry().GetHeight() > 600) { // Defined pixels size are for 800x600, so don't adjust them with Fit(), use exactly what is defined above
		Fit(); // Make sure, on Higher DPI settings, that the window is big enough for its contents
	}
    Centre(wxBOTH);

}

GameSettings::~GameSettings()
{
    //SetSizer(NULL);
    delete conf;
    conf = NULL;
}

void GameSettings::UpdateResolutionsEnabled()
{
    int mode = displayModeRadio->GetSelection();
    resPanel->Enable((mode == displayMode_Windowed) || (mode == displayMode_Fullscreen));
}

void GameSettings::OnShow(wxShowEvent& event)
{
    if (event.IsShown()) {
        readConfiguration();
        return;
    }
}

void GameSettings::OnClose(wxCloseEvent& event)
{
    int msgRet;
    msgRet = wxMessageBox(_T("You've made changes to the configuration options. Do you want to store these changes?\n")
            _T("If you answer Yes, the previous configuration file will be replaced with the new settings you've selected."),
            _T("Save KeeperFX configuration"), wxYES_NO | wxCANCEL | wxYES_DEFAULT | wxICON_QUESTION, this);
    switch (msgRet)
    {
      case wxYES:      // Save, then quit dialog
          writeConfiguration();
          wxLogMessage(wxT("Configuration saved."));
        break;
      case wxNO:       // Don't save; just quit dialog
          wxLogMessage(wxT("Changed discarded."));
        break;
      case wxCANCEL:   // Do nothing - so don't quit dialog
      default:
        if (event.CanVeto()) {
            event.Veto();     // Notify the calling code that we didn't agreed to quit
            return;
        }
        break;
    }

    GetParent()->Enable(true);

    event.Skip();
    EndModal(1);
}

void GameSettings::OnDisplayModeChange(wxCommandEvent& WXUNUSED(event))
{
    UpdateResolutionsEnabled();
}

void GameSettings::OnResolutionAdd(wxCommandEvent& WXUNUSED(event))
{
    int w, h;
    wxString value = resCombo->GetValue().Trim(true).Trim(false).Lower();
    bool valid = parseResolution(value, w, h);
    if (valid && (w != 0))
        valid = (w >= MIN_RESOLUTION_WIDTH) && (h >= MIN_RESOLUTION_HEIGHT);
    if (!valid) {
        wxMessageBox(_T("The resolution has to be DESKTOP or WIDTHxHEIGHT, for example 1920x1080. The minimum is 320x200."),
            _T("Resolution not correct"), wxOK | wxICON_WARNING, this);
        return;
    }
    value = resolutionText(w, h);
    int index = resListBox->FindString(value);
    if (index == wxNOT_FOUND)
        index = resListBox->Append(value);
    resListBox->SetSelection(index);
}

void GameSettings::OnResolutionMove(wxCommandEvent& event)
{
    int index = resListBox->GetSelection();
    int target = index + ((event.GetId() == eventID_ResUp) ? -1 : 1);
    if ((index == wxNOT_FOUND) || (target < 0) || (target >= (int)resListBox->GetCount()))
        return;
    wxString value = resListBox->GetString(index);
    resListBox->Delete(index);
    resListBox->Insert(value, target);
    resListBox->SetSelection(target);
}

void GameSettings::OnResolutionRemove(wxCommandEvent& WXUNUSED(event))
{
    int index = resListBox->GetSelection();
    if (index == wxNOT_FOUND)
        return;
    resListBox->Delete(index);
    if (!resListBox->IsEmpty())
        resListBox->SetSelection(wxMin(index, (int)resListBox->GetCount() - 1));
}

void GameSettings::OnSave(wxCommandEvent& WXUNUSED(event))
{
    // Generate OnClose event
    Close();
}

void GameSettings::OnCancel(wxCommandEvent& WXUNUSED(event))
{
    // End without generating OnClose event
    EndModal(0);
}

void GameSettings::readConfiguration()
{
    wxString value;
    int index;
    // Open the Configfile
    conf = new wxFileConfig(wxEmptyString, wxEmptyString, wxT("keeperfx.cfg"),
        wxEmptyString, wxCONFIG_USE_LOCAL_FILE | wxCONFIG_USE_RELATIVE_PATH);

    // There's no point in editing these
    value = conf->Read(wxT("INSTALL_PATH"), wxT("./"));
    installPath = value;
    value = conf->Read(wxT("INSTALL_TYPE"), wxT("MAX"));
    installType = value;
    value = conf->Read(wxT("KEYBOARD"), wxT("101"));
    keybLayout = value;

    value = conf->Read(wxT("LANGUAGE"), supported_languages_code[0]);
    index = optionIndexInArray(supported_languages_code, WXSIZEOF(supported_languages_code), value);
    langRadio->SetSelection((index>=0)?index:0);

    value = conf->Read(wxT("SCREENSHOT"), supported_scrshotfmt_code[0]);
    index = optionIndexInArray(supported_scrshotfmt_code, WXSIZEOF(supported_scrshotfmt_code), value);
    scrshotRadio->SetSelection((index>=0)?index:0);

    readDisplaySettings();

    index = conf->Read(wxT("POINTER_SENSITIVITY"), 100);
    value = wxString::Format(wxT("%d"), (int)index);
    mouseSensitvTxtCtrl->SetValue(value);

    value = conf->Read(wxT("CENSORSHIP"), supported_boolean_code[0]);
    index = optionIndexInArray(supported_boolean_code, WXSIZEOF(supported_boolean_code), value);
    censorChkBx->SetValue((index>=0)?index:0);
    value = conf->Read(wxT("RESIZE_MOVIES"), supported_boolean_code[0]);
    index = optionIndexInArray(supported_boolean_code, WXSIZEOF(supported_boolean_code), value);
    resmovChkBx->SetValue((index>=0)?index:0);
    value = conf->Read(wxT("ATMOSPHERIC_SOUNDS"), supported_boolean_code[0]);
    index = optionIndexInArray(supported_boolean_code, WXSIZEOF(supported_boolean_code), value);
    atmosChkBx->SetValue((index>=0)?index:0);
    value = conf->Read(wxT("ATMOS_FREQUENCY"), lowmedhigh_code[0]);
    index = optionIndexInArray(lowmedhigh_code, WXSIZEOF(lowmedhigh_code), value);
    atmosFrequencyRadio->SetSelection((index>=0)?index:0);
    value = conf->Read(wxT("ATMOS_VOLUME"), lowmedhigh_code[0]);
    index = optionIndexInArray(lowmedhigh_code, WXSIZEOF(lowmedhigh_code), value);
    atmosVolumeRadio->SetSelection((index>=0)?index:0);
}

void GameSettings::readDisplaySettings()
{
    int w, h;
    int mode = optionIndexInArray(display_mode_code, WXSIZEOF(display_mode_code),
        conf->Read(wxT("DISPLAY_MODE"), wxEmptyString).Trim(true).Trim(false));
    resListBox->Clear();
    if ((mode >= 0) || conf->HasEntry(wxT("RESOLUTION")))
    {
        wxStringTokenizer tokenz(conf->Read(wxT("RESOLUTION"), wxEmptyString), wxT(" \t\r\n"));
        while (tokenz.HasMoreTokens())
        {
            if (parseResolution(tokenz.GetNextToken(), w, h))
                resListBox->Append(resolutionText(w, h));
        }
    }
    else
    {
        // Config from before DISPLAY_MODE and RESOLUTION; the first entry decides about the mode
        wxStringTokenizer tokenz(conf->Read(wxT("INGAME_RES"), wxEmptyString), wxT(" \t\r\n"));
        while (tokenz.HasMoreTokens())
        {
            int entry_mode;
            if (!parseLegacyVideoMode(tokenz.GetNextToken(), entry_mode, w, h))
                continue;
            if (mode < 0)
                mode = entry_mode;
            resListBox->Append(resolutionText(w, h));
        }
    }
    if (resListBox->IsEmpty())
        resListBox->Append(wxT("DESKTOP"));
    displayModeRadio->SetSelection((mode >= 0) ? mode : displayMode_Borderless);
    // SetSelection() doesn't generate event
    UpdateResolutionsEnabled();
}

int GameSettings::verifyConfiguration()
{
    return 2;
}

void GameSettings::writeConfiguration()
{
    wxString strValue;
    conf->Write(wxT("INSTALL_PATH"), installPath);
    //conf->Write(wxT("INSTALL_TYPE"), installType);
    //conf->Write(wxT("KEYBOARD"), keybLayout);
    conf->Write(wxT("LANGUAGE"), supported_languages_code[langRadio->GetSelection()]);
    conf->Write(wxT("SCREENSHOT"), supported_scrshotfmt_code[scrshotRadio->GetSelection()]);
    conf->Write(wxT("DISPLAY_MODE"), display_mode_code[displayModeRadio->GetSelection()]);
    for (unsigned int i=0; i < resListBox->GetCount(); i++) {
        if (i > 0)
            strValue.Append(" ");
        strValue.Append(resListBox->GetString(i));
    }
    if (strValue.IsEmpty())
        strValue = wxT("DESKTOP");
    conf->Write(wxT("RESOLUTION"), strValue);
    // Replaced by the two options above
    conf->DeleteEntry(wxT("FRONTEND_RES"));
    conf->DeleteEntry(wxT("INGAME_RES"));
    conf->Write(wxT("POINTER_SENSITIVITY"), mouseSensitvTxtCtrl->GetValue());
    conf->Write(wxT("CENSORSHIP"), supported_boolean_code[censorChkBx->GetValue()]);
    conf->Write(wxT("RESIZE_MOVIES"), supported_boolean_code[resmovChkBx->GetValue()]);
    conf->Write(wxT("ATMOSPHERIC_SOUNDS"), supported_boolean_code[atmosChkBx->GetValue()]);
    conf->Write(wxT("ATMOS_FREQUENCY"), lowmedhigh_code[atmosFrequencyRadio->GetSelection()]);
    conf->Write(wxT("ATMOS_VOLUME"), lowmedhigh_code[atmosVolumeRadio->GetSelection()]);
    //conf->Save(); -- saving is automatic when the object is destroyed
}


/******************************************************************************/
