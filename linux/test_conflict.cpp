// SPDX-License-Identifier: CC0-1.0
#include <wx/wx.h>
#include <wx/uiaction.h>
#include <wx/modalhook.h>
#include <iostream>
#include "transfer.h"
#include "dialog.inc"

class FolderProbe : public wxModalDialogHook {
public:
    int answer = wxID_CANCEL;
    bool internal = false, checked = false;
    wxString destination;
    int Enter(wxDialog* dialog) override {
        auto* msg = dynamic_cast<wxMessageDialog*>(dialog);
        if (!msg) return wxID_CANCEL;
        const auto text = msg->GetExtendedMessage();
        checked = (msg->GetMessageDialogStyle() & wxNO_DEFAULT) &&
            text.Contains(destination) && text.Contains("lab.invalid") &&
            msg->GetNoLabel() == "Cancel" &&
            (internal ? (text.Contains("could not delete") && text.Contains("even when it was empty") &&
                         text.Contains("Storage > My Files") && text.Contains("individual files") &&
                         text.Contains("SD data card") && msg->GetYesLabel() == "Create Anyway")
                      : (text == destination && msg->GetYesLabel() == "Create Folder"));
        return answer;
    }
};

class ConflictTest : public wxApp {
public:
    bool OnInit() override {
        SetExitOnFrameDelete(false);
        return true;
    }

    int OnRun() override {
        using Result = zeus::Conflict;
        const struct Case { const char* name; int action; Result expected; } cases[] = {
            {"Replace", wxID_YES, Result::Replace},
            {"Keep Both", wxID_NO, Result::KeepBoth},
            {"Cancel", wxID_CANCEL, Result::Fail},
            {"Close", wxID_CLOSE, Result::Fail},
            {"Escape", WXK_ESCAPE, Result::Fail},
            {"Enter", WXK_RETURN, Result::Fail},
        };
        const Target target{"lab.invalid", "/demo"};
        bool success = true;
        FolderProbe probe;
        probe.Register();
        for (const char* path : {"/userdata/OpenCPN", "/userdata/Other", "/SD1/OpenCPN", "/SD2/OpenCPN"}) {
            const Target dest{"lab.invalid", path};
            probe.internal = dest.folder.find("/userdata/") == 0;
            probe.destination = dest.label();
            for (int answer : {wxID_NO, wxID_CANCEL, wxID_YES}) {
                probe.checked = false;
                probe.answer = answer;
                const bool allowed = confirmFolderCreation(nullptr, dest);
                success &= probe.checked && allowed == (answer == wxID_YES);
            }
        }
        probe.Unregister();
        std::cout << "Folder confirmation " << (success ? "OK" : "FAILED") << std::endl;
        for (const auto& test : cases) {
            bool dispatched = false;
            bool defaults = false;
            wxEvtHandler events;
            wxTimer trigger(&events);
            wxTimer timeout(&events);
            auto modal = []() -> wxDialog* {
                for (auto* window : wxTopLevelWindows) {
                    auto* dialog = dynamic_cast<wxDialog*>(window);
                    if (dialog && dialog->IsModal()) return dialog;
                }
                return nullptr;
            };
            events.Bind(wxEVT_TIMER, [&](wxTimerEvent&) {
                auto* dialog = modal();
                if (!dialog) return;
                auto* cancel = dialog->FindWindow(wxID_CANCEL);
                defaults = cancel && dialog->GetDefaultItem() == cancel &&
                           dialog->GetEscapeId() == wxID_CANCEL;
                if (test.action == wxID_CLOSE) {
                    dispatched = dialog->Close();
                } else if (test.action == WXK_ESCAPE || test.action == WXK_RETURN) {
                    wxUIActionSimulator keyboard;
                    dispatched = keyboard.Char(test.action);
                } else {
                    auto* button = dynamic_cast<wxButton*>(dialog->FindWindow(test.action));
                    if (!button || button->GetLabelText() != test.name) return;
                    wxCommandEvent click(wxEVT_BUTTON, test.action);
                    click.SetEventObject(button);
                    dispatched = button->GetEventHandler()->ProcessEvent(click);
                }
            }, trigger.GetId());
            events.Bind(wxEVT_TIMER, [&](wxTimerEvent&) {
                dispatched = false;
                if (auto* dialog = modal()) dialog->EndModal(wxID_CANCEL);
            }, timeout.GetId());
            trigger.StartOnce(200);
            timeout.StartOnce(2300);
            const auto result = chooseConflict(nullptr, target, "synthetic.gpx");
            timeout.Stop();
            const bool ok = dispatched && defaults && result == test.expected;
            std::cout << test.name << (ok ? " OK" : " FAILED") << std::endl;
            success &= ok;
        }
        return success ? 0 : 1;
    }
};

wxIMPLEMENT_APP(ConflictTest);
