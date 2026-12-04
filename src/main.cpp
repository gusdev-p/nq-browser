#include <gtkmm.h>
#include <webkitgtk-6.0/webkit/webkit.h>
#include <iostream>
#include <adwaita.h>

int main(int argc, char **argv) {
    adw_init();

    auto app = Gtk::Application::create(
        "dev.gusdev-p.nq-browser"
    );

    app->signal_activate().connect([&]() {
        auto builder = Gtk::Builder::create_from_file(
            "main.ui"
        );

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

        WebKitWebView* web_view =
            WEBKIT_WEB_VIEW(webkit_web_view_new());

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

        gchar *home_path = g_canonicalize_filename(
            "resources/home/index.html",
            nullptr
        );

        GError *error = nullptr;

        gchar *home_uri = g_filename_to_uri(
            home_path,
            nullptr,
            &error
        );

        if (home_uri) {
            webkit_web_view_load_uri(web_view, home_uri);
        } else {
            std::cerr << "Erro ao carregar home: " << error->message << std::endl;
            g_error_free(error);
            return;
        }

        g_free(home_path);
        g_free(home_uri);

        gtk_application_add_window(
            GTK_APPLICATION(app->gobj()),
            GTK_WINDOW(window)
        );

        gtk_window_present(GTK_WINDOW(window));
    });

    return app->run(argc, argv);
}