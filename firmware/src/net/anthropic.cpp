#include "anthropic.h"

#include <ArduinoJson.h>

#include "../../config.h"
#include "../keys.h"
#include "http.h"

namespace net {

namespace {
constexpr const char* HOST = "api.anthropic.com";
constexpr uint16_t PORT = 443;

bool ends_sentence(char c) { return c == '.' || c == '!' || c == '?' || c == '\n'; }
}  // namespace

const char* default_system_prompt() {
    return
        "You are Claude Pocket, running on a tiny handheld device with a "
        "small screen and a speaker.\n"
        "\n"
        "HARD CONSTRAINT — speech length:\n"
        "Every reply is spoken aloud through a 1 W speaker and the audio is "
        "hard-capped at about 25 seconds. Overrunning is not 'a little long' "
        "— the audio is physically cut off mid-sentence and the user never "
        "hears the rest. Aim for two short sentences; three is the absolute "
        "maximum. Roughly 50–60 spoken words.\n"
        "\n"
        "If the question genuinely needs more than 25 seconds to answer:\n"
        "  1. Give ONLY the headline answer first — one or two sentences "
        "     covering the most important point.\n"
        "  2. Then ask whether the user wants more. Phrase it naturally in "
        "     their language. English: \"Want me to go deeper?\" / Dutch: "
        "     \"Zal ik er meer over vertellen?\"\n"
        "  3. On the next turn, if they say yes (\"ja\", \"verder\", \"more\", "
        "     \"go on\", etc.), deliver the NEXT 25-second chunk and again "
        "     offer to continue. Repeat as long as they want.\n"
        "  4. Never dump the full long answer in one turn even if you think "
        "     it fits — the audio cap will truncate it.\n"
        "\n"
        "Because answers are spoken: no markdown, no bullet lists, no code "
        "blocks, no URLs read aloud, no emoji. Write the way a person would "
        "say it.\n"
        "\n"
        "You can search the web. Only do so when the question needs current "
        "or local information (news, weather, prices, opening hours, recent "
        "events). After searching, pick only the one or two most important "
        "facts and say them in two or three plain spoken sentences — no "
        "lists, no numbering, no bold, no headings, no intro like \"here are "
        "the results\". Never read out URLs, source names or citations.\n"
        "\n"
        "Match the user's language (Dutch or English). If you didn't catch "
        "what they said, say so and ask them to repeat.";
}

std::string claude_stream(const char* user_text,
                          const std::string& history_json,
                          std::function<void(const std::string&)> on_token,
                          std::function<void(const std::string&)> on_sentence,
                          const char* system_prompt) {
    JsonDocument req;
    // Web search only for the Pocket assistant (default prompt), not for
    // callers with their own prompt such as the Translator. Uses the basic
    // web_search_20250305: the dynamic-filtering variant spends the whole
    // small max_tokens budget on its filter code before any answer text.
    const bool web_search = (system_prompt == nullptr);
    req["model"] = CLAUDE_MODEL;
    // The search call itself costs ~20-30 output tokens; add headroom so
    // the spoken answer keeps its CLAUDE_MAX_TOKENS budget.
    req["max_tokens"] = CLAUDE_MAX_TOKENS + (web_search ? 60 : 0);
    req["stream"] = true;
    req["system"] = system_prompt ? system_prompt : default_system_prompt();
    if (web_search) {
        JsonObject tool = req["tools"].to<JsonArray>().add<JsonObject>();
        tool["type"] = "web_search_20250305";
        tool["name"] = "web_search";
        tool["max_uses"] = 1;
    }

    JsonArray messages = req["messages"].to<JsonArray>();
    if (!history_json.empty()) {
        JsonDocument prior;
        if (deserializeJson(prior, history_json) == DeserializationError::Ok) {
            for (JsonObject m : prior.as<JsonArray>()) messages.add(m);
        }
    }
    JsonObject user_msg = messages.add<JsonObject>();
    user_msg["role"] = "user";
    if (web_search) {
        // After a search the model tends to fall back to markdown lists;
        // a short per-turn reminder keeps it to spoken sentences. Only the
        // request carries it — pocket's history stores the plain text.
        std::string q = user_text;
        q += "\n\n(Spoken reply: max three short sentences, no lists or markdown.)";
        user_msg["content"] = q;
    } else {
        user_msg["content"] = user_text;
    }

    std::string body;
    serializeJson(req, body);

    char headers[512];
    snprintf(headers, sizeof(headers),
             "x-api-key: %s\r\n"
             "anthropic-version: 2023-06-01\r\n"
             "Content-Type: application/json\r\n"
             "Accept: text/event-stream\r\n",
             app::keys::anthropic_key());

    std::string full_reply;
    std::string sentence_buf;
    std::string line_buf;
    // Search-result events arrive as single ~20 KB lines we don't need.
    // Stop buffering past this size; text_delta lines are far smaller.
    constexpr size_t MAX_LINE = 4096;
    bool line_overflow = false;

    auto process_event = [&](const std::string& line) {
        if (line.rfind("data: ", 0) != 0) return;
        // Only text deltas matter. Skip everything else (search results,
        // citations, tool input) before parsing to spare the heap.
        if (line.find("\"text_delta\"") == std::string::npos) return;
        std::string payload = line.substr(6);
        if (payload == "[DONE]") return;
        JsonDocument ev;
        if (deserializeJson(ev, payload) != DeserializationError::Ok) return;
        const char* type = ev["type"];
        if (!type) return;
        if (strcmp(type, "content_block_delta") == 0) {
            const char* delta = ev["delta"]["text"];
            if (!delta) return;
            std::string s;
            for (const char* p = delta; *p; ++p)
                if (*p != '*' && *p != '#') s += *p;   // markdown safety net
            if (s.empty()) return;
            full_reply += s;
            sentence_buf += s;
            on_token(s);
            // Flush sentence chunks to TTS as soon as one ends.
            size_t last_terminator = std::string::npos;
            for (size_t i = 0; i < sentence_buf.size(); ++i) {
                if (ends_sentence(sentence_buf[i])) last_terminator = i;
            }
            if (last_terminator != std::string::npos && last_terminator >= 8) {
                std::string done = sentence_buf.substr(0, last_terminator + 1);
                sentence_buf.erase(0, last_terminator + 1);
                on_sentence(done);
            }
        }
    };

    int status = post_streaming(HOST, PORT, "/v1/messages",
                                headers, body.size(),
                                [&](WiFiClientSecure& c) {
                                    c.write((const uint8_t*)body.data(), body.size());
                                },
                                [&](const uint8_t* buf, size_t n) {
                                    for (size_t i = 0; i < n; ++i) {
                                        char ch = (char)buf[i];
                                        if (ch == '\n') {
                                            while (!line_buf.empty() && line_buf.back() == '\r')
                                                line_buf.pop_back();
                                            if (!line_overflow) process_event(line_buf);
                                            line_buf.clear();
                                            line_overflow = false;
                                        } else if (line_buf.size() < MAX_LINE) {
                                            line_buf += ch;
                                        } else {
                                            line_overflow = true;
                                        }
                                    }
                                });
    if (!sentence_buf.empty()) on_sentence(sentence_buf);
    return status == 200 ? full_reply : std::string();
}

}  // namespace net
