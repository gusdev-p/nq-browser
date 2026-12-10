#pragma once

#include <webkitgtk-6.0/webkit/webkit.h>
#include <gtkmm.h>
#include <iostream>

/**
 * ## NQ Scheme Handler
 * @brief Handle request of custom URLs like `nq://` protocols.
 * @param request The request to receive an answer.
 * @param user_data Just a component to the program don't cause segfault because of 'too_many_arguments'.
 * @return void
 */
inline void nq_scheme_handler(WebKitURISchemeRequest *request, gpointer user_data) {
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
            file = "pages/home/index.html";
        }
        else if (g_strcmp0(path, "/style.css") == 0) {
            file = "pages/home/style.css";
            mime = "text/css";
        }
        else if (g_strcmp0(path, "/script.js") == 0) {
            file = "pages/home/script.js";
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
