#include "workspaces.hpp"
#include "../bar.hpp"
#include "workspace.hpp"
#include <map>

void bar::modules::Workspaces::change_active_ws(int ws_id) {
    for (auto workspace : this->workspaces) {
        if (workspace->id == ws_id) {
            workspace->active = true;
            workspace->add_css_class("active");
        } else {
            workspace->active = false;
            workspace->remove_css_class("active");
        }
    }
}

void bar::modules::Workspaces::destroy_ws(int ws_id) {
    for (auto workspace : this->workspaces) {
        if (workspace->id == ws_id) {
            workspace->exists = false;
            workspace->add_css_class("empty");
            workspace->remove_css_class("active");
            workspace->remove_css_class("occupied");
        }
    }
}

void bar::modules::Workspaces::create_ws(int ws_id) {
    for (auto workspace : this->workspaces) {
        if (workspace->id == ws_id) {
            workspace->exists = true;
            workspace->add_css_class("occupied");
        }
    }
}

hyprland::Workspace *bar::modules::Workspaces::get_ws_by_id(int id) {
    for (auto workspace : this->workspaces) {
        if (workspace->id == id)
            return workspace;
    }
    return nullptr;
}

bar::modules::Workspaces::Workspaces(std::vector<hyprland::Workspace *> ws, std::string indicator_type)
    : workspaces(ws)
    , indicator_type(indicator_type) {
    this->set_orientation(bar::orientation);
    this->set_spacing(6);

    if (bar::orientation == Gtk::Orientation::HORIZONTAL)
        this->set_valign(Gtk::Align::CENTER);
    else
        this->set_halign(Gtk::Align::CENTER);

    // no I am not writing actual logic for this
    const std::map<int, std::string> roman_numerals = {
        {1, "I"}, {2, "II"}, {3, "III"}, {4, "IV"}, {5, "V"}, {6, "VI"}, {7, "VII"}, {8, "VIII"}, {9, "IX"}, {10, "X"},
    };

    for (const auto &workspace : this->workspaces) {
        if (this->indicator_type == "id") {
            auto l = Gtk::make_managed<Gtk::Label>(std::to_string(workspace->id));
            workspace->append(*l);
        } else if (this->indicator_type == "roman") {
            auto it = roman_numerals.find(workspace->id);
            auto l =
                Gtk::make_managed<Gtk::Label>(it != roman_numerals.end() ? it->second : std::to_string(workspace->id));
            workspace->append(*l);
        }
        this->append(*workspace);
    }
}
