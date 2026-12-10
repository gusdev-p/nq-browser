#pragma once

#include <webkitgtk-6.0/webkit/webkit.h>

namespace NQ::API {
    /**
     * ## Expose
     * @brief Exposes the `nq` API to the specified WebView.
     * @param web_view The WebView to receive the exposed API.
     * @param verbose A `bool` value that tells if while exposing the API it can print infos in the console.
     * @return void
     */
    void expose(WebKitWebView* web_view, bool verbose);
}