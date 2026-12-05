#include <gtkmm.h>
#include <webkitgtk-6.0/webkit/webkit.h>
#include <adwaita.h>
#include <gio/gio.h>

#include <iostream>
#include <string>
#include <unordered_map>

#include "uuid.hpp"
#include "tab.hpp"
#include "handlers/nq_sheme_handler.hpp"

std::unordered_map<std::string, Tab> tabs;

static bool remove_tab(Gtk::Box &parent, std::string tab_uuid) {
    Tab& tab = tabs.at(tab_uuid);

    if (!tab.container) {
        std::cout << "The tab with the UUID: '" << tab_uuid << "' don't exists :/";
        return false;
    }

    parent.remove(*tab.container);
    tabs.erase(tab_uuid);

    return true;
}

static void add_tab(Gtk::Box &parent, std::string url) {
    const std::string uuid = gen_uuid();

    auto *tab_container = Gtk::make_managed<Gtk::Box>();
    tab_container->set_name(uuid);

    auto *tab_title = Gtk::make_managed<Gtk::Label>();
    tab_title->set_text("NQ-Browser tab");

    auto *tab_icon = Gtk::make_managed<Gtk::Image>();
    tab_icon->set_from_icon_name("x-office-calendar-symbolic");

    auto *close_button = Gtk::make_managed<Gtk::Button>();
    
    auto *close_icon = Gtk::make_managed<Gtk::Image>();
    close_icon->set_from_icon_name("window-close-symbolic");

    close_button->set_child(*close_icon);
    close_button->set_tooltip_text("Close Tab");
    close_button->set_visible(false);
    close_button->signal_clicked().connect([&parent, uuid]() {
        remove_tab(parent, uuid);
    });

    tab_container->append(*tab_icon);
    tab_container->append(*tab_title);
    tab_container->append(*close_button);

    auto tab_motion = Gtk::EventControllerMotion::create();

    tab_motion->signal_enter().connect([close_button](double, double) {
        close_button->set_visible();
    });

    tab_motion->signal_leave().connect([close_button]() {
        close_button->set_visible(false);
    });

    tab_container->add_controller(tab_motion);

    parent.append(*tab_container);
    Tab tab;
    tab.uuid = uuid;
    tab.container = tab_container;
    tab.title = tab_title;
    tab.icon = tab_icon;

    tabs.emplace(tab.uuid, std::move(tab));
}

int main(int argc, char **argv) {
    adw_init();

    auto app = Gtk::Application::create(
        "dev.gusdev-p.nq-browser"
    );

    app->signal_activate().connect([&]() {
        auto builder = Gtk::Builder::create_from_resource(
            "/dev/gusdev-p/nq-browser/main.ui"
        );

        auto css_provider = Gtk::CssProvider::create();

        css_provider->load_from_resource(
            "/dev/gusdev-p/nq-browser/main.css"
        );
        
        Gtk::StyleContext::add_provider_for_display(
            Gdk::Display::get_default(),
            css_provider,
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
        );

        AdwStyleManager *style_manager = adw_style_manager_get_default();
        const bool is_dark_theme = 
            adw_style_manager_get_dark(style_manager)
                ? true // to guarantee
                : false;

        AdwApplicationWindow* window =
            ADW_APPLICATION_WINDOW(
                gtk_builder_get_object(
                    builder->gobj(),
                    "window"
                )
            );

        if (!window) {
            std::cerr << "Erro ao carregar a janela!\n";
            return;
        }

        auto webkit_container = std::dynamic_pointer_cast<Gtk::Box>(
            builder->get_object("webkit-container")
        );

        if (!webkit_container) {
            std::cerr << "Container WebKit não encontrado!\n";
            return;
        }

        auto url_entry = std::dynamic_pointer_cast<Gtk::Entry>(builder->get_object("url-entry"));

        if (!url_entry) {
            std::cerr << "can't get the 'url-entry'!" << std::endl;
            return;
        }

        auto *icon = Gtk::make_managed<Gtk::Image>();
        icon->set_hexpand(true);
        icon->set_vexpand(true);
        icon->set_from_resource(
            is_dark_theme
                ? "/dev/gusdev-p/nq-browser/logo/monochrome/light.svg"
                : "/dev/gusdev-p/nq-browser/logo/monochrome/dark.svg"
        );

        auto logo_button = std::dynamic_pointer_cast<Gtk::Button>(builder->get_object("logo"));
        logo_button->set_child(*icon);
        
        auto logo_motion = Gtk::EventControllerMotion::create();

        logo_motion->signal_enter().connect([icon](double, double) {
            icon->set_from_icon_name("preferences-system-symbolic");
        });

        logo_motion->signal_leave().connect([icon, is_dark_theme]() {
            icon->set_from_resource(
                is_dark_theme
                    ? "/dev/gusdev-p/nq-browser/logo/monochrome/light.svg"
                    : "/dev/gusdev-p/nq-browser/logo/monochrome/dark.svg"
            );
        });

        logo_button->add_controller(logo_motion);

        auto tabs_container = std::dynamic_pointer_cast<Gtk::Box>(builder->get_object("tab-container"));

        if (!tabs_container) {
            std::cerr << "Can't get the 'tab-container' item :(" << std::endl;
            return;
        }

        WebKitWebContext *context =
            webkit_web_context_get_default();

        webkit_web_context_register_uri_scheme(
            context,
            "nq",
            nq_scheme_handler,
            nullptr,
            nullptr
        );

        WebKitWebView* web_view =
            WEBKIT_WEB_VIEW(webkit_web_view_new());

        if (!WEBKIT_IS_WEB_VIEW(web_view)) {
            std::cerr << "Invalid WebView generated :(" << std::endl;
            return;
        }

        gtk_widget_set_hexpand(GTK_WIDGET(web_view), true);
        gtk_widget_set_vexpand(GTK_WIDGET(web_view), true);

        gtk_box_append(
            webkit_container->gobj(),
            GTK_WIDGET(web_view)
        );

        g_signal_connect(
            web_view,
            "load-changed",
            G_CALLBACK(+[](WebKitWebView*, WebKitLoadEvent event, gpointer) {
                std::cout << "WebKit load event: " << event << std::endl;
            }),
            nullptr
        );

        g_signal_connect(
            web_view,
            "load-failed",
            G_CALLBACK(+[](WebKitWebView*, WebKitLoadEvent, const gchar* uri,
                        GError* error, gpointer) -> gboolean {
                std::cerr << "Falha ao carregar: " << uri
                        << "\nErro: " << error->message << std::endl;
                return FALSE;
            }),
            nullptr
        );

        g_signal_connect(
            web_view,
            "web-process-terminated",
            G_CALLBACK(+[](WebKitWebView*, WebKitWebProcessTerminationReason reason, gpointer) {
                std::cerr << "WebProcess terminou! Motivo: "
                        << reason << std::endl;
            }),
            nullptr
        );

        g_signal_connect(
            web_view,
            "map",
            G_CALLBACK(+[](GtkWidget* widget, gpointer) {
                std::cout
                    << "WebKit mapeado: "
                    << gtk_widget_get_width(widget)
                    << "x"
                    << gtk_widget_get_height(widget)
                    << std::endl;
            }),
            nullptr
        );

        g_signal_connect(
            web_view,
            "notify::uri",
            G_CALLBACK(+[](GObject *object, GParamSpec *, gpointer data) {
                auto *entry = GTK_ENTRY(data);

                const gchar *uri = webkit_web_view_get_uri(WEBKIT_WEB_VIEW(object));

                gtk_editable_set_text(
                    GTK_EDITABLE(entry),
                    uri ? uri : "Enter an URL..."
                );
            }),
            url_entry->gobj()
        );

        webkit_web_view_load_uri(
            web_view,
            "nq://home"
        );

        // set up the back and forward buttons
        auto forward_button = std::dynamic_pointer_cast<Gtk::Button>(
            builder->get_object("forward-button")
        );

        auto back_button = std::dynamic_pointer_cast<Gtk::Button>(
            builder->get_object("back-button")
        );

        if (!forward_button || !back_button) {
            std::cerr << "Can't get the 'forward' and 'back' buttons :(" << std::endl;
            return;
        }

        back_button->signal_clicked().connect([web_view]() {
            if (webkit_web_view_can_go_back(web_view)) {
                webkit_web_view_go_back(web_view);
            }
        });

        forward_button->signal_clicked().connect([web_view]() {
            if (webkit_web_view_can_go_forward(web_view)) {
                webkit_web_view_go_forward(web_view);
            }
        });

        // main logic of creating tabs :0
        auto create_tab_button = std::dynamic_pointer_cast<Gtk::Button>(builder->get_object("new-tab"));

        create_tab_button->signal_clicked().connect([tabs_container]() {
            add_tab(*tabs_container, "nq://home");
        });

        gtk_application_add_window(
            GTK_APPLICATION(app->gobj()),
            GTK_WINDOW(window)
        );

        gtk_window_present(GTK_WINDOW(window));
    });

    return app->run(argc, argv);
}
