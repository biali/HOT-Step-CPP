#pragma once
// lrc-words.h: word-level lyric timestamps from the LRC alignment's token times.
//
// lrc_align() times every BPE token of the lyrics (DTW over the DiT's
// lyric/audio cross-attention). Here those tokens are grouped into the words a
// singer sings: a word breaks at whitespace or a newline, "[verse]"-style
// structure tags are dropped, and each word keeps the index of the sung line it
// belongs to (lines holding only tags or nothing are not counted). Pure CPU
// code with no ggml dependency, so it is unit-tested on its own
// (tests/test-lrc-words.cpp).

#include <cstdio>
#include <string>
#include <vector>

struct WordTimestamp {
    std::string word;
    float       start;
    float       end;
    int         line;  // index among the lines that hold at least one word
};

// Group timed tokens into timed words. Tok needs .text (UTF-8 bytes, possibly
// a partial character), .start and .end (seconds). A word spans from the start
// of its first token to the end of its last one.
template <class Tok>
static std::vector<WordTimestamp> lrc_word_timestamps(const std::vector<Tok> & tokens) {
    std::vector<WordTimestamp> words;
    WordTimestamp              cur{ "", 0.0f, 0.0f, 0 };
    int                        line       = 0;
    bool                       line_words = false;  // the current line has a word
    bool                       in_tag     = false;

    auto finish = [&]() {
        if (!cur.word.empty()) {
            cur.line = line;
            words.push_back(cur);
            line_words = true;
        }
        cur.word.clear();
    };

    for (const auto & tok : tokens) {
        for (char c : tok.text) {
            if (c == '\n') {
                finish();
                in_tag = false;  // an unclosed tag ends with its line
                if (line_words) {
                    line++;
                    line_words = false;
                }
            } else if (in_tag) {
                in_tag = (c != ']');
            } else if (c == '[') {
                finish();
                in_tag = true;
            } else if (c == ' ' || c == '\t' || c == '\r') {
                finish();
            } else {
                if (cur.word.empty()) {
                    cur.start = tok.start;
                }
                cur.word += c;
                cur.end = tok.end > cur.start ? tok.end : cur.start;
            }
        }
    }
    finish();
    return words;
}

// Which lyric tokens carry no sung sound: those inside a "[tag]" (the brackets
// included) and those with no letter or digit (newlines, spaces, punctuation).
// Bytes >= 0x80 count as letters (UTF-8 accents and other scripts).
static std::vector<char> lrc_silent_tokens(const std::vector<std::string> & texts, int n_tokens) {
    std::vector<char> silent(n_tokens, 1);
    bool              in_tag = false;
    for (int t = 0; t < n_tokens && t < (int) texts.size(); t++) {
        bool sung = false;
        bool tag  = in_tag;
        for (unsigned char c : texts[t]) {
            if (c == '[') {
                in_tag = true;
                tag    = true;
            } else if (c == ']' || c == '\n') {
                in_tag = false;
            } else if (!in_tag && (c >= 0x80 || (c >= '0' && c <= '9') || ((c | 0x20) >= 'a' && (c | 0x20) <= 'z'))) {
                sung = true;
            }
        }
        silent[t] = (char) (tag || !sung);
    }
    return silent;
}

// Append s to out as a JSON string literal (quotes, backslashes and control
// characters escaped; other bytes, UTF-8 included, copied as they are).
static void lrc_json_string(std::string & out, const std::string & s) {
    out += '"';
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') {
            out += '\\';
            out += (char) c;
        } else if (c < 0x20) {
            char buf[8];
            snprintf(buf, sizeof(buf), "\\u%04x", c);
            out += buf;
        } else {
            out += (char) c;
        }
    }
    out += '"';
}

// The words as a JSON array: [{"word":"..","start":1.234,"end":1.5,"line":0},..]
static std::string lrc_words_json(const std::vector<WordTimestamp> & words) {
    std::string out = "[";
    char        num[64];
    for (size_t i = 0; i < words.size(); i++) {
        const WordTimestamp & w = words[i];
        if (i) {
            out += ',';
        }
        out += "{\"word\":";
        lrc_json_string(out, w.word);
        snprintf(num, sizeof(num), ",\"start\":%.3f,\"end\":%.3f,\"line\":%d}", w.start, w.end, w.line);
        out += num;
    }
    out += ']';
    return out;
}
