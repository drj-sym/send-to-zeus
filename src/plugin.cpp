// SPDX-License-Identifier: GPL-2.0-or-later
// Free software under GPL version 2 or later, without warranty. See LICENSE.
// SendToZeus - OpenCPN API 1.20. No peer service or navigation commands.
#include <wx/wx.h>
#include <wx/fileconf.h>
#include <wx/msgdlg.h>
#include <ocpn_plugin.h>
#include "transfer.h"
#include <chrono>
#include <future>
#include <memory>
#include <stdexcept>
#include <utility>

namespace {
wxString ui(const std::string& value) {
    return wxString::FromUTF8(value.data(), value.size());
}
std::string bytes(const wxString& value) {
    auto b = value.utf8_str();
    return b.data() ? std::string(b.data(), b.length()) : std::string();
}
struct Target {
    std::string host = "ZEUS";
    std::string folder = "/userdata/OpenCPN";
    int slot() const { return folder.rfind("/SD1/",0)==0 ? 1 : folder.rfind("/SD2/",0)==0 ? 2 : 0; }
    std::string relative() const {
        return slot() ? folder.substr(5) : folder.rfind("/userdata/",0)==0 ? folder.substr(10) : folder;
    }
    std::string location() const {
        return (slot() ? "Memory Card - " + std::to_string(slot()) : "My Files") + " → " + relative();
    }
    wxString label() const { return ui("Device\n" + host + "\n\nFolder\n" + location()); }
};

void notify(wxWindow* parent, const wxString& message, long icon) {
    wxMessageDialog dialog(parent, message, "Send to Zeus", wxOK | icon);
    dialog.SetOKLabel("OK");
    dialog.ShowModal();
}

bool confirm(wxWindow* parent, const wxString& question, const wxString& details,
             const wxString& action) {
    wxMessageDialog dialog(parent, question, "Send to Zeus",
                           wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);
    dialog.SetExtendedMessage(details);
    dialog.SetYesNoLabels(action, "Cancel");
    return dialog.ShowModal() == wxID_YES;
}

bool confirmFolderCreation(wxWindow* parent, const Target& dest) {
    if (dest.slot())
        return confirm(parent, "Create this folder on the plotter?", dest.label(), "Create Folder");

    return confirm(parent, "Create this folder in My Files anyway?",
        dest.label() +
        "\n\nOn the B&G Zeus3S 9 we tested, we could not delete a folder "
        "created via FTP in My Files, even when it was empty."
        "\n\nYou can still delete individual files on the plotter under "
        "Storage > My Files. We recommend using a separate SD data card instead.",
        "Create Anyway");
}

// Keep the destructive choice off the default key on both Windows and GTK.
zeus::Conflict chooseConflict(wxWindow* parent, const Target& dest, const std::string& file) {
    wxDialog dialog(parent, wxID_ANY, "Send to Zeus");
    auto* layout = new wxBoxSizer(wxVERTICAL);
    auto* title = new wxStaticText(&dialog, wxID_ANY, "A file with this name already exists.");
    title->SetFont(title->GetFont().Bold());
    layout->Add(title, 0, wxALL, 16);
    auto* path = new wxTextCtrl(&dialog, wxID_ANY, ui(dest.host+"   "+dest.folder+"/"+file),
                                wxDefaultPosition, wxDefaultSize, wxTE_READONLY);
    path->SetInsertionPointEnd();
    layout->Add(path, 0, wxLEFT|wxRIGHT|wxBOTTOM|wxEXPAND, 16);
    layout->Add(new wxStaticText(&dialog, wxID_ANY,
        "Replace the existing GPX file or save a numbered copy.\n"
        "Routes already imported on the plotter will not change."), 0, wxLEFT|wxRIGHT|wxBOTTOM, 16);
    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    buttons->AddStretchSpacer();
    auto add = [&](int id, const wxString& text) {
        auto* button = new wxButton(&dialog,id,text);
        button->Bind(wxEVT_BUTTON,[&dialog,id](wxCommandEvent&){ dialog.EndModal(id); });
        buttons->Add(button,0,wxLEFT,8);
        return button;
    };
    add(wxID_YES,"Replace");
    add(wxID_NO,"Keep Both");
    auto* cancel = add(wxID_CANCEL,"Cancel");
    cancel->SetDefault();
    dialog.SetEscapeId(wxID_CANCEL);
    layout->Add(buttons,0,wxEXPAND|wxLEFT|wxRIGHT|wxBOTTOM,16);
    dialog.SetSizerAndFit(layout);
    dialog.CentreOnParent();
    cancel->SetFocus();
    switch (dialog.ShowModal()) {
        case wxID_YES: return zeus::Conflict::Replace;
        case wxID_NO: return zeus::Conflict::KeepBoth;
        default: return zeus::Conflict::Fail;
    }
}

// Keep wx objects on the main thread. The modal window stays alive until
// the bounded FTP operation finishes, including when the window is closed.
template<class Work>
bool perform(wxWindow* parent, const wxString& title, Work work) {
    try {
        wxDialog wait(parent, wxID_ANY, "Send to Zeus", wxDefaultPosition,
                      wxDefaultSize, wxCAPTION | wxBORDER_SIMPLE);
        auto* box = new wxBoxSizer(wxVERTICAL);
        box->Add(new wxStaticText(&wait, wxID_ANY, title), 0, wxALL, 18);
        auto* bar = new wxGauge(&wait, wxID_ANY, 100, wxDefaultPosition, wxSize(320,-1));
        box->Add(bar, 0, wxLEFT|wxRIGHT|wxBOTTOM|wxEXPAND, 18);
        wait.SetSizerAndFit(box);
        wait.CentreOnParent();
        wait.SetEscapeId(wxID_NONE);
        wait.Bind(wxEVT_CLOSE_WINDOW, [](wxCloseEvent& e){ if (e.CanVeto()) e.Veto(); });
        auto job = std::async(std::launch::async, std::move(work));
        wxTimer timer(&wait);
        wait.Bind(wxEVT_TIMER, [&](wxTimerEvent&) {
            bar->Pulse();
            if (job.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready) {
                timer.Stop();
                wait.EndModal(wxID_OK);
            }
        }, timer.GetId());
        if (timer.Start(90)) wait.ShowModal();
        timer.Stop();
        job.get();
        return true;
    } catch (const std::exception& e) {
        notify(parent, ui(e.what()), wxICON_ERROR);
        return false;
    }
}

class SendToZeus final : public opencpn_plugin_120 {
    Target target;
    wxMenu menu;
    int item = -1, pointItem = -1;
    wxBitmap icon;
public:
    explicit SendToZeus(void* manager) : opencpn_plugin_120(manager), icon(32,32) {
        wxMemoryDC dc(icon);
        dc.SetBackground(wxBrush(wxColour(15,57,79)));
        dc.Clear();
        dc.SetPen(wxPen(wxColour(70,219,199),3));
        dc.DrawLine(6,24,14,9);
        dc.DrawLine(14,9,25,17);
        dc.SetBrush(*wxWHITE_BRUSH);
        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.DrawCircle(6,24,3);
        dc.DrawCircle(14,9,3);
        dc.DrawCircle(25,17,3);
    }
    int GetAPIVersionMajor() override { return 1; }
    int GetAPIVersionMinor() override { return 20; }
    int GetPlugInVersionMajor() override { return 0; }
    int GetPlugInVersionMinor() override { return 1; }
    int GetPlugInVersionPatch() override { return 5; }
    wxString GetCommonName() override { return "SendToZeus"; }
    wxBitmap* GetPlugInBitmap() override { return &icon; }
    wxString GetShortDescription() override { return "Send a route or waypoint directly to a B&G Zeus"; }
    wxString GetLongDescription() override {
        return "Right-click a route or waypoint and choose Send to Zeus. Import the GPX file on the plotter. "
               "Use Preferences to change the destination and manage files.";
    }
    int Init() override {
        if (auto* cfg = GetOCPNConfigObject()) {
            target.host = bytes(cfg->Read("/PlugIns/SendToZeus/Host",ui(target.host)));
            target.folder = bytes(cfg->Read("/PlugIns/SendToZeus/Folder",ui(target.folder)));
        }
        if (item < 0) {
            auto* command = menu.Append(wxID_ANY, "Send to Zeus", "Send this route to the plotter as a GPX file");
            item = AddCanvasContextMenuItemExt(command,this,"Route");
            auto* point = menu.Append(wxID_ANY, "Send to Zeus", "Send only this waypoint after confirmation");
            pointItem = AddCanvasContextMenuItemExt(point,this,"Waypoint");
        }
        return INSTALLS_CONTEXTMENU_ITEMS | WANTS_PREFERENCES;
    }
    bool DeInit() override {
        if (item >= 0) RemoveCanvasContextMenuItem(item);
        if (pointItem >= 0) RemoveCanvasContextMenuItem(pointItem);
        item = pointItem = -1;
        while (menu.GetMenuItemCount()) menu.Destroy(menu.FindItemByPosition(0));
        return true;
    }
    void OnContextMenuItemCallbackExt(int id, std::string guid, std::string type,
                                      double, double) override {
        const bool single = id == pointItem && type == "Waypoint";
        if (guid.empty() || (!single && (id != item || type != "Route"))) return;
        auto* parent = GetOCPNCanvasWindow();
        try {
            zeus::Route route;
            if (single) {
                auto wp = GetWaypoint_Plugin(ui(guid));
                if (!wp || wp->m_GUID != ui(guid))
                    throw std::runtime_error("This waypoint is no longer available.");
                route.name = bytes(wp->m_MarkName);
                if (route.name.find_first_not_of(" \r\n\t") == std::string::npos) route.name = "WP001";
                route.points.push_back({wp->m_lat, wp->m_lon, route.name});
                route.waypointOnly = true;
                if (!confirm(parent, "Send just this one waypoint to the Zeus?",
                             ui(route.name) + "\n\nIf you meant to send the whole route, choose Cancel "
                             "and right-click the line between two waypoints.",
                             "Send Waypoint Only")) return;
            } else {
                auto selected = GetRoute_Plugin(ui(guid));
                if (!selected || !selected->pWaypointList || selected->m_GUID != ui(guid))
                    throw std::runtime_error("This route is no longer available. Select it again.");
                route.name = bytes(selected->m_NameString);
                for (auto node = selected->pWaypointList->GetFirst(); node; node=node->GetNext()) {
                    const auto* wp = node->GetData();
                    if (!wp) throw std::runtime_error("The route contains an invalid waypoint.");
                    route.points.push_back({wp->m_lat,wp->m_lon,bytes(wp->m_MarkName)});
                }
                if (route.points.size()<2 || route.name.find_first_not_of(" \r\n\t")==std::string::npos)
                    throw std::runtime_error("Choose a named route with at least two waypoints.");
            }
            const auto dest = target;
            zeus::validate(dest.host,dest.folder);
            const auto base = zeus::filename_for(route);
            bool duplicate = false;
            if (!perform(parent, "Checking the destination folder...", [&] {
                duplicate = zeus::exists(dest.host,dest.folder,base);
            })) return;
            auto action = zeus::Conflict::Fail;
            if (duplicate) {
                action = chooseConflict(parent,dest,base);
                if (action == zeus::Conflict::Fail) return;
            }
            std::string file;
            const auto n = route.points.size();
            if (perform(parent,ui("Sending and verifying the GPX file on " + dest.host + "..."),
                        [dest,route=std::move(route),action,&file] {
                            file = zeus::upload(dest.host,dest.folder,route,action);
                        })) {
                notify(parent,ui("GPX file transferred and verified on "+dest.host+
                    " ("+std::to_string(n)+(n==1 ? " waypoint" : " waypoints")+").\n\n"+file+
                    "\n\nOn the Zeus, open Home → Storage → "+
                    dest.location()+".\nSelect the file and choose Import."),wxICON_INFORMATION);
            }
        } catch (const std::exception& e) {
            notify(parent,ui(e.what()),wxICON_ERROR);
        }
    }
    void ShowPreferencesDialog(wxWindow* parent) override;
};

void SendToZeus::ShowPreferencesDialog(wxWindow* parent) {
    wxDialog dlg(parent, wxID_ANY, ui("Send to Zeus · Preferences"), wxDefaultPosition,
                 wxDefaultSize, wxDEFAULT_DIALOG_STYLE|wxRESIZE_BORDER);
    auto* layout = new wxBoxSizer(wxVERTICAL);
    auto* grid = new wxFlexGridSizer(2,8,14);
    grid->AddGrowableCol(1);
    auto field = [&](const wxString& label, const std::string& value) {
        grid->Add(new wxStaticText(&dlg,wxID_ANY,label),0,wxALIGN_CENTER_VERTICAL);
        auto* text = new wxTextCtrl(&dlg,wxID_ANY,ui(value),wxDefaultPosition,wxSize(330,-1));
        grid->Add(text,1,wxEXPAND);
        return text;
    };
    auto* host = field("Device name or IP",target.host);
    host->SetHint("ZEUS");
    host->SetToolTip("Enter the plotter's network name or IPv4 address without ftp:// or a port.");
    grid->Add(new wxStaticText(&dlg,wxID_ANY,"Storage"),0,wxALIGN_CENTER_VERTICAL);
    auto* storage = new wxChoice(&dlg,wxID_ANY);
    storage->Append("My Files");
    storage->Append("SD Card - Slot 1");
    storage->Append("SD Card - Slot 2");
    storage->SetSelection(target.slot());
    grid->Add(storage,1,wxEXPAND);
    auto* folder = field("Destination folder",target.relative());
    folder->SetHint("OpenCPN");
    layout->Add(grid,0,wxALL|wxEXPAND,14);
    auto line = [&](wxString label) {
        auto* text = new wxStaticText(&dlg,wxID_ANY,label);
        layout->Add(text,0,wxLEFT|wxRIGHT|wxBOTTOM|wxEXPAND,14);
        return text;
    };
    line("SD requires OpenCPN/OPENCPN.TAG. Never use a chart card.");
    line("FTP is unencrypted. Use a trusted network.");
    auto* actions = new wxBoxSizer(wxHORIZONTAL);
    auto button = [&](wxString label) {
        auto* b = new wxButton(&dlg,wxID_ANY,label);
        actions->Add(b,0,wxRIGHT,6);
        return b;
    };
    auto* test = button("Test Connection");
    auto* create = button("Create Folder");
    auto* refresh = button("List Files");
    layout->Add(actions,0,wxLEFT|wxRIGHT|wxBOTTOM,14);
    line("File operations take effect immediately at the destination shown above.");
    auto* state = line("Choose List Files to view this folder.");
    auto* list = new wxListBox(&dlg,wxID_ANY,wxDefaultPosition,wxSize(-1,150));
    layout->Add(list,1,wxLEFT|wxRIGHT|wxBOTTOM|wxEXPAND,14);
    auto* remove = new wxButton(&dlg,wxID_ANY,"Delete Selected File...");
    layout->Add(remove,0,wxLEFT|wxBOTTOM,14);
    remove->Disable();
    line("Deleting a file leaves imported routes on the plotter.");
    auto* controls = dlg.CreateSeparatedButtonSizer(wxOK|wxCANCEL);
    layout->Add(controls,0,wxALL|wxEXPAND,10);
    dlg.FindWindow(wxID_OK)->SetLabel("Save Destination");
    dlg.FindWindow(wxID_CANCEL)->SetLabel("Cancel");
    dlg.SetSizerAndFit(layout);
    dlg.CentreOnParent();
    auto current = [&] {
        const int slot = storage->GetSelection();
        const std::string prefix = slot==0 ? "/userdata/" : "/SD"+std::to_string(slot)+"/";
        return Target{bytes(host->GetValue().Trim().Trim(false)),prefix+bytes(folder->GetValue().Trim().Trim(false))};
    };
    auto clear = [&] {
        list->Clear();
        remove->Disable();
        state->SetLabel("Choose List Files to view this folder.");
    };
    auto load = [&] {
        clear();
        const auto dest = current();
        std::vector<std::string> files;
        if (!perform(&dlg,"Loading files...",[&] {
            files=zeus::list_files(dest.host,dest.folder);
        })) return;
        for (const auto& file:files) {
            const auto label=ui(file);
            if (!label.empty() && bytes(label)==file) list->Append(label);
        }
        state->SetLabel(ui(std::to_string(list->GetCount())+
                        (list->GetCount()==1 ? " file listed" : " files listed")));
    };
    storage->Bind(wxEVT_CHOICE,[&](wxCommandEvent&){ clear(); });
    for (auto* fieldControl : {host,folder})
        fieldControl->Bind(wxEVT_TEXT,[&](wxCommandEvent&){ clear(); });
    list->Bind(wxEVT_LISTBOX,[&](wxCommandEvent&){ remove->Enable(list->GetSelection()!=wxNOT_FOUND); });
    refresh->Bind(wxEVT_BUTTON,[&](wxCommandEvent&){ load(); });
    test->Bind(wxEVT_BUTTON,[&](wxCommandEvent&){
        const auto dest=current();
        if (perform(&dlg,"Checking the device and folder...",[&] {zeus::check(dest.host,dest.folder);}))
            state->SetLabel("Connected. The destination folder is accessible.");
        else { clear(); state->SetLabel("Check the device and destination folder."); }
    });
    create->Bind(wxEVT_BUTTON,[&](wxCommandEvent&){
        const auto dest=current();
        try { zeus::validate(dest.host,dest.folder); }
        catch (const std::exception& e) { notify(&dlg,ui(e.what()),wxICON_ERROR); return; }
        if (!confirmFolderCreation(&dlg, dest)) return;
        if (perform(&dlg,"Creating folder...",[&] {zeus::create_folder(dest.host,dest.folder);})) load();
    });
    remove->Bind(wxEVT_BUTTON,[&](wxCommandEvent&){
        if (list->GetSelection()==wxNOT_FOUND) return;
        const auto dest=current();
        const auto file=bytes(list->GetStringSelection());
        if (!confirm(&dlg,"Permanently delete this file from the plotter?",
                     dest.label()+"\n\nFile\n"+ui(file)+"\n\nThis cannot be undone.","Delete File")) return;
        perform(&dlg,"Deleting file...",[&] {zeus::delete_file(dest.host,dest.folder,file);});
        load();
    });
    dlg.Bind(wxEVT_BUTTON,[&](wxCommandEvent&){
        const auto dest=current();
        try {
            zeus::validate(dest.host,dest.folder);
            auto* cfg=GetOCPNConfigObject();
            if (!cfg || !cfg->Write("/PlugIns/SendToZeus/Host",ui(dest.host)) ||
                !cfg->Write("/PlugIns/SendToZeus/Folder",ui(dest.folder)) || !cfg->Flush())
                throw std::runtime_error("OpenCPN could not save the destination.");
            target=dest;
            dlg.EndModal(wxID_OK);
        } catch (const std::exception& e) {
            notify(&dlg,ui(e.what()),wxICON_ERROR);
        }
    },wxID_OK);
    dlg.ShowModal();
}
} // namespace

#ifdef _WIN32
#define ZEUS_EXPORT __declspec(dllexport)
#else
#define ZEUS_EXPORT __attribute__((visibility("default")))
#endif
extern "C" ZEUS_EXPORT opencpn_plugin* create_pi(void* manager) { return new SendToZeus(manager); }
extern "C" ZEUS_EXPORT void destroy_pi(opencpn_plugin* plugin) { delete plugin; }
