/* Part of TK, the DOSDev Toolkit. zlib licence: see LICENSE.
 * The tests of DL's core (dl/DL.C). It needs no screen, so they are
 * plain C: lay a document out, and look at the lines.
 *   dltests DIR     DIR is an empty folder for the place file
 *   dltests FILE WIDTH [STEP]   shows a document's step, to look at
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "DL.H"

static int passed, failed;

#define CHECK(what, ok) do { \
    if (ok) passed++; \
    else { failed++; printf("FAILED: %s (line %d)\n", what, __LINE__); } \
} while (0)

/* Line i of the layout as a C string, and the style of its column c. */
static const char *row(const DL_Doc *d, int i)
{
    static char buf[512];
    const DL_Line *l = dl_line(d, i);

    buf[0] = 0;
    if (l && l->len < (int)sizeof buf) {
        memcpy(buf, l->text, l->len);
        buf[l->len] = 0;
    }
    return buf;
}

static int style(const DL_Doc *d, int i, int c)
{
    const DL_Line *l = dl_line(d, i);

    return l && c < l->len ? l->style[c] : -1;
}

static DL_Doc *doc(const char *text)
{
    return dl_parse(text, (long)strlen(text));
}

static const char course[] =
    "# Lines\n"
    "\n"
    "## Idea: What a line is\n"
    "A line is the pixels **closest** to the true line. Call `line()`.\n"
    "It goes on here.\n"
    "\n"
    "## Build: The simple way\n"
    "```c file=DRAW.C change\n"
    " void line(int x0)\n"
    "+{\n"
    "+\tint dx = x1 - x0;\n"
    "-    old();\n"
    "```\n"
    "## Check\n"
    "```text\n"
    "## not a step\n"
    "```\n"
    "## Try: *Your* turn\n"
    "- one\n"
    "- two words that are long enough to wrap around\n"
    "  and carry on\n"
    "3. three\n";

static void test_steps(void)
{
    DL_Doc *d = doc(course);

    CHECK("the title", !strcmp(dl_title(d), "Lines"));
    CHECK("four steps; a heading in a code panel is not one", dl_steps(d) == 4);
    CHECK("a step's kind and title", dl_step_kind(d, 0) == DL_IDEA && !strcmp(dl_step_title(d, 0), "What a line is"));
    CHECK("a step with no kind", dl_step_kind(d, 2) == DL_PLAIN && !strcmp(dl_step_title(d, 2), "Check"));
    CHECK("a title's marks are not shown", !strcmp(dl_step_title(d, 3), "Your turn"));
    CHECK("the kinds' names", !strcmp(dl_kind_name(DL_BUILD), "Build") && !strcmp(dl_kind_name(99), ""));
    CHECK("the files a step names", !strcmp(dl_step_file(d, 1, 0), "DRAW.C") && !dl_step_file(d, 1, 1) && !dl_step_file(d, 0, 0));
    dl_free(d);

    d = doc("Just words.\nNo headings.");
    CHECK("no headings: one step", dl_steps(d) == 1 && !strcmp(dl_title(d), ""));
    CHECK("...with its words", dl_layout(d, 0, 40) == 1 && !strcmp(row(d, 0), "Just words. No headings."));
    dl_free(d);

    d = doc("# Manual\nOpening words.\n## One\nText\r\n## Two\r\nMore\r\n");
    CHECK("words before the first step are a step", dl_steps(d) == 3 && dl_layout(d, 0, 40) == 1);
    CHECK("DOS line ends", dl_layout(d, 2, 40) == 1 && !strcmp(row(d, 0), "More"));
    dl_free(d);

    d = doc("");
    CHECK("an empty document", d && dl_steps(d) == 1 && dl_layout(d, 0, 40) == 0 && !dl_line(d, 0));
    dl_free(d);
}

static void test_words(void)
{
    DL_Doc *d = doc(course);
    int n = dl_layout(d, 0, 30), i;

    CHECK("a paragraph wraps at words", n == 3 && !strcmp(row(d, 0), "A line is the pixels closest"));
    CHECK("...and joins its lines", !strcmp(row(d, 2), "It goes on here."));
    for (i = 0; i < n; i++)
        CHECK("no line is wider than asked", dl_line(d, i)->len <= 30);
    CHECK("strong words", style(d, 0, 21) == DL_STRONG && style(d, 0, 20) == DL_TEXT);
    CHECK("code in a sentence", !strncmp(row(d, 1), "to the true line. Call line().", 30) || strstr(row(d, 1), "line()"));
    dl_free(d);

    d = doc("2 * 3 is *six*, see [the guide](http://x.y/z) and a\\*b. 90\xC2\xB0 \xE2\x88\x9A" "2 \xE2\x80\x94 ok");
    dl_layout(d, 0, 79);
    CHECK("a lone star, a link, an escape, and signs in DOS's set",
          !strcmp(row(d, 0), "2 * 3 is six, see the guide and a*b. 90\xF8 \xFB" "2 - ok"));
    CHECK("soft words", style(d, 0, 9) == DL_SOFT);
    dl_free(d);

    d = doc("Averyveryverylongwordthatdoesnotfitinthewidthatall end");
    CHECK("a word longer than a line is cut", dl_layout(d, 0, 20) == 3 && dl_line(d, 0)->len == 20 && !strcmp(row(d, 2), "widthatall end"));
    dl_free(d);
}

static void test_blocks(void)
{
    DL_Doc *d = doc(course);
    int n = dl_layout(d, 1, 20);

    CHECK("a code panel starts with its file", dl_line(d, 0)->row == DL_ROW_FILE && !strcmp(row(d, 0), "DRAW.C"));
    CHECK("a line as it stands", !strcmp(row(d, 1), "  void line(int x0)"));
    CHECK("a line to add", !strcmp(row(d, 2), "+ {") && style(d, 2, 2) == DL_ADD);
    CHECK("a tab is four columns", !strcmp(row(d, 3), "+     int dx = x1 - "));
    CHECK("a long line is carried on, and marked", !strcmp(row(d, 4), "x0;") && dl_line(d, 4)->more == 1 && dl_line(d, 4)->row == DL_ROW_CODE);
    CHECK("a line to take out", n == 6 && !strcmp(row(d, 5), "-    old();") && style(d, 5, 5) == DL_DEL);
    CHECK("a width below 20 is 20", dl_layout(d, 1, 5) == 6);

    dl_layout(d, 2, 40);
    CHECK("what a program prints", dl_lines(d) == 1 && dl_line(d, 0)->row == DL_ROW_OUTPUT && !strcmp(row(d, 0), "## not a step"));

    n = dl_layout(d, 3, 24);
    CHECK("a list", n == 5 && !strcmp(row(d, 0), "\xF9 one"));
    CHECK("an item's later lines are set in", !strcmp(row(d, 1), "\xF9 two words that are") && !strcmp(row(d, 2), "  long enough to wrap"));
    CHECK("a numbered item", !strcmp(row(d, 4), "3. three"));
    dl_free(d);

    d = doc("Before\n\n\n\n### Smaller\n> Take care\n> here.\n\n---\nAfter");
    n = dl_layout(d, 0, 30);
    CHECK("blank lines are one; a heading; a note; a rule",
          n == 9 && !strcmp(row(d, 1), "") && !strcmp(row(d, 2), "Smaller") && style(d, 2, 0) == DL_HEAD
          && !strcmp(row(d, 4), "\xB3 Take care here.") && style(d, 4, 3) == DL_NOTE
          && style(d, 6, 0) == DL_RULE && dl_line(d, 6)->len == 30 && !strcmp(row(d, 8), "After"));
    dl_free(d);
}

static const char keys[] =
    "| Key | Does |\n"
    "| --- | --- |\n"
    "| N, B | the next frame, the one before |\n"
    "| Ins | a new clear frame after this one |\n";

static void test_tables(void)
{
    DL_Doc *d = doc(keys);
    int n = dl_layout(d, 0, 60);

    CHECK("a table that fits: its columns", n == 4 && !strcmp(row(d, 0), "Key   Does") && style(d, 0, 0) == DL_HEAD);
    CHECK("...a line under the top row", style(d, 1, 0) == DL_RULE && dl_line(d, 1)->len == 38);
    CHECK("...and its rows", !strcmp(row(d, 2), "N, B  the next frame, the one before"));

    n = dl_layout(d, 0, 26);
    CHECK("a tighter one wraps its last column", n == 6 && !strcmp(row(d, 2), "N, B  the next frame, the")
          && !strcmp(row(d, 3), "      one before") && !strcmp(row(d, 4), "Ins   a new clear frame"));

    n = dl_layout(d, 0, 20);
    CHECK("a narrow one is a list", !strcmp(row(d, 0), "N, B") && style(d, 0, 0) == DL_STRONG
          && !strcmp(row(d, 1), "  the next frame,") && !strcmp(row(d, 2), "  the one before") && !strcmp(row(d, 3), ""));
    dl_free(d);
}

static void test_place(const char *dir)
{
    char file[300];
    int step, far;

    snprintf(file, sizeof file, "%s/DL.PLC", dir);
    CHECK("no file yet", dl_place_get(file, "ENGINE-3", &step, &far) == -1 && step == 0 && far == 0);
    CHECK("a place is kept", dl_place_set(file, "ENGINE-3", 4, 6) == 0 && dl_place_get(file, "ENGINE-3", &step, &far) == 0 && step == 4 && far == 6);
    CHECK("another document's too", dl_place_set(file, "DP", 2, 2) == 0 && dl_place_get(file, "ENGINE-3", &step, &far) == 0 && step == 4);
    CHECK("a place is replaced, not added again", dl_place_set(file, "ENGINE-3", 5, 6) == 0
          && dl_place_get(file, "ENGINE-3", &step, &far) == 0 && step == 5 && dl_place_get(file, "DP", &step, &far) == 0 && step == 2);
    CHECK("a name with a space is refused", dl_place_set(file, "TWO WORDS", 1, 1) == -1);
    CHECK("a folder that is not there", dl_place_set("/no/such/folder/DL.PLC", "X", 1, 1) == -1);
}

/* Shows a step as the reader would have it, for looking at. */
static int show(const char *path, int width, int step)
{
    DL_Doc *d = dl_load(path);
    int i, n;

    if (!d) {
        printf("Can't read %s\n", path);
        return 1;
    }
    printf("%s: %d steps. Step %d: [%s] %s\n", dl_title(d), dl_steps(d), step + 1,
           dl_kind_name(dl_step_kind(d, step)), dl_step_title(d, step));
    n = dl_layout(d, step, width);
    for (i = 0; i < n; i++) {
        const DL_Line *l = dl_line(d, i);
        int c;

        putchar(l->row == DL_ROW_TEXT ? ' ' : l->row == DL_ROW_FILE ? '=' : l->more ? '>' : '|');
        for (c = 0; c < l->len; c++)
            putchar(l->text[c] >= 32 && l->text[c] < 127 ? l->text[c] : l->text[c] == 0xF9 ? '*' : l->text[c] == 0xC4 ? '-' : '#');
        putchar('\n');
    }
    dl_free(d);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc >= 3)
        return show(argv[1], atoi(argv[2]), argc > 3 ? atoi(argv[3]) - 1 : 0);
    if (argc != 2) {
        printf("dltests DIR, or dltests FILE WIDTH [STEP]\n");
        return 2;
    }
    test_steps();
    test_words();
    test_blocks();
    test_tables();
    test_place(argv[1]);
    printf("DL: %d passed, %d failed\n", passed, failed);
    return failed != 0;
}
