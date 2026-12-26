// psram_unique_ptr.cpp

#include "psram_unique_ptr.hpp"

// Defined here, not in the class body, so that every file calls this one copy (used only by ps_ptr<char>::assignf/appendf)
template <typename T> bool ps_ptr<T>::placeholders_match(const char* fmt, size_t arg_count, const char* who, const char* file, int line) {
    size_t placeholder_count = count_placeholders(fmt);
    if (placeholder_count != arg_count) {
        printf("[%s:%i]" ANSI_ESC_YELLOW " %s(): placeholder mismatch (expected %zu, got %zu), content: '%s'" ANSI_ESC_RESET "\n", file, line, who, placeholder_count, arg_count, fmt);
        return false;
    }
    return true;
}

template <typename T> void ps_ptr<T>::assign_formatted(const std::string& tmp, const char* file, int line) {
    reset();
    alloc(tmp.size() + 1);
    if (!mem) {
        printf("[%s:%i]" ANSI_ESC_RED " OOM: assignf() failed for %zu bytes" ANSI_ESC_RESET "\n", file, line, tmp.size() + 1);
        return;
    }
    memcpy(mem.get(), tmp.c_str(), tmp.size() + 1);
    allocated_size = tmp.size();
}

template <typename T> void ps_ptr<T>::append_formatted(const std::string& tmp, const char* file, int line) {
    std::size_t old_len = mem ? std::strlen(mem.get()) : 0;
    std::size_t add_len = tmp.size();
    std::size_t new_len = old_len + add_len + 1;
    char*       old_data = static_cast<char*>(mem.release());
    reset();
    alloc(new_len);
    if (!mem) {
        printf("[%s:%i]" ANSI_ESC_RED " OOM: appendf1() failed for %zu bytes" ANSI_ESC_RESET "\n", file, line, new_len);
        if (old_data) { free(old_data); }
        return;
    }

    // alten Text kopieren
    if (old_data && old_len > 0) {
        std::memcpy(mem.get(), old_data, old_len);
        free(old_data);
    }

    // neuen Text anhängen
    std::memcpy(mem.get() + old_len, tmp.c_str(), add_len + 1);
}

template <typename T> const char* ps_ptr<T>::format_next(std::string& out, const char* fmt, typename ps_ptr<T>::format_spec& fs) {
    while (*fmt) {

        // Start eines Formatfeldes?
        if (*fmt == '{') {

            // Escape {{
            if (fmt[1] == '{') {
                out += '{';
                fmt += 2;
                continue;
            }

            // Nur {} oder {:...} sind Platzhalter
            if (fmt[1] != '}' && fmt[1] != ':') {
                out += *fmt++;
                continue;
            }

            // Ende suchen
            const char* end = std::strchr(fmt, '}');

            // Fehlerfall: keine schließende Klammer
            if (!end) {
                out += *fmt++;
                continue;
            }

            // Inhalt zwischen { ... }
            std::string spec_str(fmt + 1, end - fmt - 1);

            // Nur parsen wenn Inhalt existiert
            // also {:02} usw.
            if (!spec_str.empty()) { fs = parse_format(spec_str.c_str()); }

            return end + 1;
        }

        // Escape }}
        if (fmt[0] == '}' && fmt[1] == '}') {
            out += '}';
            fmt += 2;
            continue;
        }

        out += *fmt++;
    }
    return nullptr;
}

template class ps_ptr<char>;
