#include <gtkmm.h>
#include <webkitgtk-6.0/webkit/webkit.h>
#include <adwaita.h>
#include <gio/gio.h>

#include <iostream>
#include <string>

static void nq_scheme_handler(WebKitURISchemeRequest *request, gpointer user_data) {
    const gchar *uri = webkit_uri_scheme_request_get_uri(request);

    GError *error = nullptr;

    GUri *parsed = g_uri_parse(uri, G_URI_FLAGS_NONE, &error);

    if (!parsed) {
        webkit_uri_scheme_request_finish_error(request, error);
        g_error_free(error);
        return;
    }

    const gchar *host = g_uri_get_host(parsed);
    const gchar *path = g_uri_get_path(parsed);

    const gchar *file = nullptr;
    const gchar *mime = "text/html";

    if (g_strcmp0(host, "home") == 0) {
        if (!path || g_strcmp0(path, "/") == 0 || g_strcmp0(path, "") == 0) {
            file = "home/index.html";
        }
        else if (g_strcmp0(path, "/style.css") == 0) {
            file = "home/style.css";
            mime = "text/css";
        }
        else if (g_strcmp0(path, "/script.js") == 0) {
            file = "home/script.js";
            mime = "application/javascript";
        }
    }

    g_uri_unref(parsed);

    if (!file) {
        GError *not_found = g_error_new_literal(
            G_IO_ERROR,
            G_IO_ERROR_NOT_FOUND,
            "NQ resource not found :("
        );

        webkit_uri_scheme_request_finish_error(request, not_found);
        g_error_free(not_found);
        return;
    }

    GBytes *bytes = g_resources_lookup_data(
        (
            std::string("/dev/gusdev-p/nq-browser/") +
            file
        ).c_str(),
        G_RESOURCE_LOOKUP_FLAGS_NONE,
        &error
    );

    if (!bytes) {
        webkit_uri_scheme_request_finish_error(request, error);
        g_error_free(error);
        return;
    }

    gsize length = 0;
    const char *contents = static_cast<const gchar *>(
        g_bytes_get_data(bytes, &length)
    );

    GInputStream *stream = g_memory_input_stream_new_from_data(
        g_memdup2(contents, length),
        length,
        g_free
    );

    webkit_uri_scheme_request_finish(
        request,
        stream,
        length,
        mime
    );

    g_object_unref(stream);
    g_bytes_unref(bytes);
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

        gtk_application_add_window(
            GTK_APPLICATION(app->gobj()),
            GTK_WINDOW(window)
        );

        gtk_window_present(GTK_WINDOW(window));
    });

    return app->run(argc, argv);
}
