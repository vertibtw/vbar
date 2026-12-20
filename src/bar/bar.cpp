#include "bar.hpp"
#include "modules/layout.hpp"
#include "modules/workspace.hpp"
#include <algorithm>
#include <glib-unix.h>
#include <print>

namespace bar {
void Bar::apply_modules(std::string &list, Gtk::Box *box, std::shared_ptr<ini> conf,
                        std::vector<hyprland::Workspace *> initial_ws) {
    auto append_module = [&](Gtk::Widget &widget) {
        if (bar::orientation == Gtk::Orientation::VERTICAL)
            widget.set_halign(Gtk::Align::CENTER);
        box->append(widget);
    };

    for (const auto &sub : list | std::views::split(',')) {
        std::string mod_name(sub.begin(), sub.end());
        if (mod_name.empty())
            continue; // skip empties from trailing/double commas

        // might convert this to a map of functions later, idk though
        if (mod_name == "workspaces") {
            std::string type;
            // the validity of this is checked before
            if (conf->contains("workspaces", "ws-indicator-type")) {
                type = (*conf)["workspaces"]["ws-indicator-type"];
            } else {
                type = "id";
            }
            this->mod_workspaces = Gtk::make_managed<bar::modules::Workspaces>(initial_ws, type);
            append_module(*this->mod_workspaces);
        } else if (mod_name == "layout") {
            this->mod_layout_btn = Gtk::make_managed<bar::modules::LayoutBtn>(initial_ws, this->ipc);
            append_module(*this->mod_layout_btn);
        } else if (mod_name == "title") {
            bool show_icon = true;
            if (conf->contains("title", "icon")) {
                const auto &value = (*conf)["title"]["icon"];
                if (value == "true") {
                    show_icon = true;
                } else if (value == "false") {
                    show_icon = false;
                } else {
                    lg::warn(std::format("invalid title icon value '{}', using true", value));
                }
            }
            this->mod_window_title = Gtk::make_managed<bar::modules::WindowTitle>(this->ipc, show_icon);
            append_module(*this->mod_window_title);
            this->register_text_label(this->mod_window_title->text_label());
        } else if (mod_name == "clock") {
            this->mod_clock = Gtk::make_managed<bar::modules::Clock>();
            append_module(*this->mod_clock);
        } else if (mod_name == "battery") {
            this->mod_battery = Gtk::make_managed<bar::modules::Battery>();
            append_module(*this->mod_battery);
        } else if (mod_name == "volume") {
            this->mod_vol_win = Gtk::make_managed<bar::modules::VolumeWindow>(this->services->volume);
            this->mod_vol_btn =
                Gtk::make_managed<bar::modules::VolumeButton>(this->mod_vol_win, this->services->volume);
            append_module(*this->mod_vol_btn);
        } else if (mod_name == "systray") {
            this->mod_systray = Gtk::make_managed<bar::modules::Systray>(this->services->tray);
            append_module(*this->mod_systray);
        } else if (mod_name == "media") {
            this->mod_media_win = Gtk::make_managed<bar::modules::MediaWindow>(this->services->mpris);
            this->mod_media =
                Gtk::make_managed<bar::modules::Media>(this->mod_media_win, this->services->mpris);
            append_module(*this->mod_media);
            this->register_text_label(this->mod_media->text_label());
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

            bool rotate = false;
            if (custom.contains("rotate")) {
                if (custom["rotate"] == "true") {
                    rotate = true;
                } else if (custom["rotate"] != "false") {
                    lg::warn(std::format("invalid rotate value '{}' for custom module '{}', using false",
                                         custom["rotate"], mod_name));
                }
            }
            if (bar::orientation != Gtk::Orientation::VERTICAL)
                rotate = false;

            const std::string exec = custom.contains("exec") ? custom["exec"] : "";
            const std::string type = custom.contains("type") ? custom["type"] : "default";
            auto *button = Gtk::make_managed<bar::modules::CustomButton>(custom["label"], exec, type, rotate);
            append_module(*button);
            this->register_text_label(button->text_label());
        } else {
            lg::warn(std::format("invalid module '{}', skipping", mod_name));
        }
    }
}

void Bar::register_text_label(bar::modules::RotatedLabel *label) {
    if (!label)
        return;
    this->text_labels.push_back(label);
    label->text_changed.connect([this]() {
        if (this->get_mapped())
            this->update_text_caps();
    });
}

void Bar::update_text_caps() {
    if (this->available_length <= 0 || this->text_labels.empty())
        return;

    for (auto *label : this->text_labels)
        label->set_max_text_length(-1);

    int total = 0;
    for (auto *box : {this->l_box, this->c_box, this->r_box}) {
        int minimum = 0;
        int natural = 0;
        int minimum_baseline = -1;
        int natural_baseline = -1;
        box->measure(bar::orientation, -1, minimum, natural, minimum_baseline, natural_baseline);
        total += natural;
    }

    const int overflow = total - this->available_length;
    if (overflow <= 0)
        return;

    const bool vertical = bar::orientation == Gtk::Orientation::VERTICAL;
    struct TextItem {
        bar::modules::RotatedLabel *label;
        int length;
    };
    std::vector<TextItem> items;
    int total_text = 0;
    for (auto *label : this->text_labels) {
        if (label->is_rotated() != vertical)
            continue;
        const int length = label->get_natural_text_length();
        if (length <= 0)
            continue;
        items.push_back({label, length});
        total_text += length;
    }
    if (items.empty())
        return;

    int remaining = std::max(0, total_text - overflow);
    std::sort(items.begin(), items.end(), [](const auto &a, const auto &b) { return a.length < b.length; });

    for (size_t i = 0; i < items.size(); ++i) {
        const int cap = remaining / static_cast<int>(items.size() - i);
        if (items[i].length <= cap) {
            remaining -= items[i].length;
            continue;
        }
        for (size_t j = i; j < items.size(); ++j)
            items[j].label->set_max_text_length(cap);
        break;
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

    GdkRectangle geometry;
    gdk_monitor_get_geometry(this->monitor, &geometry);
    int length = bar::orientation == Gtk::Orientation::HORIZONTAL ? geometry.width : geometry.height;
    auto subtract_margin = [&](const char *key) {
        if ((*conf).contains("bar", key))
            length -= std::stoi((*conf)["bar"][key]);
    };
    if (bar::orientation == Gtk::Orientation::HORIZONTAL) {
        subtract_margin("margin-left");
        subtract_margin("margin-right");
    } else {
        subtract_margin("margin-top");
        subtract_margin("margin-bottom");
    }
    this->available_length = std::max(0, length - 4); // bar CSS padding

    auto main_box = Gtk::make_managed<Gtk::CenterBox>();
    main_box->set_expand(true);
    this->set_child(*main_box);

    this->l_box = Gtk::make_managed<Gtk::Box>();
    this->c_box = Gtk::make_managed<Gtk::Box>();
    this->r_box = Gtk::make_managed<Gtk::Box>();
    auto *l_box = this->l_box;
    auto *c_box = this->c_box;
    auto *r_box = this->r_box;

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

    this->signal_map().connect([this]() { this->update_text_caps(); });
}
} // namespace bar
