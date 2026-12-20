#include "media_window.hpp"
#include "../../services/mpris_service.hpp"
#include <algorithm>
#include <format>

namespace bar::modules {

namespace {

std::string format_time(int64_t microseconds) {
    const int64_t total = std::max<int64_t>(0, microseconds / 1'000'000);
    return std::format("{}:{:02}", total / 60, total % 60);
}

Gtk::Button *icon_button(Gtk::Label &label) {
    auto *button = Gtk::make_managed<Gtk::Button>();
    button->add_css_class("image_btn");
    button->set_has_frame(false);
    button->set_child(label);
    return button;
}

} // namespace

MediaWindow::MediaWindow(std::shared_ptr<bar::services::MprisService> service)
    : service(service) {
    auto *box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 8);
    box->set_margin(4);

    this->cover = Gtk::make_managed<Gtk::Image>();
    this->cover->set_pixel_size(96);
    this->cover->set_size_request(96, 96);
    this->cover->add_css_class("media_cover");

    auto *info = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 4);
    info->set_size_request(180, -1);

    this->title = Gtk::make_managed<Gtk::Label>();
    this->title->set_xalign(0);
    this->title->set_ellipsize(Pango::EllipsizeMode::END);
    this->title->add_css_class("media_title");

    this->artist = Gtk::make_managed<Gtk::Label>();
    this->artist->set_xalign(0);
    this->artist->set_ellipsize(Pango::EllipsizeMode::END);

    this->album = Gtk::make_managed<Gtk::Label>();
    this->album->set_xalign(0);
    this->album->set_ellipsize(Pango::EllipsizeMode::END);
    this->album->add_css_class("media_album");

    this->progress = Gtk::make_managed<Gtk::ProgressBar>();
    this->progress->set_show_text(false);

    this->time = Gtk::make_managed<Gtk::Label>();
    this->time->set_xalign(0);
    this->time->add_css_class("media_time");

    auto *controls = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 4);
    auto *previous_label = Gtk::make_managed<Gtk::Label>("\uF048");
    this->play_label = Gtk::make_managed<Gtk::Label>("\uF04B");
    auto *next_label = Gtk::make_managed<Gtk::Label>("\uF051");
    auto *previous_btn = icon_button(*previous_label);
    auto *play_btn = icon_button(*this->play_label);
    auto *next_btn = icon_button(*next_label);
    controls->append(*previous_btn);
    controls->append(*play_btn);
    controls->append(*next_btn);

    previous_btn->signal_clicked().connect([this]() { this->service->previous(); });
    play_btn->signal_clicked().connect([this]() { this->service->play_pause(); });
    next_btn->signal_clicked().connect([this]() { this->service->next(); });

    info->append(*this->title);
    info->append(*this->artist);
    info->append(*this->album);
    info->append(*this->progress);
    info->append(*this->time);
    info->append(*controls);

    box->append(*this->cover);
    box->append(*info);
    this->set_child(*box);
    this->add_css_class("media_window");

    this->service->changed.connect([this]() { this->update(this->service->state()); });

    this->property_visible().signal_changed().connect([this]() {
        if (this->get_visible()) {
            this->update(this->service->state());
            this->start_timer();
        } else {
            this->stop_timer();
        }
    });

    this->update(this->service->state());
}

MediaWindow::~MediaWindow() {
    this->stop_timer();
}

void MediaWindow::update(bar::services::MediaState state) {
    if (!state.available) {
        this->title->set_text("No media player");
        this->artist->set_visible(false);
        this->album->set_visible(false);
        this->progress->set_fraction(0);
        this->time->set_text("");
        this->update_cover({});
        this->stop_timer();
        return;
    }

    this->title->set_text(state.title.empty() ? "Unknown title" : state.title);
    this->artist->set_text(state.artist);
    this->artist->set_visible(!state.artist.empty());
    this->album->set_text(state.album);
    this->album->set_visible(!state.album.empty());
    this->play_label->set_text(state.playing ? "\uF04C" : "\uF04B");

    this->update_cover(state.art_url);
    this->update_position();
}

void MediaWindow::update_cover(const Glib::ustring &url) {
    if (url == this->art_url && !url.empty())
        return;
    this->art_url = url;

    if (url.compare(0, 7, "file://", 7) == 0) {
        gchar *path = g_filename_from_uri(url.c_str(), nullptr, nullptr);
        if (path) {
            try {
                auto texture = Gdk::Texture::create_from_filename(path);
                if (texture) {
                    this->cover->set(texture);
                    g_free(path);
                    return;
                }
            } catch (const Glib::Error &) {
                // fall through to the placeholder
            }
            g_free(path);
        }
    }

    this->cover->set_from_icon_name("audio-x-generic");
}

void MediaWindow::update_position() {
    const auto &state = this->service->state();
    if (!state.available)
        return;

    const int64_t position = this->service->position();
    const double fraction =
        state.length_us > 0 ? std::clamp(static_cast<double>(position) / state.length_us, 0.0, 1.0) : 0.0;

    this->progress->set_fraction(fraction);
    this->time->set_text(state.length_us > 0 ? format_time(position) + " / " + format_time(state.length_us)
                                            : format_time(position));
}

void MediaWindow::start_timer() {
    if (this->timer.connected())
        return;

    this->timer = Glib::signal_timeout().connect(
        [this]() -> bool {
            this->update_position();
            return true;
        },
        1000);
}

void MediaWindow::stop_timer() {
    this->timer.disconnect();
}

} // namespace bar::modules
