#include "bar.hpp"
#include "modules/layout.hpp"
#include "modules/workspace.hpp"
#include <glib-unix.h>
#include <print>

namespace bar {
void Bar::apply_modules(std::string &list, Gtk::Box *box, std::shared_ptr<ini> conf,
                        std::vector<hyprland::Workspace *> initial_ws) {
    for (const auto &sub : list | std::views::split(',')) {
        std::string mod_name(sub.begin(), sub.end());
        if (mod_name.empty())
            continue; // skip empties from trailing/double commas

        // might convert this to a map of functions later, idk though
        if (mod_name == "workspaces") {
            std::string type;
            // the validity of this is checked before
            if (conf->contains("bar", "ws-indicator-type")) {
                type = (*conf)["bar"]["ws-indicator-type"];
            } else {
                type = "id";
            }
            this->mod_workspaces = Gtk::make_managed<bar::modules::Workspaces>(initial_ws, type);
            box->append(*this->mod_workspaces);
        } else if (mod_name == "layout") {
            this->mod_layout_btn = Gtk::make_managed<bar::modules::LayoutBtn>(initial_ws, this->ipc);
            box->append(*this->mod_layout_btn);
        } else if (mod_name == "title") {
            this->mod_window_title = Gtk::make_managed<bar::modules::WindowTitle>(this->ipc);
            box->append(*this->mod_window_title);
        } else if (mod_name == "clock") {
            this->mod_clock = Gtk::make_managed<bar::modules::Clock>();
            box->append(*this->mod_clock);
        } else if (mod_name == "battery") {
            this->mod_battery = Gtk::make_managed<bar::modules::Battery>();
            box->append(*this->mod_battery);
        } else if (mod_name == "volume") {
            this->mod_vol_win = Gtk::make_managed<bar::modules::VolumeWindow>(this->services->volume);
            this->mod_vol_btn =
                Gtk::make_managed<bar::modules::VolumeButton>(this->mod_vol_win, this->services->volume);
            box->append(*this->mod_vol_btn);
        } else if (mod_name == "systray") {
            this->mod_systray = Gtk::make_managed<bar::modules::Systray>(this->services->tray);
            box->append(*this->mod_systray);
        } else if (mod_name == "media") {
            this->mod_media = Gtk::make_managed<bar::modules::Media>(this->services->mpris);
            box->append(*this->mod_media);
        } else if (mod_name.starts_with('$')) {
            std::string section = mod_name.substr(1);
            if (!section.starts_with("custom."))
                section = "custom." + section;

            if (!conf->contains(section)) {
                lg::warn(std::format("invalid custom module '{}', skipping", mod_name));
                continue;
            }

            auto &custom = (*conf)[section];
            if (!custom.contains("label")) {
                lg::warn(std::format("custom module '{}' needs a label, skipping", mod_name));
                continue;
            }

            const std::string exec = custom.contains("exec") ? custom["exec"] : "";
            const std::string type = custom.contains("type") ? custom["type"] : "default";
            box->append(*Gtk::make_managed<bar::modules::CustomButton>(custom["label"], exec, type));
        } else {
            lg::warn(std::format("invalid module '{}', skipping", mod_name));
        }
    }
}

void Bar::on_event(std::string event, std::string arg) {
    Glib::signal_idle().connect_once([this, event, arg]() -> void {
        if (event == "workspace") {
            if (this->mod_workspaces) {
                int ws_id = std::stoi(arg);
                this->mod_workspaces->change_active_ws(ws_id);
                if (this->mod_layout_btn)
                    this->mod_layout_btn->on_workspace_change(this->mod_workspaces->get_ws_by_id(ws_id));
            }
        } else if (event == "createworkspace") {
            if (this->mod_workspaces) {
                int ws_id = std::stoi(arg);
                this->mod_workspaces->create_ws(ws_id);
                if (this->mod_layout_btn)
                    this->mod_layout_btn->on_workspace_change(this->mod_workspaces->get_ws_by_id(ws_id));
            }
        } else if (event == "destroyworkspace") {
            if (this->mod_workspaces) {
                int ws_id = std::stoi(arg);
                this->mod_workspaces->destroy_ws(ws_id);
            }
        } else if (event == "activewindow") {
            if (this->mod_window_title)
                this->mod_window_title->on_window_title_change(arg);
        } else if (event == "focusedmon") {
            if (this->mod_workspaces) {
                int ws_id = std::stoi(arg.substr(arg.find(',') + 1));
                this->mod_workspaces->change_active_ws(ws_id);
                if (this->mod_layout_btn)
                    this->mod_layout_btn->on_workspace_change(this->mod_workspaces->get_ws_by_id(ws_id));
            }
        } else {
            // std::cout << "ommited event: " << event << " >> " << arg << "\n";
        }
    });
}

Bar::Bar(std::shared_ptr<ini> conf, std::shared_ptr<hyprland::Ipc> ipc, std::shared_ptr<Services> services,
         GdkMonitor *monitor)
    : ipc(ipc)
    , services(services)
    , monitor(monitor) {
    if (!(*conf).contains("bar")) {
        lg::err("config does not contain a bar section, bar will not be created.");
        return;
    }
    this->set_title("v.bar");
    this->set_default_size(67, 69);
    gtk_layer_init_for_window(this->gobj());
    gtk_layer_set_monitor(this->gobj(), this->monitor);
    gtk_layer_set_namespace(this->gobj(), "v.bar");

    // this->ipc = std::make_shared<hyprland::Ipc>();

    // g_unix_signal_add(SIGUSR1, &this->toggle_visible, NULL);
    g_unix_signal_add(
        SIGUSR1,
        +[](gpointer data) -> gboolean {
            auto *bar = static_cast<Bar *>(data);

            bar->set_visible(!bar->get_visible());

            return G_SOURCE_CONTINUE;
        },
        this);

    gtk_layer_auto_exclusive_zone_enable(this->gobj());

    this->add_css_class("bar");

    // TODO: find a cleaner way to do this maybe
    if (!(*conf).contains("bar", "position")) {
        lg::warn("no bar position provided, using default (top)");
        goto top; // I feel like linus torvalds
    } else if ((*conf)["bar"]["position"] == "top") {
    top:
        gtk_layer_set_anchor(this->gobj(), GTK_LAYER_SHELL_EDGE_LEFT, true);
        gtk_layer_set_anchor(this->gobj(), GTK_LAYER_SHELL_EDGE_RIGHT, true);
        gtk_layer_set_anchor(this->gobj(), GTK_LAYER_SHELL_EDGE_TOP, true);
        gtk_layer_set_anchor(this->gobj(), GTK_LAYER_SHELL_EDGE_BOTTOM, false);
        bar::orientation = Gtk::Orientation::HORIZONTAL;
    } else if ((*conf)["bar"]["position"] == "bottom") {
        gtk_layer_set_anchor(this->gobj(), GTK_LAYER_SHELL_EDGE_LEFT, true);
        gtk_layer_set_anchor(this->gobj(), GTK_LAYER_SHELL_EDGE_RIGHT, true);
        gtk_layer_set_anchor(this->gobj(), GTK_LAYER_SHELL_EDGE_TOP, false);
        gtk_layer_set_anchor(this->gobj(), GTK_LAYER_SHELL_EDGE_BOTTOM, true);
        bar::orientation = Gtk::Orientation::HORIZONTAL;
    } else if ((*conf)["bar"]["position"] == "left") {
        gtk_layer_set_anchor(this->gobj(), GTK_LAYER_SHELL_EDGE_LEFT, true);
        gtk_layer_set_anchor(this->gobj(), GTK_LAYER_SHELL_EDGE_RIGHT, false);
        gtk_layer_set_anchor(this->gobj(), GTK_LAYER_SHELL_EDGE_TOP, true);
        gtk_layer_set_anchor(this->gobj(), GTK_LAYER_SHELL_EDGE_BOTTOM, true);
        bar::orientation = Gtk::Orientation::VERTICAL;
    } else if ((*conf)["bar"]["position"] == "right") {
        gtk_layer_set_anchor(this->gobj(), GTK_LAYER_SHELL_EDGE_LEFT, false);
        gtk_layer_set_anchor(this->gobj(), GTK_LAYER_SHELL_EDGE_RIGHT, true);
        gtk_layer_set_anchor(this->gobj(), GTK_LAYER_SHELL_EDGE_TOP, true);
        gtk_layer_set_anchor(this->gobj(), GTK_LAYER_SHELL_EDGE_BOTTOM, true);
        bar::orientation = Gtk::Orientation::VERTICAL;
    } else {
        lg::warn(std::format("invalid bar position ('{}'), using default (top)", (*conf)["bar"]["position"]));
        goto top;
    }

    this->add_css_class(bar::orientation == Gtk::Orientation::HORIZONTAL ? "horizontal_bar" : "vertical_bar");

#define ASSERT_INT(conf_val)                                                                                           \
    if (!util::is_number(conf_val)) {                                                                                  \
        lg::err("margin values have to be integers.");                                                                 \
        std::exit(1);                                                                                                  \
    }

    if ((*conf).contains("bar", "margin-left")) {
        ASSERT_INT((*conf)["bar"]["margin-left"]);
        gtk_layer_set_margin(this->gobj(), GTK_LAYER_SHELL_EDGE_LEFT, std::stoi((*conf)["bar"]["margin-left"]));
    }
    if ((*conf).contains("bar", "margin-right")) {
        ASSERT_INT((*conf)["bar"]["margin-right"]);
        gtk_layer_set_margin(this->gobj(), GTK_LAYER_SHELL_EDGE_RIGHT, std::stoi((*conf)["bar"]["margin-right"]));
    }
    if ((*conf).contains("bar", "margin-top")) {
        ASSERT_INT((*conf)["bar"]["margin-top"]);
        gtk_layer_set_margin(this->gobj(), GTK_LAYER_SHELL_EDGE_TOP, std::stoi((*conf)["bar"]["margin-top"]));
    }

    if ((*conf).contains("bar", "margin-bottom")) {
        ASSERT_INT((*conf)["bar"]["margin-bottom"]);
        gtk_layer_set_margin(this->gobj(), GTK_LAYER_SHELL_EDGE_BOTTOM, std::stoi((*conf)["bar"]["margin-bottom"]));
    }

    if ((*conf).contains("bar", "thickness")) {
        ASSERT_INT((*conf)["bar"]["thickness"]);
        int value = std::stoi((*conf)["bar"]["thickness"]);
        gtk_window_set_default_size(this->gobj(), bar::orientation == Gtk::Orientation::VERTICAL ? value : 0,
                                    bar::orientation == Gtk::Orientation::HORIZONTAL ? value : 0);
    }
#undef ASSERT_INT

    auto main_box = Gtk::make_managed<Gtk::CenterBox>();
    main_box->set_expand(true);
    this->set_child(*main_box);

    auto l_box = Gtk::make_managed<Gtk::Box>();
    auto c_box = Gtk::make_managed<Gtk::Box>();
    auto r_box = Gtk::make_managed<Gtk::Box>();

    // default
    l_box->set_spacing(6);
    c_box->set_spacing(6);
    r_box->set_spacing(6);

    if ((*conf).contains("bar", "spacing")) {

        int spacing = std::stoi((*conf)["bar"]["spacing"]);
        l_box->set_spacing(spacing);
        c_box->set_spacing(spacing);
        r_box->set_spacing(spacing);
    }

    // popups
    // actual bar layout
    l_box->add_css_class("left-box");
    c_box->add_css_class("center-box");
    r_box->add_css_class("right-box");

    main_box->set_start_widget(*l_box);
    main_box->set_center_widget(*c_box);
    main_box->set_end_widget(*r_box);

    auto initial_ws = this->ipc->get_initial_workspaces();
    if ((*conf).contains("bar", "modules-left")) {
        apply_modules((*conf)["bar"]["modules-left"], l_box, conf, initial_ws);
    }

    if ((*conf).contains("bar", "modules-center")) {
        apply_modules((*conf)["bar"]["modules-center"], c_box, conf, initial_ws);
    }
    if ((*conf).contains("bar", "modules-right")) {
        apply_modules((*conf)["bar"]["modules-right"], r_box, conf, initial_ws);
    }

    // orientation
    main_box->set_orientation(bar::orientation);
    l_box->set_orientation(bar::orientation);
    c_box->set_orientation(bar::orientation);
    r_box->set_orientation(bar::orientation);
}
} // namespace bar
