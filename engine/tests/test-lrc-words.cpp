// Self-check: lrc_word_timestamps groups timed BPE tokens into sung words
// (structure tags dropped, lines counted) and lrc_words_json writes them out.
//   make -C engine/tests test-lrc-words && ./engine/tests/test-lrc-words
#include "lrc-words.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

struct Tok {
    std::string text;
    float       start;
    float       end;
};

static int failures = 0;

static void expect(bool ok, const char * what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    }
}

static bool near(float a, float b) {
    return std::fabs(a - b) < 1e-4f;
}

static void test_words_tags_and_lines() {
    std::vector<Tok> toks = {
        { "[", 0.0f, 0.1f },     { "verse", 0.1f, 0.2f }, { "]\n", 0.2f, 0.3f },
        { "Hel", 1.0f, 1.1f },   { "lo", 1.1f, 1.4f },    { " world", 1.5f, 2.0f },
        { "\n\n", 2.0f, 2.1f },  { "[chorus]", 2.1f, 2.2f }, { "\n", 2.2f, 2.3f },
        { "sing", 3.0f, 3.5f },
    };
    auto w = lrc_word_timestamps(toks);
    expect(w.size() == 3, "three sung words");
    if (w.size() != 3) {
        return;
    }
    expect(w[0].word == "Hello" && near(w[0].start, 1.0f) && near(w[0].end, 1.4f), "multi-token word");
    expect(w[1].word == "world" && near(w[1].start, 1.5f) && near(w[1].end, 2.0f), "leading-space word");
    expect(w[0].line == 0 && w[1].line == 0, "first sung line is 0 (tag line not counted)");
    expect(w[2].word == "sing" && w[2].line == 1, "blank and tag lines not counted");
}

static void test_empty() {
    expect(lrc_word_timestamps(std::vector<Tok>{}).empty(), "no tokens, no words");
    std::vector<Tok> only_tags = { { "[intro]\n", 0.0f, 1.0f }, { "\n", 1.0f, 1.0f } };
    expect(lrc_word_timestamps(only_tags).empty(), "tags only, no words");
    expect(lrc_words_json({}) == "[]", "empty JSON array");
}

static void test_utf8_split_token() {
    // "été" with the first character's two bytes split across tokens
    std::vector<Tok> toks = { { "\xc3", 0.5f, 0.6f }, { "\xa9t\xc3\xa9", 0.6f, 0.9f }, { " ok", 1.0f, 1.2f } };
    auto w = lrc_word_timestamps(toks);
    expect(w.size() == 2 && w[0].word == "\xc3\xa9t\xc3\xa9", "UTF-8 bytes rejoined");
    expect(w.size() == 2 && near(w[0].start, 0.5f) && near(w[0].end, 0.9f), "split word spans both tokens");
}

static void test_json() {
    std::vector<WordTimestamp> w = { { "say \"hi\"\\", 1.0f, 1.25f, 0 }, { "\xc3\xa9", 2.0f, 2.5f, 3 } };
    std::string got  = lrc_words_json(w);
    std::string want = "[{\"word\":\"say \\\"hi\\\"\\\\\",\"start\":1.000,\"end\":1.250,\"line\":0},"
                       "{\"word\":\"\xc3\xa9\",\"start\":2.000,\"end\":2.500,\"line\":3}]";
    expect(got == want, "JSON escapes quotes and backslashes, keeps UTF-8");
    if (got != want) {
        std::fprintf(stderr, "  got:  %s\n  want: %s\n", got.c_str(), want.c_str());
    }
}

int main() {
    test_words_tags_and_lines();
    test_empty();
    test_utf8_split_token();
    test_json();
    if (failures) {
        std::fprintf(stderr, "%d check(s) failed\n", failures);
        return EXIT_FAILURE;
    }
    std::printf("test-lrc-words: all checks passed\n");
    return EXIT_SUCCESS;
}
