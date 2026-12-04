// Self-check: lrc_word_timestamps groups timed BPE tokens into sung words
// (structure tags dropped, lines counted) and lrc_words_json writes them out.
//   make -C engine/tests test-lrc-words && ./engine/tests/test-lrc-words
#include "lrc-alignment.h"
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

static void test_silent_tokens() {
    std::vector<std::string> t = { "[Int", "ro", " -", " bright", "]\n\n", "Ol", "he", ",", " \xc3\xa9", "\n", "x]" };
    auto s = lrc_silent_tokens(t, (int) t.size());
    const char want[] = { 1, 1, 1, 1, 1, 0, 0, 1, 0, 1, 0 };
    bool ok = true;
    for (size_t i = 0; i < t.size(); i++) {
        ok = ok && s[i] == want[i];
    }
    expect(ok, "tag text, newlines and punctuation are silent; words (UTF-8 too) are sung");
}

// Index of the first frame the DTW gives token `tok`, or -1.
static int first_frame(const std::vector<double> & cost, int n, int m, int tok) {
    std::vector<int> ti, fj;
    dtw_cpu(cost.data(), n, m, ti, fj);
    for (size_t p = 0; p < ti.size(); p++) {
        if (ti[p] == tok) {
            return fj[p];
        }
    }
    return -1;
}

static void test_dtw_neutral_row_absorbs_the_intro() {
    // tokens: [tag (neutral 0), word, newline (neutral 0)]; the word is sung at frames 4-5 (cost -1),
    // elsewhere it costs the unattended baseline (+0.01)
    const int n = 3, m = 8;
    std::vector<double> cost(n * m, 0.0);
    for (int j = 0; j < m; j++) {
        cost[1 * m + j] = (j == 4 || j == 5) ? -1.0 : 0.01;
    }
    expect(first_frame(cost, n, m, 1) == 4, "the word starts where it is sung, not at frame 0");
}

static void test_dtw_tie_takes_the_cheapest_step() {
    // equal unattended costs everywhere: the old c0 == c1 tie rule kept token 0 on every frame
    const int n = 2, m = 6;
    std::vector<double> cost(n * m, 0.5);
    cost[1 * m + 1] = -1.0;  // token 1 is sung at frame 1
    expect(first_frame(cost, n, m, 1) == 1, "ties do not push the path off the cheapest step");
}

int main() {
    test_silent_tokens();
    test_dtw_neutral_row_absorbs_the_intro();
    test_dtw_tie_takes_the_cheapest_step();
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
