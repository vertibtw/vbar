#pragma once
#include <cstdint>
#include <gtkmm.h>
#include <memory>
#include <sigc++/sigc++.h>

namespace bar::services {
class MprisService;
struct MediaState;
} // namespace bar::services

namespace bar::modules {

class MediaWindow : public Gtk::Popover {
    public:
    explicit MediaWindow(std::shared_ptr<bar::services::MprisService>);
    ~MediaWindow() override;

    private:
    std::shared_ptr<bar::services::MprisService> service;

    Gtk::Image *cover = nullptr;
    Gtk::Label *title = nullptr;
    Gtk::Label *artist = nullptr;
    Gtk::Label *album = nullptr;
    Gtk::ProgressBar *progress = nullptr;
    Gtk::Label *time = nullptr;
    Gtk::Label *play_label = nullptr;
    Glib::ustring art_url;
    sigc::connection timer;

    void update(bar::services::MediaState);
    void update_cover(const Glib::ustring &);
    void update_position();
    void start_timer();
    void stop_timer();
};

} // namespace bar::modules
